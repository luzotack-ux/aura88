#pragma once
#include "Material.h"
namespace aura {
enum class Profile { automatic, vocal, melody, bass, drums, kick, snare, hats, synth, master };
inline constexpr int profileCount=10;
inline const char* profileName(Profile p){switch(p){case Profile::vocal:return "Vocal";case Profile::melody:return "Melodic";case Profile::bass:return "Bass / 808";case Profile::drums:return "Drums";case Profile::kick:return "Kick";case Profile::snare:return "Snare";case Profile::hats:return "Hi-hat";case Profile::synth:return "Synth";case Profile::master:return "Master / Mix";default:return "Auto Detect";}}
inline Profile resolveProfile(Profile p,MaterialResult r){if(p!=Profile::automatic)return p;switch(r.kind){case Material::voice:return Profile::vocal;case Material::melodic:return Profile::melody;case Material::bass:return Profile::bass;case Material::percussion:return Profile::drums;default:return Profile::master;}}
struct Zone{float lo,hi,excess,limit;};
// These are search regions, not predetermined EQ cuts or target curves.
inline std::array<Zone,3> zones(Profile p){switch(p){
case Profile::vocal:return {{{220,500,8,2},{500,1200,8,2},{2200,9000,7,3}}};
case Profile::bass:return {{{350,700,9,1.5},{700,1800,9,1.5},{1800,5000,9,2}}};
case Profile::kick:return {{{220,500,8,2},{500,1200,8,2},{2500,6000,10,1.5}}};
case Profile::snare:return {{{400,900,9,2},{900,2500,9,2},{2500,8500,9,2}}};
case Profile::hats:return {{{700,2000,11,1},{2500,5000,9,2},{5000,11000,8,2}}};
case Profile::drums:return {{{300,650,10,1.5},{650,1800,9,2},{2500,10000,9,2}}};
case Profile::synth:case Profile::melody:return {{{300,650,9,1.5},{650,2000,9,2},{2500,9000,9,2}}};
default:return {{{300,650,11,1},{650,1800,9,1.5},{2500,9000,9,1.5}}};}}
inline std::vector<Peak> profileCandidates(const Spectrum& s,double sr,Profile p){
 const int n=binsForRate(sr);const double step=sr/fftSizeForRate(sr);std::vector<double> sum(n+1);for(int i=0;i<n;++i)sum[i+1]=sum[i]+s[i];
 auto mean=[&](double lo,double hi){int a=std::max(1,int(std::ceil(lo/step))),b=std::min(n-1,int(std::floor(hi/step)));return b>=a?float((sum[b+1]-sum[a])/(b-a+1)):-160.f;};
 float top=*std::max_element(s.begin(),s.begin()+n);std::vector<Peak> result;
 for(auto z:zones(p)){Peak best;float score=0;for(double f=z.lo;f<=z.hi&&f*1.6<sr*.475;f*=1.0293022366){int a=int(std::ceil(f*.90/step)),b=int(std::floor(f*1.10/step));if(b-a<4)continue;float center=mean(f*.90,f*1.10),left=mean(f*.63,f*.76),right=mean(f*1.32,f*1.58);float excess=center-std::max(left,right);if(excess<z.excess||center<std::max(-80.f,top-32.f))continue;int good=0;for(int i=a;i<=b;++i)if(s[i]>=center-5)++good;if(good<.8*(b-a+1))continue;if(center<mean(f*.84,f)||center<mean(f,f*1.19))continue;if(excess>score){score=excess;best={float(f),center,excess,int(f/step),2.6f,.85f,true};}}if(score>0)result.push_back(best);}
 return result;
}
inline float profileLimit(Profile p,float hz){for(auto z:zones(p))if(hz>=z.lo&&hz<=z.hi)return z.limit;return 0;}
inline std::vector<Peak> persistentProfile(const std::vector<Spectrum>& windows,double sr,Profile p){
 if(windows.size()<3)return {};
 std::vector<std::vector<Peak>> evidence;for(auto& w:windows)evidence.push_back(profileCandidates(w,sr,p));
 std::vector<Peak> accepted;
 for(const auto& row:evidence)for(auto peak:row){int hits=0;double hz=0,level=0,prom=0;
  for(const auto& c:evidence){auto it=std::min_element(c.begin(),c.end(),[&](Peak a,Peak b){return std::abs(std::log(a.hz/peak.hz))<std::abs(std::log(b.hz/peak.hz));});if(it!=c.end()&&std::abs(std::log(it->hz/peak.hz))<.17){++hits;hz+=std::log(it->hz);level+=it->level;prom+=it->prominence;}}
  if(hits<std::max(3,int(std::ceil(windows.size()*.7))))continue;
  peak.hz=float(std::exp(hz/hits));peak.level=float(level/hits);peak.prominence=float(prom/hits);peak.confidence=float(hits)/float(windows.size());
  auto similar=std::find_if(accepted.begin(),accepted.end(),[&](Peak x){return std::abs(std::log(x.hz/peak.hz))<.20;});
  if(similar==accepted.end())accepted.push_back(peak);else if(peak.confidence>similar->confidence||(peak.confidence==similar->confidence&&peak.prominence>similar->prominence))*similar=peak;
 }
 std::sort(accepted.begin(),accepted.end(),[](Peak a,Peak b){return a.confidence*a.prominence>b.confidence*b.prominence;});
 return accepted;
}
// Sign-selective routing keeps both learned plans editable; manual bands never gated.
inline Band routedBand(Band b,bool clean,bool enhance){if(b.automatic&&((b.gain<0&&!clean)||(b.gain>0&&!enhance)))b.on=false;return b;}
inline MaterialResult profileMaterial(Profile p,MaterialResult detected){switch(p){case Profile::vocal:return {Material::voice,1};case Profile::bass:return {Material::bass,1};case Profile::melody:case Profile::synth:return {Material::melodic,1};case Profile::drums:case Profile::kick:case Profile::snare:case Profile::hats:return {Material::percussion,1};case Profile::master:return {Material::unknown,0};default:return detected;}}
}
