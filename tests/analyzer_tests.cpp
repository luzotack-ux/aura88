#include "../Source/Analyzer.h"
#include <iostream>
#include <cstdlib>
#include <random>
#include <memory>
using namespace aura;
void check(bool b,const char* s){if(!b){std::cerr<<"FAIL: "<<s<<'\n';std::exit(1);}}
int main(){for(double sr:{44100.,48000.,96000.,192000.}){auto a=std::make_unique<Analyzer>();a->start(sr);int size=fftSizeForRate(sr);for(int i=0;i<size*2;i++){float x=.5f*std::sin(2*pi*1234*i/sr);a->push({x,-x,x*.5f,-x*.5f});if(i%2048==2047)std::this_thread::sleep_for(std::chrono::milliseconds(8));}Spectrum pre{},post{},raw{};int ix=int(std::round(1234*size/sr));bool ok=false;for(int i=0;i<100;i++){if(a->get(pre,post,raw)&&pre[ix]>-12){ok=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}check(ok,"FFT produces frame");auto p=peakAt(pre,ix,sr);check(std::abs(p.hz-1234)<3,"frequency accuracy");check(std::abs(pre[ix]-post[ix]-6.0206)<.03,"pre/post scaling");check(std::abs(p.level+6.0206)<.4,"FFT amplitude calibration");a->stop();std::cout<<"PASS analyzer "<<sr<<" Hz FFT "<<size<<'\n';}
// Learn on a pure note: no false automatic cut; restart/cancel.
auto a=std::make_unique<Analyzer>();a->start(48000);a->begin();for(int i=0;i<48000*4;i++){float x=.4f*std::sin(2*pi*440*i/48000);a->push({x,x,x,x});if(i%1024==1023)std::this_thread::sleep_for(std::chrono::milliseconds(6));}std::vector<Peak> result;bool complete=false;for(int i=0;i<200;i++){if(a->take(result)){complete=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}check(complete&&result.empty(),"learn protects pure note");a->begin();a->cancel();check(a->state()==0,"cancel");a->stop();std::cout<<"PASS learn protection and cancel\n";
// Broadband signal with an injected non-harmonic narrow resonance; candidate must persist.
a->start(48000);a->begin();std::mt19937 rng(31);std::uniform_real_distribution<float> noise(-.12f,.12f);for(int i=0;i<48000*4;i++){float x=noise(rng)+.23f*std::sin(2*pi*3173*i/48000);a->push({x,x,x,x});if(i%1024==1023)std::this_thread::sleep_for(std::chrono::milliseconds(6));}complete=false;result.clear();for(int i=0;i<200;i++){if(a->take(result)){complete=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}bool found=false;for(auto p:result)if(std::abs(p.hz-3173)<30)found=true;check(complete&&found,"persistent resonance in broadband detected");a->stop();std::cout<<"PASS persistent broadband resonance\n";
}
