/* πToniC. Copyright 2026 Timo. MIT.
 * Voice architecture and basic wave/noise/envelope building blocks adapted from
 * Weird Dreams (Vincent Fillion), based on WeirdDrums (Daniele Filaretti, MIT).
 * No Microtonic binaries, presets, algorithms or TR GPL source incorporated.
 * Native MPC engine: shared send effects; no file I/O or allocations in render/set/get, no locks in render.
 * set() may wait briefly on the sample worker mutex (held only for short copies).
 * 1.1.1: .mtpreset kits are read by the sample worker and applied at the start of render.
 */
#include "engine.h"
#include "fields.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#define SR 44100.f
#define PI 3.14159265358979323846f
#define TABLE 4096
#ifndef OUT_GAIN
#define OUT_GAIN .4395f  /* πToresQ : .25 x +4,9 dB, niveau de référence de Microtonic (calibrage 1) */
#endif
#include "effects.h"
#include "fx_new.h"
#include "sample.h"
#include "wavetable.h"
enum {FREQ,WAVE,ATK,DCY,MODE,AMT,RATE,MVEL,MIX,FILTER,CUT,RES,NATK,NDCY,ENV,STEREO,DRIVE,EQF,EQG,LEVEL,OVEL,NVEL,PAN,CHOKE};
typedef struct {float value,attack_coeff,decay_coeff;int age,attack,decay,linear;} Env;
typedef struct {float b0,b1,b2,a1,a2,z1,z2;} Biquad;
typedef struct {
 float banks[2][PT_FIELDS];int bank,mute,solo;
 Env amp,noise,pitch; Biquad filter[2],eq[2];
 float phase,lfo,random_lp,random_held,random_a,mod_vel,osc_vel,noise_vel;
 float pan_l,pan_r,mix_osc,mix_noise,drive,dist_n,dist_w,level,level_target,noise_comp,eq_makeup; /* πToresQ : compensation du filtre de bruit */
 float last[2],fade[2];int cross,release,active,clap_left,clap_timer,clap_gap,quiet;float clap_dcy;
 uint32_t noise_seed[2],mod_seed;uint64_t started;
 float wt_s; /* 1.2.0 : avancée du balayage WAVETABLE (1 = SCAN TIME) */
} Voice;
typedef struct {
 Voice v[8];int selected,state_valid;uint64_t clock;
 int wt_table[8][2],wt_scan[8][2];float wt_end[8][2],wt_time[8][2];uint64_t wt_dirty; /* 1.2.0, par voix et banque A/B */
 SampleIO *samples;char sample_paths[8][SP_PATH];int source[8];float tune[8][2],start[8][2];double position[8];unsigned sample_revision;int sample_dirty,sample_controls_dirty,qlink_sample_context,lcd_dirty,lcd_voice,lcd_status,marker_dirty;Sample *lcd_seen;
 uint8_t changed[8*(PT_FIELDS+2)+1+4+8+8+24];unsigned cursor;
 float sine[TABLE+1],exp2tab[TABLE+1],tanh_table[TABLE+1];
 uint32_t rng;
 uint64_t activity_until[8];uint8_t activity[8],activity_dirty[8];
 Effects fx;float fx_time_accum;float sends[8][2],send_smooth[8][2];uint8_t fx_dirty[29];
 FxNew *fxn;int fx_new;float fxn_p[FXN_COUNT],fxn_g[2];uint8_t fxn_dirty[FXN_COUNT+10];
} PT;
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
static float lookup(const float *t,float n){float p=clamp(n,0,1)*TABLE;int i=(int)p;if(i==TABLE)return t[i];return t[i]+(t[i+1]-t[i])*(p-i);}
static float sine(PT *p,float phase){phase-=floorf(phase);return lookup(p->sine,phase);}
static float ratio(PT *p,float semi){return lookup(p->exp2tab,(clamp(semi,-96,96)+96)/192);}
static float saturate(PT *p,float x){return lookup(p->tanh_table,(clamp(x,-8,8)+8)/16);}
/* πToresQ : distorsion de Microtonic mesurée (calibrage 3). Gain G = 197,46 (a/100)^3, biais -0,408,
 * écrêtage à genou quadratique (largeur 0,25), puis gain de sortie N tel que G.N suive la table mesurée. */
static const float dist_amt[33]={1,2,3,4,5,6,7,8,9,10,12,14,15,16,18,20,22,25,30,35,40,45,50,55,60,65,70,75,80,85,90,95,100};
static const float dist_gn[33]={1,1,1.001,1.002,1.003,1.006,1.009,1.013,1.019,1.026,1.045,1.075,1.103,1.141,1.258,1.498,1.84,2.521,4.121,6.374,9.378,13.24,18.06,23.95,31.02,39.38,49.12,60.35,73.19,87.74,104.1,122.4,142.7};
static float dist_clip(float u){float a=fabsf(u),y=a<.75f?a:a>1.25f?1.f:a-(a-.75f)*(a-.75f);return u<0?-y:y;}
static float dist_mt(const Voice *v,float x){if(v->dist_w>0){float c=clamp(x,-1.2f,1.2f);x+=v->dist_w*(.05f*c*c-.5f*c*c*c);}  /* faibles taux : courbure mesurée */
 return v->dist_n*(dist_clip(v->drive*x-.408f)+.408f);}
static void dist_set(Voice *v,float a){a=a<0?0:a>100?100:a;v->drive=197.46f*powf(a*.01f,3);float gn=1;
 if(a>=100)gn=dist_gn[32];else if(a>1){int i=0;while(dist_amt[i+1]<a)i++;float t=(a-dist_amt[i])/(dist_amt[i+1]-dist_amt[i]);gn=expf(logf(dist_gn[i])+t*(logf(dist_gn[i+1])-logf(dist_gn[i])));}
 v->dist_n=v->drive>0?gn/v->drive:1;v->dist_w=v->drive*(a<=14?1:a>=18?0:(18-a)*.25f);v->dist_n*=1+.2f*v->dist_w;}
static float random_sample(uint32_t *s){uint32_t x=*s;x^=x<<13;x^=x>>17;x^=x<<5;*s=x;return (float)(x>>8)*(2.f/16777216.f)-1;}
static void env_start(Env *e,float attack,float decay,int linear){
 e->age=0;e->attack=(int)(attack*.001f*SR);e->decay=(int)fmaxf(1,decay*.001f*SR);  /* πToresQ : en mode Linear, Microtonic affiche (et les .mtpreset contiennent) la durée réelle de la rampe */e->linear=linear;
 e->value=e->attack?0.001f:1.f;e->attack_coeff=e->attack?expf(logf(1000.f)/e->attack):1;  /* πToresQ : attaque exponentielle de -60 dB à 0 dB (Microtonic), au lieu de -80 dB */
 e->decay_coeff=expf(logf(.001f)/e->decay);  /* πToresQ : DECAY = temps pour -60 dB (Microtonic), au lieu de -80 dB */
}
static float env_next(Env *e){
 if(e->age<e->attack){e->value=e->linear?(float)(e->age+1)/e->attack:e->value*e->attack_coeff;}
 else if(e->age<e->attack+e->decay){e->value=e->linear?1.f-(float)(e->age-e->attack)/e->decay:e->value*e->decay_coeff;}
 else e->value=0;
 if(e->age<INT_MAX)e->age++;return e->value;
}
static void biquad_set(Biquad *b,float hz,float q,int type,float gain){
 float w=2*PI*clamp(hz,20,20000)/SR,c=cosf(w),a=sinf(w)/(2*clamp(q,.1f,10000)),a0;  /* πToresQ : Q jusqu'à 10 000 (Microtonic) */
 if(type==3){float A=powf(10,gain/40);a0=1+a/A;b->b0=(1+a*A)/a0;b->b1=-2*c/a0;b->b2=(1-a*A)/a0;b->a1=b->b1;b->a2=(1-a/A)/a0;}
 else{a0=1+a;if(type==0){b->b0=(1-c)*.5f/a0;b->b1=(1-c)/a0;b->b2=b->b0;}else if(type==2){b->b0=(1+c)*.5f/a0;b->b1=-(1+c)/a0;b->b2=b->b0;}else{b->b0=a/a0;b->b1=0;b->b2=-a/a0;}b->a1=-2*c/a0;b->a2=(1-a)/a0;}
}
static float biquad(Biquad *b,float x){float y=b->b0*x+b->z1;b->z1=b->b1*x-b->a1*y+b->z2;b->z2=b->b2*x-b->a2*y;return y;}
static float *values(Voice *v){return v->banks[v->bank];}
/* πToresQ : énergie de la réponse impulsionnelle d'un biquad (bruit blanc en entrée -> variance x énergie). */
static float bq_energy(const Biquad *b){Biquad t=*b;t.z1=t.z2=0;float e=0,x=1;for(int i=0;i<4096;i++){float y=biquad(&t,x);x=0;e+=y*y;}return e;}
static void cache(Voice *v){float *f=values(v);float angle=(f[PAN]/100+1)*PI*.25f;
 v->pan_l=cosf(angle);v->pan_r=sinf(angle);{float m=f[MIX]/100;v->mix_osc=m<=.5f?1.f:powf(2*(1-m),3);v->mix_noise=m>=.5f?1.f:powf(2*m,3);}  /* πToresQ : loi de Microtonic mesurée (cube ; les deux à plein niveau à 50/50) */
 dist_set(v,f[DRIVE]);v->level_target=f[LEVEL]<=-69.9f?0.f:powf(10,f[LEVEL]/20);  /* πToresQ : LEVEL en dB, -inf..+10 */
 v->random_a=1-expf(-2*PI*clamp(f[RATE],0,20000)/SR);
 for(int k=0;k<2;k++){biquad_set(&v->filter[k],f[CUT],f[RES],(int)f[FILTER],0);biquad_set(&v->eq[k],f[EQF],f[EQG]<0?2.f:.5f,3,f[EQG]);}  /* πToresQ : cloche RBJ, Q 2 en atténuation, 0,5 en accentuation (ajusté à 0,1 dB) */
 v->eq_makeup=f[EQG]>0?powf(10,-f[EQG]/40):1.f;  /* πToresQ : accentuation suivie de -g/2 sur tout le signal, comme Microtonic */
 v->noise_comp=1.2247f/sqrtf(fmaxf(bq_energy(&v->filter[0]),1e-9f));
 { /* πToresQ : correction mesurée selon le Q (calibrage 2, filtre à 1 kHz), en dB, interpolée en log(Q) */
  static const float qs[9]={.71f,1,2,5,10,20,100,1000,10000};
  static const float cd[3][9]={{0,.2f,.5f,3.f,4.1f,4.f,.9f,-1.4f,-10.7f},{0,.1f,1.3f,3.7f,4.5f,4.2f,.5f,-1.5f,-10.8f},{0,0,.3f,.3f,2.1f,3.3f,.7f,-1.4f,-10.7f}};
  int m=(int)f[FILTER];if(m<0||m>2)m=0;float q=clamp(f[RES],.71f,10000),c=0;
  for(int i=0;i<8;i++)if(q<=qs[i+1]){float t=(logf(q)-logf(qs[i]))/(logf(qs[i+1])-logf(qs[i]));c=cd[m][i]+(cd[m][i+1]-cd[m][i])*t;break;}
  v->noise_comp*=powf(10,c/20);}  /* πToresQ : bruit filtré ramené au RMS d'un sinus plein niveau, comme Microtonic */
}
static void notify_voice(PT *p,int v){for(int i=0;i<PT_FIELDS+2;i++)p->changed[1+v*(PT_FIELDS+2)+i]=1;if(v==p->selected)for(int i=0;i<24;i++)p->changed[1+8*(PT_FIELDS+2)+4+8+8+i]=1;p->changed[1+8*(PT_FIELDS+2)+4+8+v]=1;}
static void release(Voice *v){if(v->active)v->release=48;}
static void sample_release(Voice *v){if(v->active){v->fade[0]=v->last[0];v->fade[1]=v->last[1];v->cross=32;release(v);}}
static float velocity(float val,float sensitivity){return clamp(1-(1-val)*sensitivity/100,0,1);}
/* πToresQ : vélocité de l'oscillateur et du bruit mesurée sur Microtonic (calibrage 2) : le gain ne dépend que de
 * x = sensibilité x (1 - vélocité/127) ; table en dB (x = 0 ... 0,874), puis extinction linéaire jusqu'à x = 1. */
