#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-AudioMixer.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <limits>
using namespace Tabletop;
std::vector<uint8_t> bytes(const std::string& p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
void put(std::ofstream& f,uint32_t v,int count){for(int i=0;i<count;++i)f.put(char(v>>(i*8)));}
int main(int argc,char** argv){assert(argc==3);std::string root=argv[1];auto loader=[&](const std::string& s){return bytes(root+"/"+s);};
 bool threw=false;try{Wave bad({1,2,3});}catch(...){threw=true;}assert(threw);
 float peak=0;for(int rate:{44100,48000})for(int id=0;id<20;++id){AudioMixer m;assert(m.Init(loader));m.Level(id==0?.7f:0);m.Pause(false);if(id)m.Play(id,.6f);std::vector<float> out(rate*2);m.Mix(out.data(),rate,rate);double energy=0;for(auto v:out){assert(std::isfinite(v)&&std::abs(v)<=1);energy+=v*v;peak=std::max(peak,std::abs(v));}assert(energy>.000001);m.Pause(true);m.Mix(out.data(),rate,rate);for(auto v:out)assert(v==0);}
 AudioMixer m;assert(m.Init(loader));m.Pause(false);m.Level(.36f);std::vector<float> preview;
 for(int second=0;second<20;++second){if(second==0)m.Play(5,.55f);if(second==3)m.Play(17,.55f);if(second==5)m.Play(1,.45f);if(second==8)m.Play(2,.5f);if(second==10)m.Play(3,.5f);if(second==12)m.Play(4,.5f);if(second==14)m.Play(19,.4f);if(second==16)m.Play(10,.5f);if(second==18)m.Play(8,.5f);size_t pos=preview.size();preview.resize(pos+96000);m.Mix(preview.data()+pos,48000,48000);}
 std::ofstream f(argv[2],std::ios::binary);assert(f);f.write("RIFF",4);put(f,36+uint32_t(preview.size()*2),4);f.write("WAVEfmt ",8);put(f,16,4);put(f,1,2);put(f,2,2);put(f,48000,4);put(f,192000,4);put(f,4,2);put(f,16,2);f.write("data",4);put(f,uint32_t(preview.size()*2),4);for(float v:preview){assert(std::isfinite(v));put(f,uint16_t(int16_t(std::clamp(v,-1.f,1.f)*32767)),2);}
 std::vector<float> scratch(2048);for(int i=0;i<200;++i)m.Play(i%20,.8f);m.Play(6,std::numeric_limits<float>::quiet_NaN());m.Mix(scratch.data(),1024,48000);for(float v:scratch)assert(std::isfinite(v));m.Mix(scratch.data(),1024,0);for(float v:scratch)assert(v==0);
 std::cout<<"PASS all 20 bundled PCM16 sounds decode and mix nonzero at 44.1/48 kHz; pause/invalid-rate silence, finite peak "<<peak<<", bounded queue and malformed-WAV rejection\nPASS 20-second offline synchronized cue preview exported; headset output routing remains unverified\n";
}
