"""Procedural training data only; not a model validated on real instruments."""
import numpy as np
from sklearn.preprocessing import StandardScaler
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import confusion_matrix
from pathlib import Path
R=48000; N=4096; H=1024; edges=[20,120,300,700,1500,3500,7000,14000]; f=np.fft.rfftfreq(N,1/R); mask=(f>=20)&(f<14000); masks=[(f>=a)&(f<b) for a,b in zip(edges,edges[1:])]; flat=(f>=100)&(f<7000); win=np.hanning(N)
def source(k,rng,seconds=1.5):
 t=np.arange(int(R*seconds))/R; y=np.zeros_like(t); phase=rng.uniform(0,6.28,24); base=rng.uniform(38,110) if k==0 else rng.uniform(95,310)
 if k==1:
  freq=base*(1+.025*np.sin(2*np.pi*rng.uniform(3,7)*t)+.06*np.sin(2*np.pi*1.1*t)); ph=2*np.pi*np.cumsum(freq)/R; form=rng.uniform([400,900,2100],[900,2200,3400]); widths=rng.uniform([100,180,220],[260,450,650]);
  for h in range(1,24):
   weights=.08+np.sum(np.exp(-.5*((h*base-form)/widths)**2)); y+=weights/h**.7*np.sin(h*ph+phase[h])
  env=.15+.85*np.maximum(0,np.sin(2*np.pi*rng.uniform(1.3,3.8)*t+.4))**.7;y*=env;y+=rng.normal(0,.035,len(t))*env
 elif k in (0,2):
  voices=1 if k==0 else int(rng.integers(1,5)); base=base if k==0 else rng.uniform(170,680)
  for v in range(voices):
   ff=base*2**(rng.choice([0,3,5,7,12])/12) if k==2 else base; ff=ff*(1+.008*np.sin(2*np.pi*rng.uniform(.7,5)*t)); ph=2*np.pi*np.cumsum(ff)/R
   for h in range(1,int(rng.integers(5,15))): y+=np.sin(h*ph+phase[h])/(h**rng.uniform(1.05,2.4))
  y*=.25+.75*np.maximum(0,np.sin(2*np.pi*rng.uniform(.6,3)*t+.7))**rng.uniform(.4,2)
 elif k==3:
  for start in np.arange(rng.uniform(0,.12),seconds,rng.uniform(.13,.5)):
   dt=t-start; ix=(dt>=0)&(dt<.4); z=dt[ix]; noise=rng.normal(0,1,len(z)); typ=rng.integers(0,3)
   if typ==0: sig=np.sin(2*np.pi*(rng.uniform(45,90)*z+55*(1-np.exp(-z*28))/28))*np.exp(-z*rng.uniform(12,35))+.12*noise*np.exp(-z*90)
   elif typ==1: sig=(.7*noise+.3*np.sin(2*np.pi*180*z))*np.exp(-z*rng.uniform(18,50))
   else: sig=np.diff(noise,prepend=0)*np.exp(-z*rng.uniform(30,85))*.4
   y[ix]+=sig*rng.uniform(.4,1)
 else:
  if rng.random()<.30: y=np.convolve(rng.normal(0,1,len(t)),np.ones(int(rng.integers(1,12)))/5,'same')
  else:
   for j in rng.choice(4, size=int(rng.integers(2,5)),replace=False): y+=source(int(j),rng,seconds)*rng.uniform(.5,1.3)
 y/=max(np.max(np.abs(y)),1e-8); y*=rng.uniform(.12,.8); y+=rng.normal(0,rng.uniform(.0002,.006),len(t)); return y

def feat(y):
 a=np.lib.stride_tricks.sliding_window_view(y,N)[::H];p=np.maximum(np.abs(np.fft.rfft(a*win,axis=1))*2/win.sum(),1e-8)**2
 tot=p[:,mask].sum(1); ok=p.max(1)>10**(-75/10);p=p[ok];tot=tot[ok]; rel=np.stack([p[:,m].sum(1)/np.maximum(tot,1e-16) for m in masks],1); lvl=10*np.log10(np.maximum(tot,1e-16)); concentration=np.sort(p[:,mask],axis=1)[:,-5:].sum(1)/tot; fl=np.exp(np.log(p[:,flat]).mean(1))/p[:,flat].mean(1)
 return np.r_[rel.mean(0),min(2,lvl.std()/20), np.abs(np.diff(rel,axis=0)).sum(1).mean() if len(rel)>1 else 0, concentration.mean(),fl.mean()]
def dataset(seed,n):
 rng=np.random.default_rng(seed); x=[];y=[]
 for k in range(5):
  for _ in range(n): x.append(feat(source(k,rng)));y.append(k)
 return np.array(x),np.array(y)
if __name__=='__main__':
 x,y=dataset(5521,100); xt,yt=dataset(99271,30); sc=StandardScaler().fit(x); model=LogisticRegression(C=2,max_iter=1500).fit(sc.transform(x),y); prob=model.predict_proba(sc.transform(xt)); top=prob.argmax(1); sortedp=np.sort(prob,axis=1); accepted=(sortedp[:,-1]>=.78)&(sortedp[:,-1]-sortedp[:,-2]>=.30)&(top!=4)
 print('Train',len(y),'held-out',len(yt),'accuracy',np.mean(top==yt));print(confusion_matrix(yt,top)); print('Accepted',accepted.sum(),'correct',np.sum(top[accepted]==yt[accepted]));
 def arr(a):return '{'+','.join(f'{v:.9g}' for v in a)+'}'
 w=model.coef_/sc.scale_; b=model.intercept_-w@sc.mean_; root=Path(__file__).resolve().parents[1]; (root/'Source/MaterialWeights.h').write_text('#pragma once\nnamespace aura {\ninline constexpr double materialWeights[5][11]={'+','.join(arr(row) for row in w)+'};\ninline constexpr double materialBias[5]='+arr(b)+';\n}\n'); (root/'tests/material_fixture.h').write_text('#pragma once\ninline constexpr double fixture[150][11]={'+','.join(arr(row) for row in xt)+'};\ninline constexpr int expected[150]={'+','.join(map(str,yt))+'};\n')