/* πToresQ : période des rafales du mode Mod en fonction de l'attaque (ms), mesurée sur Microtonic */
static float nmod_period(float a){static const float as[6]={10,30,100,300,1000,3000},ps[6]={5,10,25,42.857f,62.5f,78.947f};
 if(a<=as[0])return a*.5f;int i=0;while(i<4&&a>as[i+1])i++;float t=logf(a/as[i])/logf(as[i+1]/as[i]);return expf(logf(ps[i])+t*(logf(ps[i+1])-logf(ps[i])));}
static float velocity_mt(float val,float sensitivity){
 static const float xs[9]={0.f,.1181f,.2441f,.3701f,.4961f,.6220f,.7480f,.8740f,1.f};
 static const float db[8]={0.f,-5.51f,-11.55f,-17.86f,-24.52f,-31.77f,-40.1f,-51.f};
 float x=clamp(sensitivity/100*(1-val),0,1);if(x>=1.f)return 0.f;
 for(int i=0;i<7;i++)if(x<=xs[i+1]){float t=(x-xs[i])/(xs[i+1]-xs[i]);return powf(10,(db[i]+(db[i+1]-db[i])*t)/20);}
 float t=(x-xs[7])/(xs[8]-xs[7]);return powf(10,db[7]/20)*(1-t);}
