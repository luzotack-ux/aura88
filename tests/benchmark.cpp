// Build the same file against either version: -I path/to/Source -O3 -DNDEBUG
#include "Dsp.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <algorithm>
using namespace aura;
int main(){constexpr int total=48000*20;std::cout<<"scenario,median_ms_per_audio_second\n";for(int mode=0;mode<4;mode++){double times[5]{};volatile float sink=0;for(int trial=0;trial<5;trial++){Engine e;e.prepare(48000);std::array<Band,bands> b{};int count=mode==0?0:mode==1?3:mode==2?8:3;for(int k=0;k<count;k++)b[k]={float(300+600*k),-3.f,5.f,0,true,mode==3,mode==3,-32.f};auto start=std::chrono::steady_clock::now();for(int i=0;i<total;i++){if((i&127)==0)e.set(b);float x=float((i%97)-48)*.003f,v[2]={x,-x};e.tick(v,2,false,false);if((i&4095)==0)sink+=v[0];}times[trial]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/20;}std::sort(times,times+5);std::cout<<std::array<const char*,4>{"neutral","3 static bands","8 static bands","3 automatic dynamic bands"}[mode]<<','<<std::fixed<<std::setprecision(3)<<times[2]<<'\n';}}
