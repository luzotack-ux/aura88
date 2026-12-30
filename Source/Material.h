#pragma once
#include "Dsp.h"
#include "MaterialWeights.h"
namespace aura {
enum class Material { bass, voice, melodic, percussion, unknown };
struct MaterialResult { Material kind=Material::unknown; float confidence=0; };
inline const char* materialName(Material m){switch(m){case Material::bass:return "Bass";case Material::voice:return "Voice-like";case Material::melodic:return "Melodic";case Material::percussion:return "Percussive";default:return "Uncertain / mixed";}}
inline MaterialResult classify(const std::array<double,11>& f){std::array<double,5> s{};for(int k=0;k<5;k++){s[k]=materialBias[k];for(int j=0;j<11;j++)s[k]+=materialWeights[k][j]*f[j];if(!std::isfinite(s[k]))return {};}double mx=*std::max_element(s.begin(),s.end()),sum=0;for(auto& x:s){x=std::exp(x-mx);sum+=x;}int k=int(std::max_element(s.begin(),s.end())-s.begin());double best=s[k]/sum;s[k]=0;double next=*std::max_element(s.begin(),s.end())/sum;return {k==4||best<.78||best-next<.30?Material::unknown:Material(k),float(best)};}
struct MaterialStats {
 static constexpr std::array<double,8> edges{20,120,300,700,1500,3500,7000,14000};
 std::array<double,7> sums{},prev{},contrast{},contrast2{};double meanLevel=0,m2=0,flux=0,concentration=0,flatness=0;int count=0;
 void add(const Spectrum& s,double sr){std::array<double,7> p{};std::array<double,5> tops{};double total=0,flatSum=0,flatLog=0;int nf=0,band=0;double step=sr/fftSizeForRate(sr);for(int i=1;i<binsForRate(sr);i++){double hz=i*step;if(hz<20)continue;if(hz>=14000)break;while(band<6&&hz>=edges[band+1])++band;double v=std::pow(10.,std::max(-160.f,s[i])*.1);p[band]+=v;total+=v;if(v>tops[0]){tops[0]=v;std::sort(tops.begin(),tops.end());}if(hz>=100&&hz<7000){flatSum+=v;flatLog+=std::log(v);nf++;}}
 if(total<1e-14||nf==0)return;count++;double level=10*std::log10(total),d=level-meanLevel;meanLevel+=d/count;m2+=d*(level-meanLevel);for(int j=0;j<7;j++){double r=p[j]/total;sums[j]+=r;if(count>1)flux+=std::abs(r-prev[j]);prev[j]=r;}for(int j=1;j<6;j++){double c=10*std::log10(std::max(1e-16,p[j])/std::max(1e-16,std::min(p[j-1],p[j+1])));contrast[j]+=c;contrast2[j]+=c*c;}for(auto v:tops)concentration+=v/total;flatness+=std::exp(flatLog/nf)/(flatSum/nf);}
 std::array<double,11> features()const{std::array<double,11> f{};if(count<2)return f;for(int j=0;j<7;j++)f[j]=sums[j]/count;f[7]=std::min(2.,std::sqrt(std::max(0.,m2/count))/20);f[8]=flux/(count-1);f[9]=concentration/count;f[10]=flatness/count;return f;}
 MaterialResult result()const{return count>=32?classify(features()):MaterialResult{};}
 // One optional broad bell, only for a persistent valley with real energy and confident source type.
 // No gain on silence, percussion, mixed sources, or already bright material. Never fill a deep null.
 Band tone(MaterialResult r)const{if(count<60||r.confidence<.90f)return {};int j=r.kind==Material::bass?1:r.kind==Material::voice?4:r.kind==Material::melodic?3:-1;if(j<0)return {};double c=contrast[j]/count,sd=std::sqrt(std::max(0.,contrast2[j]/count-c*c)),share=sums[j]/count;if(c>-4||c< -15||sd>4.5||share<.012)return {};return {float(std::sqrt(edges[j]*edges[j+1])),float(std::clamp((-c-3)*.10,.4,1.25)),.8f,0,true,false,true,-30};}
};
// Additional protection only; classification never increases a cut by itself.
inline void protectMaterial(std::vector<Peak>& peaks,MaterialResult r){if(r.kind==Material::unknown){peaks.erase(std::remove_if(peaks.begin(),peaks.end(),[](const Peak& p){return p.hz<250.f || (p.hz<600.f && !p.broad);}),peaks.end());return;}if(r.confidence<.90f)return;peaks.erase(std::remove_if(peaks.begin(),peaks.end(),[&](const Peak& p){return (r.kind==Material::bass&&p.hz<300.f)||(r.kind==Material::percussion&&p.prominence<15.f);}),peaks.end());if(r.kind==Material::percussion)for(auto& p:peaks)p.confidence*=.80f;}
inline bool appendTone(SmartPlan& p,Band t){if(!t.on||t.gain<=0)return false;int free=-1;for(int j=0;j<bands;j++){auto b=p.values[j];if(b.on&&std::abs(std::log(b.hz/t.hz))<.70)return false;if(free<0&&!p.used[j]&&!b.on)free=j;}if(free<0){p.blocked++;return false;}p.values[free]=t;p.used[free]=true;p.applied++;return true;}
}
