"""1.3.0 : le moteur des voix de πToniC doit sonner au bit près comme celui de πToresQ (« πToniC Seq »).
Les 150 kits embarqués sont chargés dans les deux moteurs PC (x86_64) ; πToresQ reçoit le même état sous l'en-tête PT1
(ses plages sont celles de πToniC 1.3.0). Les 8 voix sont frappées toutes les 20 blocs, 200 blocs de 512 échantillons.
Usage : python3 tests/toresq_engine_compare.py [pitonic.so] [pitoresq.so]"""
import ctypes,glob,struct,sys,xml.etree.ElementTree as E
from pathlib import Path
B=Path(__file__).resolve().parents[1];sys.path.insert(0,str(B/'scripts'))
from convert_microtonic_private import Engine,decode
def load(so):
 lib=ctypes.CDLL(str(so));lib.mpc_engine.restype=ctypes.POINTER(Engine);return lib,lib.mpc_engine().contents
la,A=load(sys.argv[1] if len(sys.argv)>1 else B/'build/pitonic-x86_64.so')
lb,T=load(sys.argv[2] if len(sys.argv)>2 else B.parent/'πToniC Seq/build/pitoresq-x86_64.so')
files=sorted(glob.glob(str(B/'Banks/PatternariumBest150/Presets/*.xpl')));bad=[]
for f in files:
 raw=decode(E.parse(f).findtext('state'));chunk=raw[160:160+struct.unpack('>I',raw[156:160])[0]].rstrip(b'\0');assert chunk[:4]==b'PT2 ',f
 a=A.create(None);b=T.create(None);A.set(a,b'state',chunk);T.set(b,b'state',b'PT1'+chunk[3:])
 ok=ctypes.create_string_buffer(8);T.get(b,b'state_valid',ok,8);assert ok.value==b'1',f
 oa=(ctypes.c_int16*1024)();ob=(ctypes.c_int16*1024)();d=0;peak=0
 for blk in range(200):
  if blk%20==0:
   for n in range(8):m=(ctypes.c_uint8*3)(0x90,n,100);A.midi(a,m,3);T.midi(b,m,3)
  A.render(a,oa,512);T.render(b,ob,512);d=max(d,max(abs(x-y) for x,y in zip(oa,ob)));peak=max(peak,max(abs(x) for x in oa))
 A.destroy(a);T.destroy(b)
 if d or not peak:bad.append((Path(f).name,d,peak))
print(('PASS' if not bad else 'FAIL')+f' moteur πToresQ : {len(files)-len(bad)}/{len(files)} kits identiques au bit près')
for x in bad[:10]:print('  ',x)
sys.exit(1 if bad else 0)
