from pathlib import Path
B=Path(__file__).resolve().parents[1]
VERSION='1.3.0'
FOLDER='Timo - VST - πToniC'
# Physical units. All canonical voice parameters stay at fixed append-only indices.
FIELDS=[
 ('freq','FREQUENCY',20,20000,55,'Hz'),('wave','WAVE MORPH',0,100,0,'%'),
 ('attack','AMP ATTACK',0,10000,0,'ms'),('decay','AMP DECAY',1,10000,260,'ms'),
 ('modmode','PITCH MODE',0,2,0,['DECAY','SINE','NOISE']),
 ('modamt','PITCH AMOUNT',-96,96,12,'st'),('modrate','PITCH TIME / RATE',0,20000,60,'mode'),
 ('modvel','PITCH VELOCITY',0,200,0,'%'),
 ('mix','NOISE MIX',0,100,12,'%'),('filter','FILTER MODE',0,2,0,['LP','BP','HP']),
 ('cutoff','CUTOFF',20,20000,2500,'Hz'),('res','RESONANCE',0.1,10000,0.707,''),
 ('natk','NOISE ATTACK',0,10000,0,'ms'),('ndcy','NOISE DECAY',1,10000,120,'ms'),
 ('env','NOISE ENVELOPE',0,2,0,['EXP','LINEAR','MOD']),('stereo','STEREO NOISE',0,1,0,['OFF','ON']),
 ('drive','DRIVE',0,100,0,'%'),('eqfreq','EQ FREQUENCY',20,20000,200,'Hz'),
 ('eqgain','EQ GAIN',-40,40,0,'dB'),('level','LEVEL',-70,10,0,'dB'),
 ('ovel','OSC VELOCITY',0,200,100,'%'),('nvel','NOISE VELOCITY',0,200,100,'%'),
 ('pan','PAN',-100,100,0,''),('choke','CHOKE GROUP',0,3,0,['OFF','GROUP 1','GROUP 2','GROUP 3'])]

FX_FIELDS=[
 ('rev_on','REVERB',0,1,1,['OFF','ON']),('rev_size','SIZE',0,100,65,'%'),
 ('rev_decay','DECAY',.2,8,2.4,'s'),('rev_damp','DAMPING',0,100,45,'%'),('rev_return','RETURN',0,100,55,'%'),
 ('del_on','DELAY',0,1,1,['OFF','ON']),('del_sync','CLOCK',0,1,1,['FREE','SYNC']),
 ('del_div','TIME',0,4,2,['1/16','1/8','1/8 D','1/4','1/2']),('del_ms','TIME',20,1500,375,'ms'),
 ('del_feedback','FEEDBACK',0,90,35,'%'),('del_tone','TONE',0,100,55,'%'),('del_return','RETURN',0,100,50,'%')]

# 1.1.0 : effets NEW (Tidal Verb + Dub Station, repris de πMorpH 0.2.0). Ajoutés à la fin : aucun indice existant ne bouge.
TV_TYPES=['ROOM','HALL','SPRING','PLATE','MODULATED','REVERSE','HALO','HALO+','ABYSS','CASCADE']
DUB_DIVS=['1/16','1/8','1/8 D','1/4','1/4 D','1/2','1']
FXN_FIELDS=[
 ('fxn_mode','EXTENDED',0,1,1,['OFF','ON']),
 ('fxn_rtype','TYPE',0,9,1,TV_TYPES),('fxn_rdecay','DECAY',0,100,55,'%'),
 ('fxn_rlive','LIVELINESS',0,100,60,'%'),('fxn_rwarmth','WARMTH',0,100,35,'%'),
 ('fxn_dsync','CLOCK',0,1,1,['FREE','SYNC']),('fxn_ddiv','TIME',0,6,3,DUB_DIVS),('fxn_dms','TIME',10,2000,375,'ms'),
 ('fxn_dfeedback','FEEDBACK',0,120,45,'%'),('fxn_dfilter','FILTER',-100,100,0,'')]

# Canonical product description for future package metadata.
DESCRIPTION = 'A Microtonic-inspired drum machine. πToniC features 8 independent drum voices, each combining filtered noise with a morphing oscillator, a scanned wavetable or WAV sample playback. Its sound engine includes pitch modulation, amplitude envelopes, drive, EQ and individual voice controls. Shared stereo reverb and tempo-synced delay complete the engine.'

# 1.2.0 : source WAVETABLE (src/wavetable.h). Ordre des tables = valeurs du paramètre v<n>_wt_table.
WT_TABLES=['PWM','HARMONICS','FORMANT','SYNC','FOLD','CRUSH','FM','NOISE']
WT_SCANS=['ONE','LOOP','PING-PONG']