static void trigger(PT *p,int index,int vel){Voice *v=&p->v[index];float *f=values(v);int solo=0;for(int i=0;i<8;i++)solo|=p->v[i].solo;
 if(v->mute||(solo&&!v->solo))return;
 int group=(int)f[CHOKE];if(group)for(int i=0;i<8;i++)if(i!=index&&(int)values(&p->v[i])[CHOKE]==group){if(i<index&&p->v[i].active&&p->v[i].started==p->clock)return;release(&p->v[i]);}
 p->activity_until[index]=p->clock+6174;if(!p->activity[index]){p->activity[index]=1;p->activity_dirty[index]=1;}
 v->fade[0]=v->last[0];v->fade[1]=v->last[1];v->cross=v->active?32:0;v->active=1;v->quiet=0;  /* πToresQ : pas de fondu si la voix était éteinte (Microtonic attaque franc) */
 v->release=0;v->started=p->clock;v->phase=p->source[index]?0:.125f;  /* πToresQ : Microtonic démarre à 1/8 de cycle */
 v->wt_s=0;v->lfo=0;p->position[index]=p->samples&&p->samples->current[index]?p->start[index][v->bank]*.01*p->samples->current[index]->frames:0;
 float norm=vel/127.f;v->osc_vel=velocity_mt(norm,f[OVEL]);v->noise_vel=velocity_mt(norm,f[NVEL]);{float x=clamp(f[MVEL]/100*(1-norm),0,1);v->mod_vel=(1-x)*(1-x);}  /* πToresQ : loi mesurée (calibrage 4) */
 v->random_held=random_sample(&v->mod_seed);v->random_lp=v->random_held;
 env_start(&v->amp,f[ATK],f[DCY],0);env_start(&v->noise,(int)f[ENV]==2?0:f[NATK],(int)f[ENV]==2&&f[NATK]>0?nmod_period(f[NATK])*60/23.5f:f[NDCY],(int)f[ENV]==1);
 env_start(&v->pitch,0,fmaxf(1,f[RATE]),0);
 /* πToresQ : mode Mod de Microtonic (calibrage 5) : pendant l'attaque, rafales relancées N fois (période P(attaque),
  * -23,5 dB par période), la dernière à la fin de l'attaque, suivie du decay normal. */
 v->clap_left=0;if((int)f[ENV]==2&&f[NATK]>0){float P=nmod_period(f[NATK]);int N=(int)lroundf(f[NATK]/P);if(N<1)N=1;
  v->clap_left=N;v->clap_gap=(int)fmaxf(1,f[NATK]/N*.001f*SR);v->clap_timer=v->clap_gap;v->clap_dcy=P*60/23.5f;}
 for(int k=0;k<2;k++){v->filter[k].z1=v->filter[k].z2=0;v->eq[k].z1=v->eq[k].z2=0;}
}
static float blep(float t,float dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
static float osc(PT *p,Voice *v,float hz,float morph){
 float t=v->phase,dt=clamp(hz/SR,.00001f,.45f),w=morph*.03f,result;
 /* πToresQ : formes alignées sur Microtonic : triangle en phase avec le sinus, dent de scie descendante */
 float tt=t+.25f;tt-=floorf(tt);float tri=1-4*fabsf(tt-.5f);
 if(w<1){float sn=sine(p,t);result=w==0?sn:sn+(tri-sn)*w;}
 else if(w<2){float saw=1-2*t+blep(t,dt);result=tri+(saw-tri)*(w-1);}
 else{float saw=1-2*t+blep(t,dt),sq=-((t<.5f?1:-1)+blep(t,dt)-blep(fmodf(t+.5f,1),dt));result=saw+(sq-saw)*(w-2);}
 v->phase+=dt;if(v->phase>=1)v->phase-=1;
 /* πToresQ : formes ramenées au RMS du sinus, comme Microtonic (triangle et dent de scie x1,2247 ; carré x0,7071) */
 float g=w<1?1+.2247f*w:w<2?1.2247f:1.2247f+(.7071f-1.2247f)*(w-2);return result*g;
}
/* 1.2.0 : source WAVETABLE. POS = champ WAVE ; TABLE, END, SCAN TIME et SCAN sont rangés hors des 24 champs
 * (comme TUNE/START), un jeu par banque A/B. Les sources SYNTH et SAMPLE ne changent pas. */
#define WT_END_DEF 100.f
#define WT_TIME_DEF 200.f
static const char *const wt_table_names[WT_TABLES]={"PWM","HARMONICS","FORMANT","SYNC","FOLD","CRUSH","FM","NOISE"};
static const char *const wt_scan_names[3]={"ONE","LOOP","PING-PONG"};
static void wt_defaults(PT *p){for(int v=0;v<8;v++)for(int b=0;b<2;b++){p->wt_table[v][b]=0;p->wt_scan[v][b]=0;p->wt_end[v][b]=WT_END_DEF;p->wt_time[v][b]=WT_TIME_DEF;}}
static int wt_is_default(PT *p){for(int v=0;v<8;v++){if(p->source[v]==2)return 0;for(int b=0;b<2;b++)if(p->wt_table[v][b]||p->wt_scan[v][b]||p->wt_end[v][b]!=WT_END_DEF||p->wt_time[v][b]!=WT_TIME_DEF)return 0;}return 1;}
/* Notifications : bits 0..31 = v<n>_wt_table/end/time/scan, 32..40 = tone_q0..tone_q8. */
static void wt_mark(PT *p){p->wt_dirty|=(1ull<<41)-1;}
static void wt_mark_voice(PT *p,int v){p->wt_dirty|=(15ull<<(4*v))|(511ull<<32);}
static float wt_osc(PT *p,Voice *v,int i,float hz){int b=v->bank;float *f=values(v);float dt=clamp(hz/SR,.00001f,.45f);
 float u=wt_scan_shape(p->wt_scan[i][b],v->wt_s);v->wt_s+=1000.f/(p->wt_time[i][b]*SR);if(v->wt_s>4.f)v->wt_s=p->wt_scan[i][b]==0?2.f:v->wt_s-4.f;
 float start=f[WAVE]/100,pos=start+(p->wt_end[i][b]/100-start)*u;
 float r=wt_read(p->wt_table[i][b],pos,v->phase,wt_level(dt));v->phase+=dt;if(v->phase>=1)v->phase-=1;return r;}
/* SOURCE : valeur du paramètre (0 SYNTH, 1 WAVETABLE, 2 SAMPLE) <-> code interne et d'état (0 SYNTH, 1 SAMPLE, 2 WAVETABLE).
 * SAMPLE reste la valeur haute du paramètre : automations et p-locks enregistrés avant la 1.2.0 restent valides. */
static int source_from_param(float x){int i=(int)roundf(clamp(x,0,2));return i==0?0:i==1?2:1;}
static int source_to_param(int s){return s==0?0:s==2?1:2;}
/* 1.2.0 : alias TONE (tone_q0..8) selon la source de la voix affichée, dans l'ordre des Q-Links de l'onglet.
 * SYNTH : FREQUENCY, WAVE MORPH, AMP ATTACK, AMP DECAY, PITCH AMOUNT, PITCH TIME / RATE, PITCH VELOCITY, -, -.
 * SAMPLE : idem avec TUNE, START en tête. WAVETABLE : FREQUENCY, POS, END, SCAN TIME, puis les 5 réglages AMP / PITCH. */
enum {TQ_NONE=-1,TQ_END=-2,TQ_TIME=-3,TQ_TUNE=-4,TQ_START=-5};
static int tone_target(PT *p,int v,int i){static const int base[7]={FREQ,WAVE,ATK,DCY,AMT,RATE,MVEL},wt[9]={FREQ,WAVE,TQ_END,TQ_TIME,ATK,DCY,AMT,RATE,MVEL};
 if(i<0||i>8)return TQ_NONE;int src=p->source[v];if(src==2)return wt[i];if(i>6)return TQ_NONE;if(src==1&&i<2)return i==0?TQ_TUNE:TQ_START;return base[i];}
#include "fx_new_engine.h"
/* 1.1.0 : mode NEW. Bus collectés par bloc, effets NEW en parallèle, mêmes ON/RETURN que CLASSIC (rampe sur le bloc). */
static void render_new(PT *p,int16_t *out,int frames,int usefx,const float *sum,const float *rev,const float *del){
 float wr[256],wd[256];if(usefx)fxn_process(p->fxn,rev,del,wr,wd,frames);else for(int i=0;i<frames*2;i++)wr[i]=wd[i]=0;
 float tr=p->fx.param[REV_ON]>.5f?p->fx.param[REV_RETURN]/100:0,td=p->fx.param[DEL_ON]>.5f?p->fx.param[DEL_RETURN]/100:0,r0=p->fxn_g[0],d0=p->fxn_g[1];
 for(int n=0;n<frames;n++){float t=(n+1.f)/frames,gr=r0+(tr-r0)*t,gd=d0+(td-d0)*t;for(int k=0;k<2;k++)out[n*2+k]=(int16_t)(clamp((sum[n*2+k]+wr[n*2+k]*gr+wd[n*2+k]*gd)*OUT_GAIN,-1,1)*32767);}
 p->fxn_g[0]=tr;p->fxn_g[1]=td;}
/* 1.1.1 : import d'un kit .mtpreset, appliqué au début du rendu (fil audio),
 * sans allocation ni verrou. Les 8 voix reçoivent le même son en A et B,
 * passent en SYNTH, sans mute ni solo, sur la banque A ; sends à 0. Les
 * réglages des effets, les samples chargés et les réglages TUNE/START restent. */
static void kit_apply(PT *p,const MTKit *k){
 for(int v=0;v<8;v++){Voice *voice=&p->v[v];sample_release(voice);
  for(int b=0;b<2;b++)memcpy(voice->banks[b],k->values[v],sizeof k->values[v]);
  voice->bank=0;voice->mute=voice->solo=0;p->source[v]=0;
  for(int s=0;s<2;s++){p->sends[v][s]=0;p->fx_dirty[v*2+s]=1;}
  cache(voice);notify_voice(p,v);}
 p->sample_dirty=1;if(!p->sample_controls_dirty)p->sample_controls_dirty=1;p->changed[0]=1;wt_mark(p);
}
static void render(void *ptr,int16_t *out,int frames){PT *p=ptr;
 if(p->samples){MTKit *kit=sp_kit_take(p->samples);if(kit){kit_apply(p,kit);sp_kit_retire(p->samples,kit);}}
 if(p->samples)for(int i=0;i<8;i++)if(sp_commit(p->samples,i)){sample_release(&p->v[i]);p->sample_dirty=1;}Sample *sample_data[8]={0};int sample_ready[8]={0};if(p->samples)for(int i=0;i<8;i++){sample_data[i]=p->samples->current[i];sample_ready[i]=sample_data[i]&&atomic_load(&p->samples->status[i])==2&&!strcmp(sample_data[i]->path,p->sample_paths[i]);}int usefx=p->fx.rev_left||p->fx.del_left;const int nf=p->fx_new&&p->fxn;if(nf&&fxn_busy(p->fxn))usefx=1;float nb_sum[256],nb_rev[256],nb_del[256];
 for(int i=0;i<8;i++)if(p->v[i].active&&(p->sends[i][0]>0||p->sends[i][1]>0||p->send_smooth[i][0]>1e-7f||p->send_smooth[i][1]>1e-7f))usefx=1;
 for(int n=0;n<frames;n++){
 float sum[2]={0,0},rev[2]={0,0},del[2]={0,0};for(int i=0;i<8;i++){
 if(usefx)for(int k=0;k<2;k++){p->send_smooth[i][k]+=.002f*(p->sends[i][k]/100-p->send_smooth[i][k]);if(p->send_smooth[i][k]<1e-7f)p->send_smooth[i][k]=0;}Voice *v=&p->v[i];if(!v->active)continue;float *f=values(v),mod;
 if((int)f[MODE]==0)mod=env_next(&v->pitch)*f[AMT];else if((int)f[MODE]==1){mod=sine(p,v->lfo+.25f)*f[AMT]*.5f;v->lfo+=clamp(f[RATE],0,2000)/SR;v->lfo-=floorf(v->lfo);}  /* πToresQ : ±AMT/2, départ en cosinus (Microtonic) */
 else{v->lfo+=clamp(f[RATE],0,20000)/SR;if(v->lfo>=1){v->lfo-=floorf(v->lfo);v->random_held=random_sample(&v->mod_seed);}mod=v->random_held*f[AMT]*.5f;}  /* πToresQ : bruit échantillonné-bloqué à RATE Hz, ±AMT/2 */
 float amp_value=env_next(&v->amp);float envelope=amp_value*v->osc_vel*v->mix_osc;float tone=0,tone_r=0;
 if(!p->source[i])tone=tone_r=osc(p,v,clamp(f[FREQ]*ratio(p,mod*v->mod_vel),1,SR*.45f),f[WAVE])*amp_value*v->osc_vel*v->mix_osc;
 else if(p->source[i]==2)tone=tone_r=wt_osc(p,v,i,clamp(f[FREQ]*ratio(p,mod*v->mod_vel),1,SR*.45f))*amp_value*v->osc_vel*v->mix_osc;
 else if(sample_ready[i]){Sample *sample=sample_data[i];double at=p->position[i];if(sample&&at<sample->frames){unsigned a=(unsigned)at,b=a+1<sample->frames?a+1:a;float t=(float)(at-a);tone=(sample->data[a*sample->channels]+(sample->data[b*sample->channels]-sample->data[a*sample->channels])*t)*envelope;if(sample->channels==2)tone_r=(sample->data[a*2+1]+(sample->data[b*2+1]-sample->data[a*2+1])*t)*envelope;else tone_r=tone;float tail=(sample->frames-at)<32?(float)((sample->frames-at)/32):1;tone*=tail;tone_r*=tail;p->position[i]+=sample->rate/SR*ratio(p,p->tune[i][v->bank]+mod*v->mod_vel);}}
 if(v->clap_left&&--v->clap_timer<=0){v->clap_left--;v->clap_timer=v->clap_gap;env_start(&v->noise,0,v->clap_left?v->clap_dcy:f[NDCY],0);}
 float noise=env_next(&v->noise)*v->noise_vel*v->mix_noise;
 float nl=0,nr=0;if(v->mix_noise>0){nl=biquad(&v->filter[0],random_sample(&v->noise_seed[0]))*v->noise_comp;nr=f[STEREO]>.5f?biquad(&v->filter[1],random_sample(&v->noise_seed[1]))*v->noise_comp:nl;}
 v->level+=.002f*(v->level_target-v->level);
 for(int k=0;k<2;k++){float x=(k?tone_r:tone)+(k?nr:nl)*noise;if(f[DRIVE]>.01f)x=dist_mt(v,x);if(fabsf(f[EQG])>.001f)x=biquad(&v->eq[k],x)*v->eq_makeup;
 x*=v->level*(k?v->pan_r:v->pan_l);if(v->cross)x=x*(1-v->cross/32.f)+v->fade[k]*(v->cross/32.f);if(v->release)x*=v->release/48.f;v->last[k]=x;sum[k]+=x;if(usefx){rev[k]+=x*p->send_smooth[i][0];del[k]+=x*p->send_smooth[i][1];}}
 v->quiet=fabsf(v->last[0])+fabsf(v->last[1])<3e-6f?v->quiet+1:0;  /* πToresQ : laisser sonner les queues de filtre et d'EQ */
 if(v->cross)v->cross--;if(v->release&&!--v->release)v->active=0;
 if((v->amp.value==0||v->mix_osc==0||(p->source[i]==1&&(!sample_ready[i]||p->position[i]>=sample_data[i]->frames)))&&(v->noise.value==0||v->mix_noise==0)&&(!v->clap_left||v->mix_noise==0)&& !v->cross&&v->quiet>=512)v->active=0;
 }if(nf){for(int k=0;k<2;k++){nb_sum[n*2+k]=sum[k];nb_rev[n*2+k]=rev[k];nb_del[n*2+k]=del[k];}p->clock++;continue;}
 float wet[2]={0,0};if(usefx)fx_process(&p->fx,rev,del,wet);for(int k=0;k<2;k++)out[n*2+k]=(int16_t)(clamp((sum[k]+wet[k])*OUT_GAIN,-1,1)*32767);p->clock++;
}if(nf)render_new(p,out,frames,usefx,nb_sum,nb_rev,nb_del);
 for(int i=0;i<8;i++)if(p->activity[i]&&p->clock>=p->activity_until[i]){p->activity[i]=0;p->activity_dirty[i]=1;}
}
static void *create(const char *dir){(void)dir;PT *p=calloc(1,sizeof *p);if(!p)return NULL;p->state_valid=1;p->samples=sp_create();p->rng=0x70695443;wt_init();wt_defaults(p);fx_init(&p->fx);p->fxn=fxn_create();p->fx_new=1;for(int i=0;i<FXN_COUNT;i++)p->fxn_p[i]=fxn_defaults[i];
 for(int i=0;i<=TABLE;i++){float t=(float)i/TABLE;p->sine[i]=sinf(2*PI*t);p->exp2tab[i]=exp2f(-8+16*t);p->tanh_table[i]=tanhf(-8+16*t);}
 for(int i=0;i<8;i++){Voice *v=&p->v[i];for(int j=0;j<PT_FIELDS;j++)v->banks[0][j]=v->banks[1][j]=pt_fields[j].def;v->noise_seed[0]=123456789+i*977;v->noise_seed[1]=987654321+i*991;v->mod_seed=1009+i*997;cache(v);v->level=v->level_target;}
 return p;
}
static void destroy(void *ptr){PT *p=ptr;sp_destroy(p->samples);fxn_destroy(p->fxn);free(p);}
static int parse_key(const char *k,int *v,int *f){int n=0;if(sscanf(k,"v%d_%n",v,&n)!=1||*v<0||*v>7||n<3)return 0;for(int j=0;j<PT_FIELDS;j++)if(!strcmp(k+n,pt_fields[j].key)){*f=j;return 1;}if(!strcmp(k+n,"mute")){*f=PT_FIELDS;return 1;}if(!strcmp(k+n,"solo")){*f=PT_FIELDS+1;return 1;}return 0;}
static int alias(const char *k,int *field){int page,i,n=0;if(sscanf(k,"q%d_%d%n",&page,&i,&n)==2&&k[n]==0&&page>=0&&page<3&&i>=0&&i<8){*field=page*8+i;return 1;}return 0;}
static void change(PT *p,int v,int f,float x){Voice *voice=&p->v[v];float old=f==PT_FIELDS?voice->mute:f==PT_FIELDS+1?voice->solo:values(voice)[f];if(f>=PT_FIELDS)x=x>.5f;else{x=clamp(x,pt_fields[f].lo,pt_fields[f].hi);if(pt_fields[f].options)x=roundf(x);}if(old==x)return;if(f>=PT_FIELDS){int on=x>.5f;if(f==PT_FIELDS)voice->mute=on;else voice->solo=on;int solo=0;for(int i=0;i<8;i++)solo|=p->v[i].solo;for(int i=0;i<8;i++)if(p->v[i].mute||(solo&&!p->v[i].solo))release(&p->v[i]);}else{const PTField *d=&pt_fields[f];x=clamp(x,d->lo,d->hi);if(d->options)x=roundf(x);values(voice)[f]=x;cache(voice);}if(v==p->selected&&f<PT_FIELDS&&!p->sample_controls_dirty)p->sample_controls_dirty=1;p->changed[1+v*(PT_FIELDS+2)+f]=1;if(v==p->selected&&f<PT_FIELDS)p->changed[1+8*(PT_FIELDS+2)+4+8+8+f]=1;}
static int protected(int f){return f==LEVEL||f==PAN||f==CHOKE;}
static void randomize(PT *p,int small){Voice *v=&p->v[p->selected];if(!v->bank){memcpy(v->banks[1],v->banks[0],sizeof v->banks[0]);p->tune[p->selected][1]=p->tune[p->selected][0];p->start[p->selected][1]=p->start[p->selected][0];{int i=p->selected;p->wt_table[i][1]=p->wt_table[i][0];p->wt_end[i][1]=p->wt_end[i][0];p->wt_time[i][1]=p->wt_time[i][0];p->wt_scan[i][1]=p->wt_scan[i][0];}v->bank=1;}
 float *f=values(v);for(int j=0;j<PT_FIELDS;j++){if(protected(j)||(p->source[p->selected]==1&&(j==FREQ||j==WAVE)))continue;const PTField *d=&pt_fields[j];float u=(random_sample(&p->rng)+1)*.5f;
 float lo=d->lo,hi=d->hi;if(j==FREQ)hi=10000;if(j==ATK||j==NATK)hi=80;if(j==DCY||j==NDCY){lo=10;hi=1800;}if(j==CUT||j==EQF)hi=18000;if(j==DRIVE)hi=40;if(j==EQG){lo=-9;hi=9;}if(j==RES)hi=5;
 float x=small?f[j]+(u-.5f)*(hi-lo)*.08f:lo+u*(hi-lo);if(!small&&(j==FREQ||j==CUT||j==EQF||j==DCY||j==NDCY))x=fmaxf(lo,1)*powf(hi/fmaxf(lo,1),u);if(d->options)x=small?f[j]:floorf(u*d->options);f[j]=clamp(d->options?roundf(x):x,d->lo,d->hi);}
 if(p->source[p->selected]==2){int i=p->selected,b=v->bank;float u=(random_sample(&p->rng)+1)*.5f;p->wt_end[i][b]=clamp(small?p->wt_end[i][b]+(u-.5f)*8:u*100,0,100);u=(random_sample(&p->rng)+1)*.5f;p->wt_time[i][b]=clamp(small?p->wt_time[i][b]*(1+(u-.5f)*.2f):10*powf(200,u),1,10000);if(!small){p->wt_table[i][b]=(int)((random_sample(&p->rng)+1)*.5f*WT_TABLES)%WT_TABLES;p->wt_scan[i][b]=(int)((random_sample(&p->rng)+1)*.5f*3)%3;}wt_mark_voice(p,i);}
 if(p->source[p->selected]==1){int i=p->selected,b=v->bank;float u=random_sample(&p->rng);p->tune[i][b]=clamp(small?p->tune[i][b]+u:12*u,-48,48);p->start[i][b]=clamp(small?p->start[i][b]+random_sample(&p->rng):5*(random_sample(&p->rng)+1),0,99.9f);}
 cache(v);notify_voice(p,p->selected);p->sample_dirty=1;
}
static int sp_hex_value(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static int sample_state_read(const char **text,int source[8],float tune[8][2],float start[8][2],char paths[8][SP_PATH]){
 const char *s=*text;while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;
 if(!*s||!strncmp(s,"WT1 ",4)){*text=s;return 1;}if(strncmp(s,"SM1 ",4))return 0;s+=4;
 for(int v=0;v<8;v++){int n=0;if(sscanf(s,"%d %n",&source[v],&n)!=1||!n||source[v]<0||source[v]>2)return 0;s+=n;
 for(int b=0;b<2;b++){char *end;errno=0;tune[v][b]=strtof(s,&end);if(errno||end==s||!isfinite(tune[v][b])||tune[v][b]<-48||tune[v][b]>48)return 0;s=end;start[v][b]=strtof(s,&end);if(errno||end==s||!isfinite(start[v][b])||start[v][b]<0||start[v][b]>99.9f)return 0;s=end;}
 while(*s==' ')s++;if(*s=='-')s++;else {int at=0;while(*s&&*s!=' '){if(at>=SP_PATH-1)return 0;int a=sp_hex_value(s[0]),b=s[0]?sp_hex_value(s[1]):-1;if(a<0||b<0||!(a*16+b))return 0;paths[v][at++]=(char)(a*16+b);s+=2;}paths[v][at]=0;if(paths[v][0]!='/')return 0;}
 while(*s==' ')s++;
 }while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;if(*s&&strncmp(s,"WT1 ",4))return 0;*text=s;return 1;
}
/* 1.2.0 : bloc optionnel WT1, après SM1 (absent = réglages par défaut). 8 voix x 2 banques : TABLE END TIME SCAN. */
static int wt_state_read(const char **text,int table[8][2],float end_[8][2],float time_[8][2],int scan[8][2]){
 const char *s=*text;while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;if(!*s){*text=s;return 1;}if(strncmp(s,"WT1 ",4))return 0;s+=4;
 for(int v=0;v<8;v++)for(int b=0;b<2;b++){int n=0;char *e;if(sscanf(s,"%d %n",&table[v][b],&n)!=1||!n||table[v][b]<0||table[v][b]>=WT_TABLES)return 0;s+=n;
  errno=0;end_[v][b]=strtof(s,&e);if(errno||e==s||!isfinite(end_[v][b])||end_[v][b]<0||end_[v][b]>100)return 0;s=e;
  errno=0;time_[v][b]=strtof(s,&e);if(errno||e==s||!isfinite(time_[v][b])||time_[v][b]<1||time_[v][b]>10000)return 0;s=e;
  n=0;if(sscanf(s," %d %n",&scan[v][b],&n)!=1||!n||scan[v][b]<0||scan[v][b]>2)return 0;s+=n;}
 while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;if(*s)return 0;*text=s;return 1;
}

/* 1.3.0 : conversion d'un état PT1 (πToniC 1.0–1.2.0, ancien moteur) vers les plages du moteur πToresQ.
 * Valeur contrôlée d'abord dans son ancienne plage. LEVEL 0–100 % -> dB, en gardant le volume de sortie
 * (ancien gain 0,25, nouveau OUT_GAIN : -4,9 dB) ; DRIVE 0–50 dB -> 0–100 % (règle d'import de la 1.1.2 : % = 2 x dB) ;
 * RESONANCE 0,1–20 inchangée. Les autres champs gardent leurs plages et leurs valeurs. */
static int legacy_field(int f,float *x){
 if(f==LEVEL){if(*x<0||*x>100)return 0;float db=*x<=0?-70.f:20*log10f(*x/100)+20*log10f(.25f/OUT_GAIN);*x=db<-70?-70:db>10?10:db;return 1;}
 if(f==DRIVE){if(*x<0||*x>50)return 0;*x=*x*2;return 1;}
 if(f==RES)return *x>=.1f&&*x<=20;
 return 1;}
static void state_set(PT *p,const char *str){Voice staged[8];memcpy(staged,p->v,sizeof staged);const char *s=str;int n=0,selected;
 p->state_valid=0;int legacy=0;if(sscanf(s,"PT2 %d %n",&selected,&n)!=1||!n){n=0;if(sscanf(s,"PT1 %d %n",&selected,&n)!=1||!n)return;legacy=1;}  /* 1.3.0 : PT1 = état 1.0–1.2.0, converti */
 if(selected<0||selected>7)return;s+=n;
 for(int v=0;v<8;v++){int bank,mute,solo;n=0;if(sscanf(s,"%d %d %d %n",&bank,&mute,&solo,&n)!=3||!n||bank<0||bank>1||mute<0||mute>1||solo<0||solo>1)return;s+=n;staged[v].bank=bank;staged[v].mute=mute;staged[v].solo=solo;
 for(int b=0;b<2;b++)for(int f=0;f<PT_FIELDS;f++){char *end;errno=0;float x=strtof(s,&end);const PTField *d=&pt_fields[f];if(end==s||errno||!isfinite(x))return;if(legacy&&!legacy_field(f,&x))return;if(x<d->lo||x>d->hi||(d->options&&x!=roundf(x)))return;staged[v].banks[b][f]=x;s=end;}}
 float send[8][2]={{0}},fx[FX_COUNT];memcpy(fx,fx_defaults,sizeof fx);
 while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;
 if(!strncmp(s,"FX1 ",4)){s+=4;
 for(int i=0;i<28;i++){char *end;errno=0;float x=strtof(s,&end);float lo=i<16?0:fx_lo[i-16],hi=i<16?100:fx_hi[i-16];
 if(end==s||errno||!isfinite(x)||x<lo||x>hi||(i>=16&&(i-16==REV_ON||i-16==DEL_ON||i-16==DEL_SYNC||i-16==DEL_DIV)&&x!=roundf(x)))return;
 if(i<16)send[i/2][i%2]=x;else fx[i-16]=x;s=end;}
 while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;}
 int fx_new=0;float fxn[FXN_COUNT];memcpy(fxn,fxn_defaults,sizeof fxn);
 if(!strncmp(s,"FX2 ",4)){s+=4;char *end;errno=0;float m=strtof(s,&end);if(end==s||errno||(m!=0&&m!=1))return;fx_new=(int)m;s=end;
 for(int i=0;i<FXN_COUNT;i++){errno=0;float x=strtof(s,&end);if(end==s||errno||!isfinite(x)||x<fxn_lo[i]||x>fxn_hi[i]||(fxn_int[i]&&x!=roundf(x)))return;fxn[i]=x;s=end;}
 while(*s==' '||*s=='\n'||*s=='\r'||*s=='\t')s++;}
 int sources[8]={0};float tunes[8][2]={{0}},starts[8][2]={{0}};char paths[8][SP_PATH]={{0}};if(!sample_state_read(&s,sources,tunes,starts,paths))return;
 int wtt[8][2],wts[8][2];float wte[8][2],wtm[8][2];for(int v=0;v<8;v++)for(int b=0;b<2;b++){wtt[v][b]=wts[v][b]=0;wte[v][b]=WT_END_DEF;wtm[v][b]=WT_TIME_DEF;}if(!wt_state_read(&s,wtt,wte,wtm,wts))return;
 if(p->samples&&memcmp(p->sample_paths,paths,sizeof paths)){if(!sp_start(p->samples))return;pthread_mutex_lock(&p->samples->mutex); /* 1.0.4 : attendre, ne plus rejeter l'état */for(int v=0;v<8;v++){memcpy(p->samples->requested[v],paths[v],SP_PATH);atomic_fetch_add(&p->samples->request[v],1);atomic_store(&p->samples->status[v],paths[v][0]?1:0);}pthread_mutex_unlock(&p->samples->mutex);p->samples->browser=0;}
 if(p->samples)p->samples->browser=0;
 memcpy(p->sample_paths,paths,sizeof paths);memcpy(p->source,sources,sizeof sources);memcpy(p->tune,tunes,sizeof tunes);memcpy(p->start,starts,sizeof starts);p->sample_dirty=1;
 memcpy(p->wt_table,wtt,sizeof wtt);memcpy(p->wt_end,wte,sizeof wte);memcpy(p->wt_time,wtm,sizeof wtm);memcpy(p->wt_scan,wts,sizeof wts);wt_mark(p);
 memcpy(p->sends,send,sizeof send);memset(p->send_smooth,0,sizeof p->send_smooth);
 float bpm=p->fx.bpm;if(p->fx.rev_left||p->fx.del_left)fx_init(&p->fx);p->fx.bpm=bpm;memcpy(p->fx.param,fx,sizeof fx);p->fx.ready=0;p->fx_time_accum=0;fx_cache(&p->fx);memset(p->fx_dirty,1,sizeof p->fx_dirty);
 fxn_apply_all(p,fx_new,fxn);
 for(int v=0;v<8;v++){memcpy(p->v[v].banks,staged[v].banks,sizeof staged[v].banks);p->v[v].bank=staged[v].bank;p->v[v].mute=staged[v].mute;p->v[v].solo=staged[v].solo;p->v[v].active=0;if(p->activity[v]){p->activity[v]=0;p->activity_dirty[v]=1;}cache(&p->v[v]);notify_voice(p,v);}p->selected=selected;p->changed[0]=1;p->state_valid=1;
}
static void sample_change(PT *p){if(!p->sample_dirty)p->sample_dirty=1;}
static void sample_controls(PT *p){p->marker_dirty=1;if(!p->sample_controls_dirty)p->sample_controls_dirty=1;}
static int sample_set(PT *p,const char *key,const char *val){SampleIO *io=p->samples;int v=p->selected,n=0,i;char *end;float x=strtof(val,&end);int numeric=end!=val&&!*end&&isfinite(x);
 if(!strcmp(key,"sample_path")){if(io&&sp_request(io,v,val)){snprintf(p->sample_paths[v],SP_PATH,"%s",val);sample_release(&p->v[v]);sample_change(p);}return 1;}
 if(!strcmp(key,"browse_path_set")){if(io)sp_nav(io,val);return 1;}
 if(!numeric)return 0;
 if(!strcmp(key,"source")){int mode=source_from_param(x);if(p->source[v]!=mode){p->source[v]=mode;sample_release(&p->v[v]);sample_change(p);}return 1;}
 if(sscanf(key,"v%d_source%n",&i,&n)==1&&key[n]==0&&i>=0&&i<8){int mode=source_from_param(x);if(p->source[i]!=mode){p->source[i]=mode;sample_release(&p->v[i]);sample_change(p);}return 1;}
 if(sscanf(key,"v%d_sample_tune%n",&i,&n)==1&&key[n]==0&&i>=0&&i<8){p->tune[i][p->v[i].bank]=clamp(x,-48,48);sample_controls(p);return 1;}
 if(sscanf(key,"v%d_sample_start%n",&i,&n)==1&&key[n]==0&&i>=0&&i<8){p->start[i][p->v[i].bank]=clamp(x,0,99.9f);sample_controls(p);return 1;}
 if(!strcmp(key,"sample_tune")){p->tune[v][p->v[v].bank]=clamp(x,-48,48);sample_controls(p);return 1;}
 if(!strcmp(key,"sample_start")){p->start[v][p->v[v].bank]=clamp(x,0,99.9f);sample_controls(p);return 1;}
 if(sscanf(key,"tone_q%d%n",&i,&n)==1&&key[n]==0&&i>=0&&i<9){int t=tone_target(p,v,i),b=p->v[v].bank;x=clamp(x,0,1);
 if(t==TQ_NONE)return 1;
 if(t==TQ_TUNE)p->tune[v][b]=-48+96*x;else if(t==TQ_START)p->start[v][b]=99.9f*x;
 else if(t==TQ_END){p->wt_end[v][b]=100*x;wt_mark_voice(p,v);}else if(t==TQ_TIME){p->wt_time[v][b]=powf(10000,x);wt_mark_voice(p,v);}
 else {int f=t;const PTField *d=&pt_fields[f];float value=(f==FREQ||f==ATK||f==DCY||f==RATE)?((d->lo+(d->lo==0?1:0))*powf((d->hi+(d->lo==0?1:0))/(d->lo+(d->lo==0?1:0)),x)-(d->lo==0?1:0)):d->lo+x*(d->hi-d->lo);change(p,v,f,value);}sample_controls(p);return 1;}
 if(!io)return 0;
 if(!strcmp(key,"load")||!strcmp(key,"kit_import")){if(x>.5f){int kit=key[0]=='k';io->browser=kit?2:1;io->owner=v;char path[SP_PATH];if(!pthread_mutex_lock(&io->mutex)){snprintf(path,sizeof path,"%s",io->dirs[kit]);pthread_mutex_unlock(&io->mutex);sp_nav(io,path);}sample_change(p);}return 1;}
 if(!strcmp(key,"browse_close")){if(x>.5f){io->browser=0;sample_change(p);}return 1;}
 if(!strcmp(key,"browse_sd")||!strcmp(key,"browse_media")){if(x>.5f)sp_nav(io,!strcmp(key,"browse_sd")?"/sdcard":"/media");return 1;}
 if(!strcmp(key,"browse_up")){if(x>.5f){char path[SP_PATH];if(pthread_mutex_lock(&io->mutex))return 1;snprintf(path,sizeof path,"%s",io->directory);pthread_mutex_unlock(&io->mutex);char *slash=strrchr(path,'/');if(slash==path)path[1]=0;else if(slash)*slash=0;sp_nav(io,path);}return 1;}
 if(!strcmp(key,"browse_prev")||!strcmp(key,"browse_next")){if(x>.5f&&!pthread_mutex_lock(&io->mutex)){int next=io->page+(!strcmp(key,"browse_next")?1:-1);if(next>=0&&next*8<io->count)io->page=next;pthread_mutex_unlock(&io->mutex);sample_change(p);}return 1;}
 if(sscanf(key,"browse_item%d%n",&i,&n)==1&&key[n]==0&&i>=0&&i<8){if(x>.5f&&!pthread_mutex_lock(&io->mutex)){int item=io->page*8+i,dir=0,listing=io->listing;char path[SP_PATH]={0};if(item<io->count){dir=io->entries[item].directory;if(snprintf(path,sizeof path,"%s/%s",io->directory,io->entries[item].name)>=(int)sizeof path)path[0]=0;}pthread_mutex_unlock(&io->mutex);if(path[0]){if(dir)sp_nav(io,path);else if(io->browser==2){if(listing==1&&sp_kit_request(io,path)){io->browser=0;sample_change(p);}}else if(listing==0&&sp_request(io,io->owner,path)){snprintf(p->sample_paths[io->owner],SP_PATH,"%s",path);sample_release(&p->v[io->owner]);io->browser=0;sample_change(p);}}}return 1;}
 return 0;
}
static int sample_get(PT *p,const char *key,char *buf,int len){SampleIO *io=p->samples;int v=p->selected,n=0,i;Voice *voice=&p->v[v];
 if(!strcmp(key,"source"))return snprintf(buf,len,"%d",source_to_param(p->source[v]));
 if(sscanf(key,"v%d_source%n",&i,&n)==1&&key[n]==0&&i>=0&&i<8)return snprintf(buf,len,"%d",source_to_param(p->source[i]));
 if(sscanf(key,"v%d_sample_tune%n",&i,&n)==1&&i>=0&&i<8&&(!key[n]||!strcmp(key+n,"_display")))return snprintf(buf,len,key[n]?"%+.1f st":"%.9g",p->tune[i][p->v[i].bank]);
 if(sscanf(key,"v%d_sample_start%n",&i,&n)==1&&i>=0&&i<8&&(!key[n]||!strcmp(key+n,"_display")))return snprintf(buf,len,key[n]?"%.1f %%":"%.9g",p->start[i][p->v[i].bank]);
 if(!strcmp(key,"sample_tune")||!strcmp(key,"sample_tune_display"))return snprintf(buf,len,strstr(key,"display")?"%+.1f st":"%.9g",p->tune[v][voice->bank]);
 if(!strcmp(key,"sample_start")||!strcmp(key,"sample_start_display"))return snprintf(buf,len,strstr(key,"display")?"%.1f %%":"%.9g",p->start[v][voice->bank]);
 if(!strcmp(key,"sample_name")||!strcmp(key,"sample_name_display")){if(!io)return snprintf(buf,len,"Unavailable");if(pthread_mutex_trylock(&io->mutex))return snprintf(buf,len,"Loading...");char path[SP_PATH];snprintf(path,sizeof path,"%s",io->requested[v]);pthread_mutex_unlock(&io->mutex);const char *name=strrchr(path,'/');int status=atomic_load(&io->status[v]);if(status>=3&&status<=6){static const char *error[]={"Unsupported WAV","Missing / unreadable file","Maximum 10 seconds","Out of memory"};return snprintf(buf,len,"%s — %s",error[status-3],name?name+1:path);}return snprintf(buf,len,"%s",path[0]?(name?name+1:path):"No sample — LOAD");}
 if(!strcmp(key,"sample_status")||!strcmp(key,"sample_status_display")){static const char *states[]={"No sample","Loading...","Ready","Unsupported WAV","Missing / unreadable file","Maximum 10 seconds","Out of memory"};int st=io?atomic_load(&io->status[v]):6;return snprintf(buf,len,"%s",states[st>=0&&st<7?st:3]);}
 if(!strcmp(key,"sample_info")||!strcmp(key,"sample_info_display")){Sample *s=io?io->current[v]:NULL;return s&&atomic_load(&io->status[v])==2?snprintf(buf,len,"%.2f s / %u Hz / %s",s->frames/(double)s->rate,s->rate,s->channels==2?"Stereo":"Mono"):snprintf(buf,len,"WAV / 10 s max");}
 if(sscanf(key,"sample_wave%d%n",&i,&n)==1&&key[n]==0&&i>=0&&i<32){Sample *s=io?io->current[v]:NULL;/* One normalized, read-only handle packs 11 positive x 11 negative
  * peak levels. 121 states fit the native 128-frame strip exactly; no
  * additional handles, polling, file work or allocation during playback. */
 return snprintf(buf,len,"%.9g",s&&atomic_load(&io->status[v])==2?sp_wave_code(s,(unsigned)i)/127.f:0);}
 if(!strcmp(key,"sample_marker")){Sample *s=io?io->current[v]:NULL;float x=p->start[v][voice->bank];if(s&&s->lcd_frames&&atomic_load(&io->status[v])==2)x=x*s->frames/s->lcd_frames;return snprintf(buf,len,"%.9g",clamp(x,0,99.9f));}
 if(!strcmp(key,"sample_stereo")){Sample *s=io?io->current[v]:NULL;return snprintf(buf,len,"%d",s&&atomic_load(&io->status[v])==2&&s->channels==2);}
 if(sscanf(key,"sample_lcd%d%n",&i,&n)==1&&key[n]==0&&i>=0&&i<2*SP_LCD_COLS){Sample *s=io?io->current[v]:NULL;return snprintf(buf,len,"%u",s&&atomic_load(&io->status[v])==2?s->lcd[i/SP_LCD_COLS][i%SP_LCD_COLS]:0);}
 if(!strcmp(key,"browse"))return snprintf(buf,len,"%d",io&&io->browser==1);
 if(!strcmp(key,"kit_browse"))return snprintf(buf,len,"%d",io&&io->browser==2);
 if(!strcmp(key,"kit_status")||!strcmp(key,"kit_status_display")){int st=io?atomic_load(&io->kit_status):0;if(st==0)return snprintf(buf,len,"MicroTonic kit (.mtpreset)");if(st==1)return snprintf(buf,len,"Reading kit...");if(pthread_mutex_trylock(&io->mutex))return snprintf(buf,len,"...");int r=snprintf(buf,len,"%s",io->kit_message);pthread_mutex_unlock(&io->mutex);return r;}
 if(!strcmp(key,"browse_path")||!strcmp(key,"browse_path_display")){if(!io||pthread_mutex_trylock(&io->mutex))return snprintf(buf,len,"...");int result=snprintf(buf,len,"%s",io->directory);pthread_mutex_unlock(&io->mutex);return result;}
 if(!strcmp(key,"browse_page")||!strcmp(key,"browse_page_display")){if(!io||pthread_mutex_trylock(&io->mutex))return snprintf(buf,len,"...");int result=snprintf(buf,len,"%d / %d%s",io->page+1,io->count?(io->count+7)/8:1,io->overflow?" (first 256 entries)":"");pthread_mutex_unlock(&io->mutex);return result;}
 if(!strncmp(key,"browse_item",11)){char suffix[20]={0};if(sscanf(key,"browse_item%d%19s",&i,suffix)>=1&&i>=0&&i<8){if(strcmp(suffix,"_display")&&strcmp(suffix,"_name"))return snprintf(buf,len,"0");if(!io||pthread_mutex_trylock(&io->mutex))return snprintf(buf,len,"...");int at=io->page*8+i;int result=at<io->count?snprintf(buf,len,"%s%s",io->entries[at].directory?"[DIR] ":"",io->entries[at].name):snprintf(buf,len,"—");pthread_mutex_unlock(&io->mutex);return result;}}
 if(!strncmp(key,"tone_q",6)&&sscanf(key+6,"%d%n",&i,&n)==1&&i>=0&&i<9){int t=tone_target(p,v,i),b=voice->bank;const char *suffix=key+6+n;
 if(!strcmp(suffix,"_name"))return snprintf(buf,len,"%s",t==TQ_NONE?"—":t==TQ_TUNE?"TUNE":t==TQ_START?"START":t==TQ_END?"END":t==TQ_TIME?"SCAN TIME":(t==WAVE&&p->source[v]==2)?"POS":pt_fields[t].name);
 if(!strcmp(suffix,"_display")){switch(t){case TQ_NONE:return snprintf(buf,len,"—");case TQ_TUNE:return snprintf(buf,len,"%+.1f st",p->tune[v][b]);case TQ_START:return snprintf(buf,len,"%.1f %%",p->start[v][b]);
  case TQ_END:return snprintf(buf,len,"%.2f %%",p->wt_end[v][b]);case TQ_TIME:return snprintf(buf,len,"%.2f ms",p->wt_time[v][b]);default:break;}
  float x=values(voice)[t];return snprintf(buf,len,"%.2f %s",x,t==RATE?((int)values(voice)[MODE]==0?"ms":"Hz"):pt_fields[t].unit);}
 float norm;switch(t){case TQ_NONE:norm=0;break;case TQ_TUNE:norm=(p->tune[v][b]+48)/96;break;case TQ_START:norm=p->start[v][b]/99.9f;break;case TQ_END:norm=p->wt_end[v][b]/100;break;case TQ_TIME:norm=logf(p->wt_time[v][b])/logf(10000);break;
  default:{int f=t;const PTField *d=&pt_fields[f];float x=values(voice)[f];norm=(f==FREQ||f==ATK||f==DCY||f==RATE)?logf((x+(d->lo==0?1:0))/(d->lo+(d->lo==0?1:0)))/logf((d->hi+(d->lo==0?1:0))/(d->lo+(d->lo==0?1:0))):(x-d->lo)/(d->hi-d->lo);}}
 return snprintf(buf,len,"%.9g",norm);}
 return -1;
}
/* 1.2.0 : réglages WAVETABLE par voix (banque affichée) : v<n>_wt_table, _end, _time, _scan. */
static int wt_key(const char *key,int *v,const char **rest){int n=0;if(sscanf(key,"v%d_wt_%n",v,&n)==1&&n&&*v>=0&&*v<8){*rest=key+n;return 1;}return 0;}
static int wt_set(PT *p,const char *key,float x){int v;const char *r;if(!wt_key(key,&v,&r))return 0;int b=p->v[v].bank;
 if(!strcmp(r,"table"))p->wt_table[v][b]=(int)roundf(clamp(x,0,WT_TABLES-1));
 else if(!strcmp(r,"end"))p->wt_end[v][b]=clamp(x,0,100);
 else if(!strcmp(r,"time"))p->wt_time[v][b]=clamp(x,1,10000);
 else if(!strcmp(r,"scan"))p->wt_scan[v][b]=(int)roundf(clamp(x,0,2));
 else return 0;wt_mark_voice(p,v);return 1;}
static int wt_get(PT *p,const char *key,char *buf,int len){int v;const char *r;if(!wt_key(key,&v,&r))return -1;int b=p->v[v].bank;size_t k=strlen(r);int display=k>8&&!strcmp(r+k-8,"_display");size_t m=k-(display?8:0);char what[16];if(m>=sizeof what)return -1;memcpy(what,r,m);what[m]=0;
 if(!strcmp(what,"table"))return display?snprintf(buf,len,"%s",wt_table_names[p->wt_table[v][b]]):snprintf(buf,len,"%d",p->wt_table[v][b]);
 if(!strcmp(what,"scan"))return display?snprintf(buf,len,"%s",wt_scan_names[p->wt_scan[v][b]]):snprintf(buf,len,"%d",p->wt_scan[v][b]);
 if(!strcmp(what,"end"))return snprintf(buf,len,display?"%.2f %%":"%.9g",p->wt_end[v][b]);
 if(!strcmp(what,"time"))return snprintf(buf,len,display?"%.2f ms":"%.9g",p->wt_time[v][b]);
 return -1;}
static void set(void *ptr,const char *key,const char *val){PT *p=ptr;if(!strcmp(key,"state")){state_set(p,val);return;}
 if(sample_set(p,key,val))return;char *end;float x=strtof(val,&end);if(end==val||*end||!isfinite(x))return;
 if(wt_set(p,key,x))return;
 if(!strcmp(key,"fx_time")){int fi=p->fx.param[DEL_SYNC]>.5f?DEL_DIV:DEL_MS;float value;
 if(fi==DEL_DIV){float delta=clamp(x,0,1)-p->fx.param[DEL_DIV]/4;
 if(fabsf(delta)<.125f){p->fx_time_accum+=delta;value=p->fx.param[DEL_DIV];if(fabsf(p->fx_time_accum)>=.04f){value=clamp(value+(p->fx_time_accum>0?1:-1),0,4);p->fx_time_accum=0;}}
 else{value=roundf(clamp(x,0,1)*4);p->fx_time_accum=0;}}
 else value=20+1480*clamp(x,0,1);if(value!=p->fx.param[fi]){p->fx.param[fi]=value;fx_cache(&p->fx);p->fx_dirty[16+fi]=p->fx_dirty[28]=1;}return;}
 if(!strcmp(key,"lfo_bpm")){if(x>=20&&x<=400){p->fx.bpm=x;fx_cache(&p->fx);fxn_bpm(p->fxn,x);}return;}
 if(fxn_set_key(p,key,x))return;
 int si,sn=0;char which[16];if(!strncmp(key,"send",4)&&sscanf(key,"send%d_%15s%n",&si,which,&sn)==2&&key[sn]==0&&si>=0&&si<8){int k=!strcmp(which,"reverb")?0:!strcmp(which,"delay")?1:-1;if(k>=0){x=clamp(x,0,100);if(p->sends[si][k]!=x){p->sends[si][k]=x;p->fx_dirty[si*2+k]=1;}}return;}
 if(key[0]=='r'||key[0]=='d')for(int i=0;i<FX_COUNT;i++)if(!strcmp(key,fx_keys[i])){x=clamp(x,fx_lo[i],fx_hi[i]);if(i==REV_ON||i==DEL_ON||i==DEL_SYNC||i==DEL_DIV)x=roundf(x);if(p->fx.param[i]!=x){p->fx.param[i]=x;if(i==DEL_SYNC||i==DEL_DIV)p->fx_time_accum=0;fx_cache(&p->fx);p->fx_dirty[16+i]=1;if(i==DEL_DIV||i==DEL_MS||i==DEL_SYNC)p->fx_dirty[28]=1;}return;}
 if(!strcmp(key,"selected")){p->selected=(int)clamp(roundf(x),0,7);p->sample_dirty=1;p->changed[0]=1;notify_voice(p,p->selected);wt_mark(p);return;}
 int v,f,n=0;if(sscanf(key,"select%d%n",&v,&n)==1&&key[n]==0&&v>=0&&v<8){if(x>.5f){p->selected=v;p->sample_dirty=1;wt_mark(p);p->changed[0]=1;notify_voice(p,v);}return;}
 if(parse_key(key,&v,&f)){change(p,v,f,x);return;}if(alias(key,&f)){change(p,p->selected,f,x);return;}
 if(x<=.5f)return;if(!strcmp(key,"trigger"))trigger(p,p->selected,110);
 else if(!strcmp(key,"alter"))randomize(p,1);else if(!strcmp(key,"random"))randomize(p,0);
 else if(!strcmp(key,"compare")){Voice *voice=&p->v[p->selected];float keep[3]={values(voice)[LEVEL],values(voice)[PAN],values(voice)[CHOKE]};voice->bank^=1;values(voice)[LEVEL]=keep[0];values(voice)[PAN]=keep[1];values(voice)[CHOKE]=keep[2];cache(voice);notify_voice(p,p->selected);p->sample_dirty=1;wt_mark(p);}
}
static int get(void *ptr,const char *key,char *buf,int len){PT *p=ptr;int v,f,n=0;float x;
 if(len<2)return 0;{int r=wt_get(p,key,buf,len);if(r>=0)return r;}int sample_result=sample_get(p,key,buf,len);if(sample_result>=0)return sample_result;if(!strcmp(key,"state_valid"))return snprintf(buf,len,"%d",p->state_valid);
 if(!strcmp(key,"state")){int used=snprintf(buf,len,"PT2 %d ",p->selected);for(int i=0;i<8;i++){Voice *v=&p->v[i];if(used>=len)return 0;used+=snprintf(buf+used,len-used,"%d %d %d ",v->bank,v->mute,v->solo);for(int b=0;b<2;b++)for(int f=0;f<PT_FIELDS;f++){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"%.9g ",v->banks[b][f]);}}int extended=memcmp(p->fx.param,fx_defaults,sizeof fx_defaults)!=0;for(int v=0;v<8;v++)extended|=p->sends[v][0]!=0||p->sends[v][1]!=0;
 if(extended){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"FX1 ");for(int i=0;i<28;i++){if(used>=len)return 0;float x=i<16?p->sends[i/2][i%2]:p->fx.param[i-16];used+=snprintf(buf+used,len-used,"%.9g ",x);}}
 {int x2=p->fx_new||memcmp(p->fxn_p,fxn_defaults,sizeof p->fxn_p)!=0;if(x2){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"FX2 %d ",p->fx_new);for(int i=0;i<FXN_COUNT;i++){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"%.9g ",p->fxn_p[i]);}}}
 if(p->samples){int has=0;for(int v=0;v<8;v++)has|=p->source[v]||p->sample_paths[v][0]||p->tune[v][0]!=0||p->tune[v][1]!=0||p->start[v][0]!=0||p->start[v][1]!=0;
 if(has){if(used>=len){return 0;}used+=snprintf(buf+used,len-used,"SM1 ");for(int v=0;v<8;v++){if(used>=len){return 0;}used+=snprintf(buf+used,len-used,"%d %.9g %.9g %.9g %.9g ",p->source[v],p->tune[v][0],p->start[v][0],p->tune[v][1],p->start[v][1]);const unsigned char *path=(const unsigned char*)p->sample_paths[v];if(!*path&&used<len)used+=snprintf(buf+used,len-used,"-");while(*path){if(used+2>=len){return 0;}used+=snprintf(buf+used,len-used,"%02x",*path++);}if(used<len)used+=snprintf(buf+used,len-used," ");}}
 }
 if(!wt_is_default(p)){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"WT1 ");for(int v=0;v<8;v++)for(int b=0;b<2;b++){if(used>=len)return 0;used+=snprintf(buf+used,len-used,"%d %.9g %.9g %d ",p->wt_table[v][b],p->wt_end[v][b],p->wt_time[v][b],p->wt_scan[v][b]);}}
 return used<len?used:0;}
 if(sscanf(key,"activity%d%n",&v,&n)==1&&key[n]==0&&v>=0&&v<8)return snprintf(buf,len,"%d",p->activity[v]);
 if(!strcmp(key,"selected"))return snprintf(buf,len,"%d",p->selected);
 if(sscanf(key,"ab%d%n",&v,&n)==1&&key[n]==0&&v>=0&&v<8)return snprintf(buf,len,"%d",p->v[v].bank);
 if(!strcmp(key,"fx_time"))return snprintf(buf,len,"%.9g",p->fx.param[DEL_SYNC]>.5f?p->fx.param[DEL_DIV]/4:(p->fx.param[DEL_MS]-20)/1480);
 if(!strcmp(key,"fx_time_display"))return get(ptr,p->fx.param[DEL_SYNC]>.5f?"del_div_display":"del_ms_display",buf,len);
 {int r=fxn_get_key(p,key,buf,len);if(r>=0)return r;}
 int si,sn=0;char which[16];if(!strncmp(key,"send",4)&&sscanf(key,"send%d_%15s%n",&si,which,&sn)==2&&key[sn]==0&&si>=0&&si<8){int display=strstr(which,"_display")!=NULL;if(display)*strstr(which,"_display")=0;int k=!strcmp(which,"reverb")?0:!strcmp(which,"delay")?1:-1;if(k>=0)return snprintf(buf,len,display?"%.0f %%":"%.9g",p->sends[si][k]);}
 if(key[0]=='r'||key[0]=='d')for(int i=0;i<FX_COUNT;i++){size_t length=strlen(fx_keys[i]);int match=!strncmp(key,fx_keys[i],length);int display=match&&!strcmp(key+length,"_display");if((match&&key[length]==0)||display){float x=p->fx.param[i];if(display){if(i==REV_ON||i==DEL_ON)return snprintf(buf,len,"%s",x>.5f?"ON":"OFF");if(i==DEL_SYNC)return snprintf(buf,len,"%s",x>.5f?"SYNC":"FREE");if(i==DEL_DIV){static const char *div[]={"1/16","1/8","1/8 D","1/4","1/2"};return snprintf(buf,len,"%s",div[(int)x]);}return snprintf(buf,len,i==REV_DECAY?"%.1f s":i==DEL_MS?"%.0f ms":"%.0f %%",x);}return snprintf(buf,len,"%.9g",x);}}
 char bare[80];size_t k=strlen(key);int display=k>8&&!strcmp(key+k-8,"_display"),name=k>5&&!strcmp(key+k-5,"_name");if(k>=sizeof bare)return 0;strcpy(bare,key);if(display)bare[k-8]=0;if(name)bare[k-5]=0;
 if(alias(bare,&f))v=p->selected;else if(!parse_key(bare,&v,&f)){if(!strncmp(key,"select",6)||!strcmp(key,"trigger")||!strcmp(key,"alter")||!strcmp(key,"random")||!strcmp(key,"compare"))return snprintf(buf,len,"0");return 0;}
 x=f==PT_FIELDS?p->v[v].mute:f==PT_FIELDS+1?p->v[v].solo:values(&p->v[v])[f];
 if(name&&f<PT_FIELDS)return snprintf(buf,len,"%s",pt_fields[f].name);
 if(display&&f<PT_FIELDS){
 static const char *opts[PT_FIELDS][4]={[MODE]={"DECAY","SINE","NOISE"},[FILTER]={"LP","BP","HP"},[ENV]={"EXP","LINEAR","MOD"},[STEREO]={"OFF","ON"},[CHOKE]={"OFF","GROUP 1","GROUP 2","GROUP 3"}};
 if(pt_fields[f].options)return snprintf(buf,len,"%s",opts[f][(int)x]);
 const char *u=pt_fields[f].unit;if(f==RATE)u=(int)values(&p->v[v])[MODE]==0?"ms":"Hz";if(f==PAN)return snprintf(buf,len,"%.0f %s",fabsf(x),x==0?"C":x<0?"L":"R");if(f==LEVEL&&x<=-69.9f)return snprintf(buf,len,"-inf dB");return snprintf(buf,len,"%.2f %s",x,u);}
 return snprintf(buf,len,"%.9g",x);
}
static void midi(void *ptr,const uint8_t *m,int len){PT *p=ptr;if(len<3)return;int type=m[0]&0xf0;if(type==0xb0&&(m[1]==120||m[1]==123)){for(int i=0;i<8;i++)release(&p->v[i]);return;}if(type!=0x90||!m[2]||m[2]>127)return;int note=m[1],v=note<8?note:note>=36&&note<=43?note-36:-1;if(v>=0)trigger(p,v,m[2]);}
int mpc_engine_changed(void *ptr,char *key,int len){PT *p=ptr;
 /* Rename physical Q-Link aliases only when their actual source context changes. */
 if(p->qlink_sample_context!=p->source[p->selected]){p->qlink_sample_context=p->source[p->selected];snprintf(key,len,"qlink_names");return 1;}
 if(p->samples){unsigned rev=atomic_load(&p->samples->revision);if(rev!=p->sample_revision){p->sample_revision=rev;p->sample_dirty=1;}}
 if(p->wt_dirty){static const char *k[]={"table","end","time","scan"};for(int b=0;b<41;b++)if(p->wt_dirty>>b&1){p->wt_dirty&=~(1ull<<b);if(b<32)snprintf(key,len,"v%d_wt_%s",b/4,k[b%4]);else snprintf(key,len,"tone_q%d",b-32);return 1;}}
 if(p->sample_controls_dirty){static const char *c[]={"sample_tune","sample_start","tone_q0","tone_q1","tone_q2","tone_q3","tone_q4","tone_q5","tone_q6","tone_q7","tone_q8"};int i=p->sample_controls_dirty-1;if(i<11){p->sample_controls_dirty++;snprintf(key,len,"%s",c[i]);return 1;}if(i<27){p->sample_controls_dirty++;snprintf(key,len,"v%d_sample_%s",(i-11)/2,(i-11)%2?"start":"tune");return 1;}p->sample_controls_dirty=0;}
 if(p->sample_dirty){if(p->sample_dirty==1&&p->samples){p->marker_dirty=1;Sample *seen=p->samples->current[p->selected];int status=atomic_load(&p->samples->status[p->selected]);if(p->source[p->selected]==1&&(p->lcd_voice!=p->selected||p->lcd_seen!=seen||p->lcd_status!=status)){p->lcd_voice=p->selected;p->lcd_seen=seen;p->lcd_status=status;p->lcd_dirty=1;}else if(p->source[p->selected]!=1&&p->lcd_dirty){p->lcd_dirty=0;p->lcd_voice=-1;}}static const char *keys[]={"source","load","sample_name","sample_info","sample_status","browse","browse_path","browse_page","browse_up","browse_prev","browse_next","browse_close","browse_sd","browse_media","tone_q0","tone_q1","tone_q2","tone_q3","tone_q4","tone_q5","tone_q6","sample_tune","sample_start"};int at=p->sample_dirty-1;p->sample_dirty++;if(at<(int)(sizeof keys/sizeof keys[0]))snprintf(key,len,"%s",keys[at]);else if(at<23+8)snprintf(key,len,"browse_item%d",at-23);else if(at<31+32)snprintf(key,len,"sample_wave%d",at-31);else if(at<63+8)snprintf(key,len,"v%d_source",at-63);else if(at<71+3){static const char *kit[]={"kit_import","kit_browse","kit_status"};snprintf(key,len,"%s",kit[at-71]);}else{p->sample_dirty=0;return mpc_engine_changed(ptr,key,len);}return 1;}
for(int i=0;i<8;i++)if(p->activity_dirty[i]){p->activity_dirty[i]=0;snprintf(key,len,"activity%d",i);return 1;}if(fxn_next_dirty(p,key,len))return 1;for(int i=0;i<29;i++)if(p->fx_dirty[i]){p->fx_dirty[i]=0;if(i<16)snprintf(key,len,"send%d_%s",i/2,i%2?"delay":"reverb");else if(i<28)snprintf(key,len,"%s",fx_keys[i-16]);else snprintf(key,len,"fx_time");return 1;}unsigned total=sizeof p->changed;for(unsigned i=0;i<total;i++){unsigned at=p->cursor++%total;if(!p->changed[at])continue;p->changed[at]=0;if(at==0)snprintf(key,len,"selected");else if(at<1+8*(PT_FIELDS+2)){unsigned a=at-1,f=a%(PT_FIELDS+2);snprintf(key,len,"v%u_%s",a/(PT_FIELDS+2),f<PT_FIELDS?pt_fields[f].key:f==PT_FIELDS?"mute":"solo");}else if(at>=1+8*(PT_FIELDS+2)+4+8+8){unsigned a=at-(1+8*(PT_FIELDS+2)+4+8+8);snprintf(key,len,"q%u_%u",a/8,a%8);}else if(at>=1+8*(PT_FIELDS+2)+4+8)snprintf(key,len,"ab%u",at-(1+8*(PT_FIELDS+2)+4+8));else continue;return 1;}
 if(p->marker_dirty){p->marker_dirty=0;snprintf(key,len,"sample_marker");return 1;}
 if(p->lcd_dirty){int at=p->lcd_dirty++-1;if(!at){snprintf(key,len,"sample_stereo");return 1;}if(at<=2*SP_LCD_COLS){snprintf(key,len,"sample_lcd%d",at-1);return 1;}p->lcd_dirty=0;}
 return 0;}
static const mpc_engine_t api={create,destroy,midi,set,get,render,NULL,NULL};
const mpc_engine_t *mpc_engine(void){return &api;}
