#include "../Source/ReleaseNotes.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
#include <fstream>
#include <string>
#include <stdexcept>
using namespace aura::release;
int main(){ namespace fs=std::filesystem;auto root=fs::temp_directory_path()/("aura-release-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 auto check=[](bool b){if(!b)throw std::runtime_error("release claim failed");};
 try{check(claim(root,"0.6.0")==Claim::first);check(claim(root,"0.6.0")==Claim::seen);check(claim(root)==Claim::first);check(claim(root)==Claim::seen);check(claim(root,"../x")==Claim::unavailable);std::atomic<int> first{0},seen{0};std::vector<std::thread> threads;for(int i=0;i<8;i++)threads.emplace_back([&]{auto c=claim(root,"9.9.9");if(c==Claim::first)++first;if(c==Claim::seen)++seen;});for(auto& t:threads)t.join();check(first==1&&seen==7);auto bad=root/"file";std::ofstream(bad)<<"x";check(claim(bad)==Claim::unavailable);fs::remove_all(root);std::cout<<"PASS first open, repeat, new version, concurrent claims, invalid path, unavailable storage\n";}catch(...){fs::remove_all(root);return 1;}}
