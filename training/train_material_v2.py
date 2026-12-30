"""Procedural + GM SoundFont training; no audio assets bundled. Requires libfluidsynth and sklearn."""
import ctypes as C, ctypes.util, os
import numpy as np
from scipy.signal import lfilter
from sklearn.preprocessing import StandardScaler
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import confusion_matrix
from pathlib import Path
from train_material import source, feat, R
lib=C.CDLL(ctypes.util.find_library('fluidsynth')); P=C.c_void_p; I=C.c_int
def fn(name,args,ret=I):
 f=getattr(lib,name);f.argtypes=args;f.restype=ret;return f
s=fn('new_fluid_settings',[],P)();fn('fluid_settings_setnum',[P,C.c_char_p,C.c_double])(s,b'synth.sample-rate',R);synth=fn('new_fluid_synth',[P],P)(s);sfid=fn('fluid_synth_sfload',[P,C.c_char_p,I])(synth,os.environ.get('AURA_SOUNDFONT','/usr/share/sounds/sf2/TimGM6mb.sf2').encode(),1);assert sfid>=0
select=fn('fluid_synth_program_select',[P,I,I,I,I]);on=fn('fluid_synth_noteon',[P,I,I,I]);off=fn('fluid_synth_noteoff',[P,I,I]);reset=fn('fluid_synth_system_reset',[P]);silence=fn('fluid_synth_all_sounds_off',[P,I]);write=fn('fluid_synth_write_float',[P,I,P,I,I,P,I,I]);
train={0:list(range(32,38)),2:[0,1,4,6,9,11,13,16,19,24,25,27,40,41,46,48,50,56,60,65,68,71,73,76,80,81,88,89,96,98],3:[35,36,38,40,42,44,46,49,51,54,56,60]};test={0:[38,39],2:[2,5,10,14,20,26,29,42,45,49,57,61,64,69,72,78,82,90,99],3:[37,39,41,43,45,47,50,52,55,57,59]}
def gm(k,rng,hold):
 reset(synth);ch=9 if k==3 else 0;silence(synth,ch);pool=(test if hold else train)[k];select(synth,ch,sfid,128 if k==3 else 0,0 if k==3 else int(rng.choice(pool)))
 n=int(1.7*R);y=np.zeros(n,np.float32);right=np.zeros(n,np.float32);step=int(rng.uniform(.13,.40)*R);prev=[]
 for start in range(0,n,step):
  for note in prev:off(synth,ch,note)
  root=int(rng.integers(30,49) if k==0 else rng.integers(48,81));notes=[int(rng.choice(pool))] if k==3 else [root] if k==0 or rng.random()<.65 else [root,root+int(rng.choice([3,4,7])),root+12]
  for note in notes:on(synth,ch,note,int(rng.integers(64,117)))
  size=min(step,n-start);write(synth,size,y.ctypes.data,start,1,right.ctypes.data,start,1);prev=notes
 silence(synth,ch);return (y+right)*.5

def aug(y,rng):
 y=np.asarray(y,dtype=float);y/=max(np.max(np.abs(y)),1e-8);y*=rng.uniform(.10,.85);a=rng.uniform(-.45,.65);y=lfilter([1,-a],[1],y)/(1+abs(a));d=int(rng.uniform(.015,.07)*R);y[d:]+=rng.uniform(0,.35)*y[:-d].copy();y+=rng.normal(0,rng.uniform(.0001,.004),len(y));return y

def render(k,rng,hold):
 if k in (0,2,3) and rng.random()<.70:return gm(k,rng,hold)
 if k==4 and rng.random()<.75:
  y=np.zeros(int(1.7*R))
  for j in rng.choice(4,2,replace=False):
   x=gm(int(j),rng,hold) if j!=1 else source(1,rng,1.7);y+=x/max(np.max(np.abs(x)),1e-8)*rng.uniform(.25,1)
  return y
 return source(k,rng,1.7)
def dataset(seed,n,hold):
 rng=np.random.default_rng(seed);x=[];y=[]
 for k in range(5):
  for _ in range(n):x.append(feat(aug(render(k,rng,hold),rng)));y.append(k)
 return np.array(x),np.array(y)
if __name__=='__main__':
 x,y=dataset(7201,120,False);xt,yt=dataset(22219,40,True);sc=StandardScaler().fit(x);model=LogisticRegression(C=2,max_iter=1500).fit(sc.transform(x),y);prob=model.predict_proba(sc.transform(xt));top=prob.argmax(1);sp=np.sort(prob,axis=1);accepted=(sp[:,-1]>=.78)&(sp[:,-1]-sp[:,-2]>=.30)&(top!=4)
 print('Train',len(y),'held-out',len(yt),'accuracy',np.mean(top==yt));print(confusion_matrix(yt,top));print('Accepted',accepted.sum(),'correct',np.sum(top[accepted]==yt[accepted]));
 def arr(a):return '{'+','.join(f'{v:.12g}' for v in a)+'}'
 w=model.coef_/sc.scale_;b=model.intercept_-w@sc.mean_;root=Path(__file__).resolve().parents[1];(root/'Source/MaterialWeights.h').write_text('#pragma once\nnamespace aura {\ninline constexpr double materialWeights[5][11]={'+','.join(arr(row) for row in w)+'};\ninline constexpr double materialBias[5]='+arr(b)+';\n}\n');(root/'tests/material_fixture_v2.h').write_text('#pragma once\ninline constexpr double fixtureV2[200][11]={'+','.join(arr(row) for row in xt)+'};\ninline constexpr int expectedV2[200]={'+','.join(map(str,yt))+'};\ninline constexpr int expectedAcceptedV2='+str(accepted.sum())+', expectedCorrectV2='+str(np.sum(top[accepted]==yt[accepted]))+';\n')
