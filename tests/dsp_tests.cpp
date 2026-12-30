#include "../Source/Dsp.h"
#include <iostream>
#include <random>
#include <cstdlib>
void check(bool a,const char* m){if(!a){std::cerr<<"FAIL: "<<m<<"\n";std::exit(1);}}
int main(){using namespace aura;for(double sr:{44100.,48000.,96000.,192000.}){Band b{1000,-6,2,0,true};auto c=coeff(b,sr);check(std::abs(db(float(response(c,1000,sr)))+6)<.001,"bell center accuracy");for(int t=0;t<6;t++)for(float f:{20.f,1000.f,20000.f})for(float q:{.2f,1.f,18.f}){auto d=coeff({f,18,q,t,true},sr);check(std::abs(d.a2)<1 && 1+d.a1+d.a2>0 && 1-d.a1+d.a2>0,"stable poles");}Engine e;e.prepare(sr);std::array<Band,bands> bs{};e.set(bs);for(int i=0;i<1000;i++){float v[2]={.5f,-.5f};e.tick(v,2,false,false,1);check(v[0]==.5f&&v[1]==-.5f,"flat identity");}bs[0]=b;e.set(bs);double in=0,out=0;for(int i=0;i<int(sr*2);i++){float s=float(std::sin(2*pi*1000*i/sr));float v[2]={s,-s};e.tick(v,2,false,false,1);if(i>sr){in+=s*s;out+=v[0]*v[0];check(std::abs(v[0]+v[1])<1e-6,"channel isolation");}}check(std::abs(10*std::log10(out/in)+6)<.02,"measured gain");for(int i=0;i<int(sr);i++){float v[2]={.25f,-.25f};e.tick(v,2,true,false,1);if(i>sr*.8)check(std::abs(v[0]-.25f)<.00001,"bypass unity");}e.prepare(sr);e.set({});for(int i=0;i<int(sr);i++){float v[2]={.5f,-.5f};e.tick(v,2,false,true,1);if(i>sr*.8)check(std::abs(v[0])<.0001,"delta null");}std::mt19937 rng(17);std::uniform_real_distribution<float> rand(-1,1);for(int i=0;i<48000;i++){if(i%64==0){for(auto& a:bs)a={20*std::pow(1000.f,(rand(rng)+1)/2),18*rand(rng),.2f+17.8f*(rand(rng)+1)/2,int(rng()%6),true};e.set(bs);}float v[2]={rand(rng),rand(rng)};e.tick(v,2,false,false,1);check(std::isfinite(v[0])&&std::isfinite(v[1]),"finite rapid automation");}}
// Dynamic attenuation is conditional; Amount and Clean do not change manual bands.
for(double sr:{44100.,48000.,96000.,192000.}){
 auto measure=[&](Band b,float amp0,float intensity,int audition=-1,bool delta=false,bool bypass=false,float tone=1000.f){Engine e;e.prepare(sr);std::array<Band,bands> bs{};bs[0]=b;e.set(bs,intensity,audition);double dry=0,wet=0;for(int i=0;i<int(sr*1.1);i++){float a=amp0*float(std::sin(2*pi*tone*i/sr)),v[2]={a,0};e.tick(v,2,bypass,delta);check(std::isfinite(v[0])&&std::abs(v[1])<1e-12,"dynamic stereo isolation");if(i>sr*.75){dry+=a*a;wet+=v[0]*v[0];}}return 10*std::log10(std::max(wet,1e-30)/dry);};
 Band d{1000,-6,5,0,true,true,true,-32};
 check(std::abs(measure(d,.005f,1))<.03,"quiet dynamic transparent");
 check(std::abs(measure(d,.5f,1)+6)<.08,"loud dynamic full cut");
 check(std::abs(measure(d,.5f,.5f)+3)<.08,"smart amount proportional");
 check(std::abs(measure(d,.5f,0))<.03,"clean off unity");
 check(std::abs(measure(d,.5f,1,-1,false,true))<.03,"dynamic bypass unity");
 d.automatic=false;check(std::abs(measure(d,.5f,0)+6)<.08,"manual unaffected by smart amount");
 check(std::abs(measure(d,.5f,1,0))<.08,"solo center unity");
 check(measure(d,.5f,1,0,false,false,8000)<-20,"solo rejects other frequency");
 check(std::abs(measure(d,.5f,1,-1,true)-20*std::log10(1-amp(-6)))<.1,"dynamic delta subtraction");
 // release: a previously loud tone must recover during quiet signal
 Engine e;e.prepare(sr);std::array<Band,bands> bs{};bs[0]=d;e.set(bs);for(int i=0;i<int(sr);i++){float v[2]={.5f*float(std::sin(2*pi*1000*i/sr)),0};e.tick(v,2,false,false);}check(e.effective[0]<-5.8f,"dynamic active");for(int i=0;i<int(sr*2);i++){float v[2]={0,0};e.tick(v,2,false,false);}check(std::abs(e.effective[0])<.01,"dynamic release");
}
Spectrum s;s.fill(-160);check(eligible(s,48000).empty(),"silence protected");s[85]=-12;s[84]=-25;s[86]=-30;check(eligible(s,48000).empty(),"isolated tone protected");auto p=peakAt(s,85,48000);check(std::abs(p.hz-85*48000./fftSize)<6,"interpolated peak");s.fill(-42);s[85]=-10;s[84]=-25;s[86]=-28;check(!eligible(s,48000).empty(),"narrow resonance in broadband detected");std::cout<<"PASS: filter response, pole stability, stereo isolation, flat identity, bypass, delta, rapid automation, peak detection and protection; dynamic threshold, attack/release, amount, clean, solo and delta at four sample rates\n";}
