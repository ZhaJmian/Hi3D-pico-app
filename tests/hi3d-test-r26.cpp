#include "hi3d-TabletopState.h"
#include "hi3d-VoiceGuide.h"
#include "hi3d-AudioMixer.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace Tabletop;
int main(int argc,char** argv){
 assert(argc==3);
 {std::ofstream file(argv[1]);file<<"female\n";}assert(VoiceGuideSelection(argv[1])==2);
 {std::ofstream file(argv[1]);file<<"off\n";}assert(VoiceGuideSelection(argv[1])==0);
 {std::ofstream file(argv[1]);file<<"on\n";}assert(VoiceGuideSelection(argv[1])==1);
 State s;s.Go(Phase::Complete);s.assembled=true;
 assert(s.Apply(Act::ReenterOcean));
 assert(s.phase==Phase::Entering&&!s.assembled);
 State restored;assert(restored.Restore(s.Snapshot()));
 for(int i=0;i<310;++i)restored.Tick(1.f/72,true);
 assert(restored.phase==Phase::Explore&&!restored.assembled);
 assert(restored.Apply(Act::Return));
 for(int i=0;i<1450;++i)restored.Tick(1.f/72,true);
 assert(restored.assembled);
 auto load=[&](const std::string& path){std::ifstream in(std::filesystem::path(argv[2])/path,std::ios::binary);assert(in);return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)),{});};
 AudioMixer audio;assert(audio.Init(load)&&audio.InitGuide(load));audio.Pause(false);audio.Level(0);
 std::vector<float> male(48000*2),female(48000*2),empty(512*2);
 audio.SetGuideVoice(0);audio.Guide(int(GuideScene::Town));audio.Mix(male.data(),48000,48000);
 audio.Guide(-1);audio.Mix(empty.data(),512,48000);
 audio.SetGuideVoice(1);audio.Guide(int(GuideScene::Town));audio.Mix(female.data(),48000,48000);
 double difference=0;for(size_t i=0;i<male.size();++i)difference+=std::abs(male[i]-female[i]);assert(difference>100);
 std::cout<<"PASS: completed experience reenters ocean, survives save/restore and returns to a complete assembly.\n";
}
