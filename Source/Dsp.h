#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>
#include <limits>
namespace aura {
constexpr double pi=3.14159265358979323846;
constexpr int bands=8, fftSize=4096, maxFFT=16384, bins=maxFFT/2+1;
inline int fftSizeForRate(double sr){return sr>110000?16384:sr>55000?8192:4096;}
inline int binsForRate(double sr){return fftSizeForRate(sr)/2+1;}
inline float db(float x){return 20.f*std::log10(std::max(x,1e-8f));}
inline float amp(float d){return std::pow(10.f,d/20.f);}
struct Band { float hz=1000, gain=0, q=1; int type=0; bool on=false; bool dynamic=false, automatic=false; float threshold=-30; };
struct Coeff { double b0=1,b1=0,b2=0,a1=0,a2=0; };
inline Coeff coeff(Band b,double sr){
 if(!b.on || (b.type==0 && std::abs(b.gain)<1e-6f))return {};
 double w=2*pi*std::clamp<double>(b.hz,10,sr*.475)/sr,c=std::cos(w),s=std::sin(w),q=std::clamp<double>(b.q,.2,18), A=std::pow(10.,b.gain/40.), al=s/(2*q), a0=1,b0=1,b1=0,b2=0,a1=0,a2=0;
 switch(b.type){
 case 1: b0=(1+c)/2;b1=-(1+c);b2=b0;a0=1+al;a1=-2*c;a2=1-al;break;
 case 2: b0=(1-c)/2;b1=1-c;b2=b0;a0=1+al;a1=-2*c;a2=1-al;break;
 case 3: {double z=std::sqrt(2*A)*s; b0=A*((A+1)-(A-1)*c+z);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-z);a0=(A+1)+(A-1)*c+z;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-z;break;}
 case 4: {double z=std::sqrt(2*A)*s;b0=A*((A+1)+(A-1)*c+z);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-z);a0=(A+1)-(A-1)*c+z;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-z;break;}
 case 5: b0=1;b1=-2*c;b2=1;a0=1+al;a1=-2*c;a2=1-al;break;
 default:b0=1+al*A;b1=-2*c;b2=1-al*A;a0=1+al/A;a1=-2*c;a2=1-al/A;break;
 }return {b0/a0,b1/a0,b2/a0,a1/a0,a2/a0};
}
inline double response(Coeff c,double hz,double sr){auto z=std::polar(1.,-2*pi*hz/sr);return std::abs((c.b0+c.b1*z+c.b2*z*z)/(1.+c.a1*z+c.a2*z*z));}
struct Filter { double s1=0,s2=0; double tick(double x,Coeff c){double y=c.b0*x+s1;s1=c.b1*x-c.a1*y+s2;s2=c.b2*x-c.a2*y;if(!std::isfinite(y)||!std::isfinite(s1)||!std::isfinite(s2)){s1=s2=0;return 0;}if(std::abs(s1)<1e-25)s1=0;if(std::abs(s2)<1e-25)s2=0;return y;} };
// Stable coefficient interpolation (the second-order Schur stability region is convex).
inline Coeff mix(Coeff a,Coeff b,double t){return {a.b0+(b.b0-a.b0)*t,a.b1+(b.b1-a.b1)*t,a.b2+(b.b2-a.b2)*t,a.a1+(b.a1-a.a1)*t,a.a2+(b.a2-a.a2)*t};}
inline Coeff bandpass(float hz,float q,double sr){double w=2*pi*std::clamp<double>(hz,10,sr*.475)/sr, a=std::sin(w)/(2*std::clamp<double>(q,.2,18)),d=1+a;return {a/d,0,-a/d,-2*std::cos(w)/d,(1-a)/d};}
inline bool equal(Coeff a,Coeff b){return a.b0==b.b0&&a.b1==b.b1&&a.b2==b.b2&&a.a1==b.a1&&a.a2==b.a2;}
inline bool equal(Band a,Band b){return a.hz==b.hz&&a.gain==b.gain&&a.q==b.q&&a.type==b.type&&a.on==b.on&&a.dynamic==b.dynamic&&a.automatic==b.automatic&&a.threshold==b.threshold;}
inline bool identity(Coeff a){return equal(a,{});}
struct Ramp {
 float value=0,target=0,step=0;int left=0;
 void set(float v,int n){if(v==target)return;target=v;left=n;step=(v-value)/n;}
 float tick(){if(left&&!--left)value=target;else if(left)value+=step;return value;}
};
struct Engine {
 double sr=48000,attack=.001,release=.001; int interval=48,rampSamples=576,phase=0,solo=-1;float amount=1;
 std::array<Coeff,bands> current{},target{},detector{},reference{},increment{};
 std::array<std::array<Filter,bands>,2> filters{},detectFilters{},referenceFilters{};std::array<Filter,2> soloFilters{};
 std::array<Band,bands> settings{};std::array<float,bands> envelope{},referenceEnvelope{},effective{};std::array<int,bands> remaining{};std::array<bool,bands> live{},dynamic{},forceDynamic{};
 std::array<int,bands> active{},detectors{};int nActive=0,nDynamic=0;bool dirty=true;
 Ramp wet{1,1},delta{},level{1,1},soloMix{};Coeff soloCoeff{},soloTarget{};
 void prepare(double rate){*this=Engine{};sr=rate;interval=std::max(16,int(sr*.001));rampSamples=std::max(1,int(sr*.012));attack=1-std::exp(-1./(.010*sr));release=1-std::exp(-1./(.150*sr));}
 void rebuild(){nActive=nDynamic=0;for(int k=0;k<bands;k++){if(live[k]||dynamic[k])active[nActive++]=k;if(dynamic[k])detectors[nDynamic++]=k;}dirty=false;}
 void aim(int k,Coeff c,int duration){if(equal(c,target[k]))return;target[k]=c;remaining[k]=std::max(1,duration);auto a=current[k];double n=remaining[k];increment[k]={(c.b0-a.b0)/n,(c.b1-a.b1)/n,(c.b2-a.b2)/n,(c.a1-a.a1)/n,(c.a2-a.a2)/n};if(!live[k]){live[k]=true;dirty=true;}}
 void set(const std::array<Band,bands>& b,float intensity=1,int audition=-1){float next=std::clamp(intensity,0.f,1.f);int ns=audition>=0&&audition<bands&&b[audition].on?audition:-1;
 if(ns!=solo||(ns>=0&&(b[ns].hz!=settings[ns].hz||b[ns].q!=settings[ns].q))){if(ns>=0){soloTarget=bandpass(b[ns].hz,b[ns].q,sr);if(soloMix.value==0){soloCoeff=soloTarget;soloFilters={};}}solo=ns;}
 for(int k=0;k<bands;k++){auto a=b[k];bool changed=!equal(a,settings[k]);if(!changed&&(!a.automatic||next==amount))continue;bool was=dynamic[k];bool is=a.on&&a.dynamic&&a.type==0&&a.gain<0&&(!a.automatic||next>0);if(was!=is){dynamic[k]=is;dirty=true;if(is)forceDynamic[k]=true;}if(is){if(!was||a.hz!=settings[k].hz||a.q!=settings[k].q||a.automatic!=settings[k].automatic){detector[k]=bandpass(a.hz,a.q,sr);reference[k]=bandpass(a.hz,std::max(.5f,a.q/3),sr);envelope[k]=referenceEnvelope[k]=0;detectFilters[0][k]={};detectFilters[1][k]={};referenceFilters[0][k]={};referenceFilters[1][k]={};}}else{envelope[k]=0;a.on=a.on&&(!a.automatic||next>0);a.gain*=a.automatic?next:1;aim(k,coeff(a,sr),rampSamples);effective[k]=a.on?a.gain:0;}settings[k]=b[k];}amount=next;if(dirty)rebuild();}
 void tick(float* v,int n,bool bypass,bool diff,float out=1){
  for(int ch=0;ch<n;ch++)if(!std::isfinite(v[ch]))v[ch]=0;
  for(int j=0;j<nDynamic;j++){int k=detectors[j];const auto& a=settings[k];float power=0,ref=0;for(int ch=0;ch<n;ch++){float y=detectFilters[ch][k].tick(v[ch],detector[k]);power=std::max(power,y*y);if(a.automatic){float r=referenceFilters[ch][k].tick(v[ch],reference[k]);ref=std::max(ref,r*r);}}envelope[k]+=(power-envelope[k])*float(power>envelope[k]?attack:release);if(a.automatic)referenceEnvelope[k]+=(ref-referenceEnvelope[k])*float(ref>referenceEnvelope[k]?attack:release);if(phase==0){float dbLevel=db(std::sqrt(std::max(0.f,envelope[k])));float factor=std::clamp((dbLevel-a.threshold)/12.f,0.f,1.f); // smoothstep avoids abrupt knee
 factor=factor*factor*(3-2*factor);if(a.automatic){float ratio=envelope[k]/std::max(1e-12f,referenceEnvelope[k]);float tonal=std::clamp((ratio-.38f)/.30f,0.f,1.f);factor*=tonal*tonal*(3-2*tonal);}float g=a.gain*factor*(a.automatic?amount:1);if(forceDynamic[k]||std::abs(g-effective[k])>=.025f || (g==0&&effective[k]!=0)){forceDynamic[k]=false;auto mod=a;mod.gain=g;effective[k]=g;aim(k,coeff(mod,sr),interval);}}}
  if(++phase>=interval)phase=0;
  for(int j=0;j<nActive;j++){int k=active[j];if(remaining[k]){if(!--remaining[k]){current[k]=target[k];if(identity(current[k])){live[k]=false;filters[0][k]={};filters[1][k]={};dirty=true;}}else{auto& c=current[k];auto d=increment[k];c.b0+=d.b0;c.b1+=d.b1;c.b2+=d.b2;c.a1+=d.a1;c.a2+=d.a2;}}}
  if(dirty)rebuild();wet.set(float(!bypass),rampSamples);delta.set(float(diff),rampSamples);level.set(out,rampSamples);soloMix.set(float(solo>=0&&!diff),rampSamples);
  float w=wet.tick(),d=delta.tick(),l=level.tick(),sm=soloMix.tick();if(sm>0)soloCoeff=mix(soloCoeff,soloTarget,1./rampSamples);
  if(nActive==0&&d==0&&l==1&&sm==0)return;
  for(int ch=0;ch<n;ch++){double dry=v[ch], y=dry;for(int j=0;j<nActive;j++){int k=active[j];if(live[k])y=filters[ch][k].tick(y,current[k]);}double normal=y*l;double processed=normal+(dry-y-normal)*d;if(sm>0){float audition=soloFilters[ch].tick(dry,soloCoeff);processed+=(audition-processed)*sm;}double result=w==0?dry:(w==1?processed:dry+(processed-dry)*w);v[ch]=std::isfinite(result)&&std::abs(result)<=double(std::numeric_limits<float>::max())?float(result):0.f;}
 }
};
struct Peak {float hz=0, level=-160, prominence=0;int index=0;float widthQ=6,confidence=0;bool broad=false;float maxCut=5.f;};
using Spectrum=std::array<float,bins>;
inline Peak peakAt(const Spectrum& s,int i,double sr){float l=s[i-1],m=s[i],r=s[i+1],den=l-2*m+r;float off=std::abs(den)>1e-6f?std::clamp(.5f*(l-r)/den,-.5f,.5f):0;return {float((i+off)*sr/fftSizeForRate(sr)),m-.25f*(l-r)*off,0,i};}
// Compare a local peak against robust adjacent spectral shoulders, not distant troughs.
inline std::vector<Peak> candidates(const Spectrum& s,double sr){std::vector<Peak> p;int n=fftSizeForRate(sr),limit=binsForRate(sr);float top=*std::max_element(s.begin(),s.begin()+limit);int lo=std::max(3,int(160*n/sr)),hi=std::min(limit-3,int(12500*n/sr));for(int i=lo;i<hi;i++){if(s[i]<std::max(-78.f,top-38.f)||s[i]<=s[i-1]||s[i]<s[i+1])continue;int near=std::max(3,int(i*.045)),far=std::max(near+3,int(i*.18));if(i-far<1||i+far>=limit)continue;double a=0,b=0;int count=0;for(int k=near;k<=far;k++){a+=s[i-k];b+=s[i+k];count++;}float prominence=s[i]-float(std::max(a,b)/count);if(prominence<9)continue;auto pk=peakAt(s,i,sr);pk.prominence=prominence;int left=i,right=i;while(left>1&&i-left<far&&s[left]>s[i]-6)--left;while(right<limit-2&&right-i<far&&s[right]>s[i]-6)++right;pk.widthQ=std::clamp(float(i)/std::max(2,right-left),3.f,12.f);p.push_back(pk);}return p;}
// Only narrow, prominent partials constitute harmonic evidence; random FFT maxima do not.
inline bool harmonic(const Peak& p,const std::vector<Peak>& all){for(const auto& a:all){if(a.hz>=p.hz*.8||a.level<p.level-20)continue;float ratio=p.hz/a.hz;int h=int(std::round(ratio));if(h>=2&&h<=12&&std::abs(ratio-h)<.012f*h && (h<=3||a.level>=p.level-8))return true; // Extended partials require corroboration from several other harmonics.
 if(h>=5&&h<=24&&std::abs(ratio-h)<.014f*h&&a.level>=p.level-12){int relatives=0;for(const auto& v:all){if(v.hz<=a.hz*1.5f||v.hz>=p.hz*.97f||v.level<p.level-18)continue;float r=v.hz/a.hz;int m=int(std::round(r));if(m>=2&&m<h&&std::abs(r-m)<.014f*m)++relatives;}if(relatives>=2)return true;}}for(const auto& a:all){if(a.hz<=p.hz*1.5||a.level<p.level-20)continue;float ratio=a.hz/p.hz;int h=int(std::round(ratio));if(h>=2&&h<=6&&std::abs(ratio-h)<.012f*h)return true;}return false;}
