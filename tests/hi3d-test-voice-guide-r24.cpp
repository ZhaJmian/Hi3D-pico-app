#include "hi3d-VoiceGuide.h"
#include "hi3d-AudioMixer.h"
#include "hi3d-DualControls.h"
#include <cassert>
#include <filesystem>
#include <iterator>
#include <iostream>
using namespace Tabletop;
int main(int argc, char** argv){
 assert(argc==3);
 VoiceGuide g;using G=GuideScene;
 auto wait=[&](G scene,bool ready){int last=VoiceGuide::NoChange;for(int i=0;i<20;++i){int cue=g.Update(scene,ready,.05f);if(cue!=VoiceGuide::NoChange){assert(last==VoiceGuide::NoChange);last=cue;}}return last;};
 const auto setting=std::filesystem::path(argv[2])/"hi3d-voice-guide-test.txt";
 assert(VoiceGuideEnabled(setting.string()));
 assert(wait(G::Town,false)==VoiceGuide::NoChange);
 assert(wait(G::Town,true)==0);
 assert(wait(G::Town,false)==VoiceGuide::NoChange);
 assert(wait(G::Town,true)==VoiceGuide::NoChange); // Focus recovery must not replay a guide.
 assert(wait(G::Ocean,true)==1);
 assert(wait(G::None,true)==VoiceGuide::NoChange);
 {std::ofstream f(setting);f<<"off\n";}
 g.enabled=VoiceGuideEnabled(setting.string());assert(!g.enabled);
 assert(wait(G::Town,true)==VoiceGuide::NoChange);
 {std::ofstream f(setting);f<<"on\n";}
 g.enabled=VoiceGuideEnabled(setting.string());assert(g.enabled);
 assert(wait(G::Town,true)==0);
 std::filesystem::remove(setting);
 State state;UiContext ui{state,false,false,true,false,true};
 auto button=DualLayout(ui,Act::VoiceGuide,-1,-1,false,true,false,true);
 assert(button.visible&&!Overlap(button.rect,DualLayout(ui,Act::Tools,-1,-1,false,true,false,true).rect));
 assert(!DualLayout(ui,Act::VoiceGuide,-1,-1,false,true,false,false).visible);
 assert(!DualLayout(ui,Act::VoiceGuide,-1,0,false,true,false,true).visible);
 assert(!DualLayout(ui,Act::VoiceGuide,-1,-1,true,true,false,true).visible);
 ui.view=true;assert(!DualLayout(ui,Act::VoiceGuide,-1,-1,false,true,false,true).visible);
 ui.view=false;ui.confirmation=true;assert(!DualLayout(ui,Act::VoiceGuide,-1,-1,false,true,false,true).visible);
 auto load=[&](const std::string& n){std::ifstream f(std::filesystem::path(argv[1])/n,std::ios::binary);assert(f);return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});};
 AudioMixer m,fx;assert(m.Init(load)&&fx.Init(load)&&m.InitGuide(load));m.Pause(false);fx.Pause(false);m.Level(0);fx.Level(0);
 auto difference=[](const auto& a,const auto& b){double error=0;for(size_t i=0;i<a.size();++i)error+=std::abs(a[i]-b[i]);return error;};
 std::vector<float> a(48000*2*2),b(a.size());
 m.Guide(0);m.Mix(a.data(),a.size()/2,48000);fx.Mix(b.data(),b.size()/2,48000);assert(difference(a,b)>100);
 m.Guide(-1);m.Mix(a.data(),a.size()/2,48000);fx.Mix(b.data(),b.size()/2,48000);assert(difference(a,b)==0);
 m.Guide(1);m.Mix(a.data(),a.size()/2,48000);fx.Mix(b.data(),b.size()/2,48000);assert(difference(a,b)>100);
 m.Play(2,.8f);m.Guide(-1);m.Mix(a.data(),a.size()/2,48000);assert(difference(a,b)>10); // Voice mute keeps effects.
 std::cout<<"Voice guide timing, focus, persistent mute, menu, packaged speech and isolated mute passed.\n";
}
