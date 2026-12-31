#pragma once
#include "Profile.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <chrono>
#include <cstdint>
#include <condition_variable>
namespace aura {
struct Sample {float preL,preR,postL,postR;};
// Audio producer never allocates, waits, or calls the FFT. Worker owns all FFT state.
class Analyzer {
 static constexpr unsigned capacity=32768,mask=capacity-1;
 struct Frame{Sample s;uint64_t seq;unsigned epoch;};
 std::array<Frame,capacity> queue{};std::atomic<unsigned> wr{0},rd{0};std::atomic<bool> running{false};std::thread thread;std::mutex sleepMutex;std::condition_variable wake;
 uint64_t sequence=0,expected=0;unsigned producerEpoch=0,workerEpoch=0,writeCursor=0,writeLimit=0,blockDrops=0;bool continuous=false;
 std::atomic<unsigned> drops{0},published{0},transforms{0};std::atomic<int> display{3};
 std::array<std::array<float,maxFFT>,4> ring{};std::array<std::complex<float>,maxFFT> work{},twiddle{};std::array<float,maxFFT> window{};std::array<unsigned,maxFFT> reverse{};int nfft=4096,nbins=2049,stride=1024,pos=0,filled=0,hop=0;double sr=48000;float norm=1;
 std::mutex lock;Spectrum pre{},post{};std::vector<Peak> suggestions;bool converged=false;MaterialStats material;MaterialResult learnedMaterial;Band learnedTone;std::atomic<unsigned> request{0};std::atomic<float> progress{0};std::atomic<int> status{0};
 struct Track{Peak p;int hits=0,lastFrame=0;double mean=0,m2=0;};std::vector<Track> tracks;int frames=0,stable=0;unsigned session=0;std::vector<Peak> last;double seen=0,elapsed=0;std::atomic<int> candidatesNow{0};Spectrum meanSpectrum{},chunkSpectrum{};int chunkFrames=0;std::vector<Peak> broadHistory;int chunks=0;std::vector<Spectrum> profileWindows;std::vector<Peak> profileCache;std::atomic<int> requestedProfile{0};Profile learnedProfile=Profile::automatic,cachedProfile=Profile::automatic;int cachedChunks=-1;
 void resetLearning(){tracks.clear();last.clear();material=MaterialStats{};frames=stable=0;seen=elapsed=0;progress=0;candidatesNow=0;meanSpectrum.fill(0);meanSpectrum[0]=-160;chunkSpectrum.fill(0);chunkFrames=chunks=0;broadHistory.clear();profileWindows.clear();profileCache.clear();cachedChunks=-1;}
 void resetWindow(){pos=filled=hop=0;}
 // Pack two real signals into one complex FFT. Recover both magnitudes independently;
 // opposite-phase stereo cannot cancel. Hann coherent-gain normalization is unchanged.
 void transformPair(int ch,Spectrum& out){for(int i=0;i<nfft;i++){int j=(pos+i)&(nfft-1);work[reverse[i]]={ring[ch][j]*window[i],ring[ch+1][j]*window[i]};}for(int len=2;len<=nfft;len*=2){int half=len/2,step=nfft/len;for(int base=0;base<nfft;base+=len)for(int j=0;j<half;j++){auto u=work[base+j],v=work[base+j+half]*twiddle[j*step];work[base+j]=u+v;work[base+j+half]=u-v;}}
 out.fill(-160);for(int i=0;i<nbins;i++){auto a=work[i],b=std::conj(work[(nfft-i)&(nfft-1)]);float scale=norm*.5f*((i==0||i==nbins-1)?.5f:1.f);out[i]=db(std::sqrt(std::max(std::norm(a+b),std::norm(a-b)))*scale);}transforms.fetch_add(1,std::memory_order_relaxed);}
 void analyze(){unsigned req=request.load(std::memory_order_acquire);if(req!=session){session=req;resetLearning();}bool learn=status.load()==1&&workerEpoch==session;int maskNow=display.load(std::memory_order_relaxed);if(!learn&&!maskNow)return;Spectrum in{},out{};if(learn||(maskNow&1))transformPair(0,in);if(maskNow&2)transformPair(2,out);
 if(maskNow){std::lock_guard<std::mutex> g(lock);if(maskNow&1)pre=in;if(maskNow&2)post=out;published.fetch_add(1,std::memory_order_release);}
 if(!learn)return;float max=*std::max_element(in.begin(),in.begin()+nbins);elapsed+=double(stride)/sr;if(max<-75){if(elapsed>=20){std::lock_guard<std::mutex> g(lock);if(request.load()==session&&status.load()==1){converged=false;suggestions.clear();progress=1;status=2;}}return;}
 seen+=double(stride)/sr;frames++;material.add(in,sr);
 for(int i=1;i<nbins;i++){meanSpectrum[i]+=(in[i]-meanSpectrum[i])/frames;chunkSpectrum[i]+=in[i];}++chunkFrames;
 if(chunkFrames>=48){Spectrum avg{};avg.fill(-160);for(int i=1;i<nbins;i++)avg[i]=chunkSpectrum[i]/chunkFrames;auto f=material.features();if(f[9]<.42)for(auto p:broadCandidates(avg,sr))broadHistory.push_back(p);if(profileWindows.size()<12)profileWindows.push_back(avg);++chunks;chunkFrames=0;chunkSpectrum.fill(0);}
 auto found=eligible(in,sr);if(found.size()>10)found.resize(10);
 for(auto p0:found){auto it=std::find_if(tracks.begin(),tracks.end(),[&](const auto& t){return std::abs(std::log(p0.hz/t.p.hz))<.025;});if(it==tracks.end()){if(tracks.size()<256)tracks.push_back({p0,1,frames,std::log(p0.hz),0});}else if(it->lastFrame!=frames){it->lastFrame=frames;it->hits++;double x=std::log(p0.hz),d=x-it->mean;it->mean+=d/it->hits;it->m2+=d*(x-it->mean);it->p.hz=float(std::exp(it->mean));it->p.prominence=.92f*it->p.prominence+.08f*p0.prominence;it->p.level=.92f*it->p.level+.08f*p0.level;it->p.widthQ=.92f*it->p.widthQ+.08f*p0.widthQ;}}
 if(frames%8!=0)return;std::vector<Peak> selected;for(auto t:tracks){float persistence=float(t.hits)/frames;double drift=t.hits>1?std::sqrt(t.m2/(t.hits-1)):1;if(persistence<.28f||t.hits<24||drift>.020||t.p.prominence<10.f)continue;t.p.confidence=std::clamp(std::min(1.f,persistence/.65f)*(1-float(drift)/.045f)*std::min(1.f,t.p.prominence/15),0.f,1.f);if(t.p.confidence>=.38f)selected.push_back(t.p);}
 std::sort(selected.begin(),selected.end(),[](auto a,auto b){return a.confidence*a.prominence>b.confidence*b.prominence;});std::vector<Peak> separated;for(auto p:selected){bool close=false;for(auto q:separated)if(std::abs(std::log(p.hz/q.hz))<.16)close=true;if(!close)separated.push_back(p);if(separated.size()==3)break;}selected=std::move(separated);
 // Require repeated broad spectral excess on multiple independent ~1 s windows.
 if(chunks>=3&&material.features()[9]<.42){for(auto p:broadCandidates(meanSpectrum,sr)){int hits=0;for(auto h:broadHistory)if(std::abs(std::log(h.hz/p.hz))<.16)++hits;if(hits< std::max(2,int(std::ceil(chunks*.6))))continue;bool close=false;for(auto q:selected)if(std::abs(std::log(q.hz/p.hz))<.22)close=true;if(!close&&selected.size()<3)selected.push_back(p);}}
 auto classification=material.result();auto chosen=Profile(requestedProfile.load());auto resolved=resolveProfile(chosen,classification);
 // Broad profile decisions require repeatable evidence and non-tonal context, including manual mode.
 if(profileWindows.size()>=3&&material.features()[9]<.32&& (chosen!=Profile::automatic || classification.kind!=Material::unknown)){
 if(cachedChunks!=chunks||cachedProfile!=resolved){profileCache=persistentProfile(profileWindows,sr,resolved);cachedChunks=chunks;cachedProfile=resolved;}
 for(auto p:profileCache){p.maxCut=profileLimit(resolved,p.hz);if(p.maxCut<=0)continue;bool close=false;for(auto q:selected)if(std::abs(std::log(q.hz/p.hz))<.25)close=true;if(!close&&selected.size()<5)selected.push_back(p);}}
 if(chosen!=Profile::automatic)for(auto& p:selected)if(p.broad){float cap=profileLimit(resolved,p.hz);p.maxCut=std::min(p.maxCut,cap>0?cap:1.f);}
 protectMaterial(selected,chosen==Profile::automatic?classification:profileMaterial(chosen,classification));
 // Protect bass fundamentals even when a user selects the 808 profile manually.
 if(resolved==Profile::bass)selected.erase(std::remove_if(selected.begin(),selected.end(),[](auto p){return p.hz<300;}),selected.end());
 bool same=selected.size()==last.size();for(auto p:selected){bool matched=false;for(auto q:last)if(std::abs(std::log(p.hz/q.hz))<.025)matched=true;same=same&&matched;}stable=same?stable+1:0;last=selected;
 if(request.load()==session&&status.load()==1){progress=std::min(.99f,float(seen/6.5));candidatesNow=int(selected.size());}
 if((seen>=3.5&&stable>=3&&!selected.empty())||(seen>=6.5&&stable>=3)||seen>=8||elapsed>=20){std::lock_guard<std::mutex> g(lock);if(request.load()==session&&status.load()==1){converged=seen>=3.5;suggestions=converged?selected:std::vector<Peak>{};learnedMaterial=classification;learnedProfile=resolved;learnedTone=material.tone(chosen==Profile::automatic?learnedMaterial:profileMaterial(chosen,classification));progress=1;status=2;}}
 }
 void loop(){while(running.load()){unsigned r=rd.load(std::memory_order_relaxed),w=wr.load(std::memory_order_acquire);if(r==w){if(!needed()){std::unique_lock<std::mutex> g(sleepMutex);wake.wait_for(g,std::chrono::milliseconds(250),[this]{return !running.load()||needed();});}else std::this_thread::sleep_for(std::chrono::milliseconds(2));continue;}while(r!=w&&running.load()){auto f=queue[r&mask];if(!continuous||f.seq!=expected||f.epoch!=workerEpoch){resetWindow();workerEpoch=f.epoch;continuous=true;if(status.load()==1&&workerEpoch==request.load()&&session!=workerEpoch){session=workerEpoch;resetLearning();}}expected=f.seq+1;auto s=f.s;ring[0][pos]=s.preL;ring[1][pos]=s.preR;ring[2][pos]=s.postL;ring[3][pos]=s.postR;pos=(pos+1)&(nfft-1);filled=std::min(filled+1,nfft);if(++hop>=stride){hop=0;if(filled==nfft)analyze();}rd.store(++r,std::memory_order_release);}}}
 public:
 Analyzer(){pre.fill(-160);post.fill(-160);}
 ~Analyzer(){stop();}void stop(){running=false;wake.notify_all();if(thread.joinable())thread.join();}
 void start(double rate){stop();sr=rate;nfft=fftSizeForRate(rate);nbins=nfft/2+1;stride=nfft/4;double sum=0;for(int i=0;i<nfft;i++){window[i]=float(.5-.5*std::cos(2*pi*i/(nfft-1)));sum+=window[i];twiddle[i]=std::polar(1.f,float(-2*pi*i/nfft));unsigned rev=0;for(int k=1,j=i;k<nfft;k*=2,j>>=1)rev=(rev<<1)|(j&1);reverse[i]=rev;}norm=float(2/sum);wr=rd=0;sequence=expected=0;continuous=false;producerEpoch=workerEpoch=writeCursor=writeLimit=blockDrops=0;resetWindow();session=request.load();status=0;resetLearning();drops=published=transforms=0;{std::lock_guard<std::mutex> g(lock);pre.fill(-160);post.fill(-160);suggestions.clear();}running=true;thread=std::thread([this]{loop();});}
 void setDisplay(int mask0){display.store(mask0&3,std::memory_order_relaxed);wake.notify_one();}
 bool needed()const{return display.load(std::memory_order_relaxed)!=0||status.load(std::memory_order_relaxed)==1;}
 // Call once per host block; the producer owns sequence and epoch.
 void skip(unsigned samples){sequence+=samples;}
 bool beginBlock(unsigned samples){if(!needed()){sequence+=samples;return false;}producerEpoch=request.load(std::memory_order_acquire);writeCursor=wr.load(std::memory_order_relaxed);writeLimit=rd.load(std::memory_order_acquire)+capacity;blockDrops=0;return true;}
 void pushBlockSample(Sample s){uint64_t seq=sequence++;if(writeCursor==writeLimit){++blockDrops;return;}queue[writeCursor++&mask]={s,seq,producerEpoch};}
 void endBlock(){wr.store(writeCursor,std::memory_order_release);if(blockDrops)drops.fetch_add(blockDrops,std::memory_order_relaxed);}
 void push(Sample s){if(beginBlock(1)){pushBlockSample(s);endBlock();}}
 unsigned generation()const{return published.load(std::memory_order_acquire);}unsigned dropped()const{return drops.load();}unsigned fftCount()const{return transforms.load();}
 bool get(Spectrum& a,Spectrum& b,Spectrum& c){std::unique_lock<std::mutex> g(lock,std::try_to_lock);if(!g.owns_lock())return false;a=pre;b=post;c=pre;return true;}
 void begin(Profile profile=Profile::automatic){std::lock_guard<std::mutex> g(lock);suggestions.clear();requestedProfile.store(int(profile));learnedMaterial={};learnedTone={};learnedProfile=Profile::automatic;progress=0;request.fetch_add(1,std::memory_order_release);status=1;wake.notify_one();}
 void cancel(){std::lock_guard<std::mutex> g(lock);status=0;progress=0;request.fetch_add(1,std::memory_order_release);suggestions.clear();}
 int state()const{return status.load();}int candidateCount()const{return candidatesNow.load();}float fraction()const{return progress.load();}
 bool take(std::vector<Peak>& result,bool* reliable=nullptr,MaterialResult* source=nullptr,Band* tone=nullptr,Profile* profile=nullptr){if(status.load()!=2)return false;std::lock_guard<std::mutex> g(lock);if(status.load()!=2)return false;result=suggestions;if(reliable)*reliable=converged;if(source)*source=converged?learnedMaterial:MaterialResult{};if(tone)*tone=converged?learnedTone:Band{};if(profile)*profile=converged?learnedProfile:Profile::automatic;status=0;return true;}
};
}