inline std::vector<Peak> eligible(const Spectrum& s,double sr){auto p=candidates(s,sr);std::vector<Peak> harmonics;int n=binsForRate(sr);float top=*std::max_element(s.begin(),s.begin()+n);for(int i=2;i<n-2;i++)if(s[i]>std::max(-80.f,top-30.f)&&s[i]>s[i-1]&&s[i]>=s[i+1]&&s[i]>s[i-2]+5&&s[i]>s[i+2]+5){auto a=peakAt(s,i,sr);int d=std::max(4,int(i*.035));if(i-d<1||i+d>=n)continue;float shoulder=0;for(int j=3;j<=d;j++)shoulder+=s[i-j]+s[i+j];if(s[i]-shoulder/(2*(d-2))>=12)harmonics.push_back(a);}
 std::vector<Peak> result;for(auto a:p){if(harmonic(a,harmonics))continue;int i=a.index,d=std::max(5,int(i*.20));if(i-d<1||i+d>=n)continue;int count=0;for(int j=i-d;j<=i+d;j++)if(std::abs(j-i)>3&&s[j]>a.level-42)count++;if(count<d/2)continue;result.push_back(a);}std::sort(result.begin(),result.end(),[](auto a,auto b){return a.prominence>b.prominence;});return result;}
// Shared prescription used by the plugin and the end-to-end tests. Manual bands are never overwritten.
inline Band smartBand(Peak p){const float depth=p.broad?std::clamp((p.prominence-4.f)*.45f*p.confidence,.8f,3.f):std::clamp((p.prominence-7.f)*.38f*p.confidence,1.5f,5.f);return {p.hz,-std::min(depth,p.maxCut),p.widthQ,0,true,true,true,std::clamp(p.level-20.f,-90.f,-8.f)};}
// Wide resonances require energy across several bins, not just one loud partial.
// A local two-sided shoulder rejects spectral tilt. Only use on long-term, non-tonal spectra.
inline std::vector<Peak> broadCandidates(const Spectrum& s,double sr){
 std::vector<Peak> out;const double step=sr/fftSizeForRate(sr);const int n=binsForRate(sr);const float top=*std::max_element(s.begin(),s.begin()+n);
 auto mean=[&](double lo,double hi){int a=std::max(1,int(std::ceil(lo/step))),b=std::min(n-1,int(std::floor(hi/step)));if(b<a)return -160.f;double sum=0;for(int i=a;i<=b;i++)sum+=s[i];return float(sum/(b-a+1));};
 for(double f=240;f<8500&&f*1.6<sr*.475;f*=std::pow(2.,1./24)){
  const float center=mean(f*.92,f*1.08),left=mean(f*.63,f*.76),right=mean(f*1.32,f*1.58);float prom=center-std::max(left,right);if(prom<5.5f||center< std::max(-85.f,top-35.f))continue;
  if(center<mean(f*.86,f*1.00)||center<mean(f*1.00,f*1.15))continue;
  int a=int(std::ceil(f*.91/step)),b=int(std::floor(f*1.09/step)),good=0;for(int i=a;i<=b;i++)if(s[i]>=center-6.f)good++;if(b-a<3||good<.75f*(b-a+1))continue;
  out.push_back({float(f),center,prom,int(f/step),3.2f,.8f,true});
 }
 std::sort(out.begin(),out.end(),[](auto a,auto b){return a.prominence>b.prominence;});std::vector<Peak> result;for(auto p:out){bool close=false;for(auto q:result)if(std::abs(std::log(p.hz/q.hz))<.32)close=true;if(!close)result.push_back(p);if(result.size()==2)break;}return result;
}
struct SmartPlan {std::array<Band,bands> values{};std::array<bool,bands> used{};int applied=0,blocked=0;};
inline SmartPlan planSmart(std::array<Band,bands> existing,std::array<bool,bands> used,const std::vector<Peak>& peaks){SmartPlan plan{existing,used};for(int k=0;k<bands;k++)if(existing[k].automatic){plan.values[k]={};plan.used[k]=false;}for(auto p:peaks){bool overlap=false;int free=-1;for(int j=0;j<bands;j++){auto b=plan.values[j];if(b.on&&std::abs(std::log(b.hz/p.hz))<.10)overlap=true;if(free<0&&!plan.used[j]&&!b.on)free=j;}if(overlap||free<0){plan.blocked++;continue;}plan.values[free]=smartBand(p);plan.used[free]=true;plan.applied++;}return plan;}
}
