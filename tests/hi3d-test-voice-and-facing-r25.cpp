#include "hi3d-VoiceGuide.h"
#include "hi3d-AudioMixer.h"
#include "hi3d-StarFacing.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <filesystem>
using namespace Tabletop;
int main(int argc,char** argv){
 assert(argc==2);
 assert(GuideClipCount==21);
 VoiceGuide voice;
 assert(voice.Update(GuideScene::StellarExplore,true,.05f)==VoiceGuide::NoChange);
 int cue=VoiceGuide::NoChange;
 for(int n=0;n<12;++n){auto got=voice.Update(GuideScene::StellarExplore,true,.05f);if(got>=0)cue=got;}
 assert(cue==int(GuideScene::StellarExplore)); // A saved late-game phase gets its own narration.
 assert(voice.Update(GuideScene::StellarExplore,false,.05f)==VoiceGuide::NoChange);
 for(int n=0;n<20;++n)assert(voice.Update(GuideScene::StellarExplore,true,.05f)==VoiceGuide::NoChange);
 assert(voice.Update(GuideScene::Ocean,true,.05f)==VoiceGuide::NoChange);
 assert(voice.Event(GuideScene::OceanCrab)==int(GuideScene::OceanCrab));
 for(int n=0;n<20;++n)assert(voice.Update(GuideScene::Ocean,true,.05f)==VoiceGuide::NoChange);
 voice.enabled=false;assert(voice.Update(GuideScene::Ocean,true,.05f)==VoiceGuide::NoChange);
 assert(!voice.Request(GuideScene::Ocean,GuideScene::OceanJelly));
 assert(std::abs(StarFacingYaw(0,0,1,1))<.0001f);
 assert(std::abs(StarFacingYaw(0,1,0,1)-1.5707963f)<.0001f);
 assert(std::abs(StarFacingYaw(0,-1,0,1)+1.5707963f)<.0001f);
 assert(std::abs(StarFacingYaw(3.0f,0,-1,0)-3.0f)<.0001f);
 assert(std::abs(std::remainder(StarFacingYaw(3.0f,0,-1,1)-3.14159265f,6.2831853f))<.0001f);
 auto load=[&](const std::string& name){std::ifstream f(std::filesystem::path(argv[1])/name,std::ios::binary);assert(f);return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});};
 AudioMixer m;assert(m.Init(load));assert(m.InitGuide(load));m.Pause(false);m.Level(0);
 std::vector<float> buffer(48000*2);m.Guide(int(GuideScene::StellarFinale));m.Mix(buffer.data(),48000,48000);
 double sound=0;for(float sample:buffer)sound+=std::abs(sample);assert(sound>100);
 m.Guide(-1);m.Mix(buffer.data(),48000,48000);
 std::cout<<"Saved-phase narration, event priority, mute, all audio assets and tabletop-only facing passed.\n";
}
