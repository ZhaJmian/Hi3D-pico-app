#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include "hi3d-AudioMixer.h"
#include "hi3d-InteractionTargets.h"
#include "hi3d-RoomScenery.h"
using namespace Tabletop;
static void near(float a,float b){assert(std::abs(a-b)<.0001f);}
int main(int argc,char** argv){
 assert(argc==2);const std::filesystem::path assets=argv[1];
 auto read=[&](const std::string& name){std::ifstream f(assets/name.substr(6),std::ios::binary);assert(f);return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});};
 int loops=0,frames=0;
 for(auto stem:{"harbour","trench","court"}){
  Wave wave(read(std::string("ocean/hi3d-score-")+stem+".wav"));
  assert(wave.rate==24000&&wave.channels==2);
  if(!loops++)frames=int(wave.samples.size()/2);
  assert(frames>240000&&wave.samples.size()==size_t(frames)*2);
  for(int c=0;c<2;++c)assert(std::abs(wave.samples[c]-wave.samples[wave.samples.size()-2+c])<.012f);
 }
 AudioMixer audio;assert(audio.Init(read)&&audio.InitGuide(read));audio.Pause(false);audio.Level(.9f);
 float out[960]{},prior=0,maxEdge=0;double energy=0;
 auto block=[&](){audio.Mix(out,480,48000);energy=0;for(float x:out){assert(std::isfinite(x)&&std::abs(x)<1);energy+=std::abs(x);}return energy;};
 audio.MixSettings({2,0});for(int i=0;i<100;++i)block();assert(energy>1);
 for(int i=0;i<200;++i){const float p=Ease(float(i)/199);audio.SceneScore(1-p,p,0);block();maxEdge=std::max(maxEdge,std::abs(out[0]-prior));prior=out[958];}
 assert(maxEdge<.08f&&energy>1);
 audio.MixSettings({0,0});for(int i=0;i<108;++i)block();assert(energy<.03);
 audio.Play(1,.65f);for(int i=0;i<20;++i){block();assert(energy<.03);}
 audio.MixSettings({0,2});for(int i=0;i<32;++i)block();assert(energy>1);
 audio.MixSettings({0,0});for(int i=0;i<100;++i)block();assert(energy<.03);
 audio.Guide(int(GuideScene::Town));assert(audio.GuideBusy());double speech=0;
 for(int i=0;i<100;++i){if(i==30)audio.MixSettings({1,2});if(i==60)audio.MixSettings({0,0});speech+=block();assert(audio.GuideBusy());}
 assert(speech>100);
 audio.Pause(true);const float last=out[958];block();assert(std::abs(out[0]-last)<.09f);
 for(int i=0;i<1600;++i)block();assert(energy==0&&audio.GuideBusy());
 audio.Pause(false);block();assert(std::abs(out[0])<.01f&&audio.GuideBusy());
 speech=0;for(int i=0;i<60;++i)speech+=block();assert(speech>50&&audio.GuideBusy());
 State state;assert(state.Apply(Act::Wake));
 for(int i=0;i<100;++i){assert(!state.Apply(Act::Enter));state.Tick(.04f,true);}
 assert(state.phase==Phase::Awakening&&LighthouseProgress(state.elapsed)<1);
 for(int i=0;i<20&&state.phase==Phase::Awakening;++i)state.Tick(.04f,true);
 assert(state.phase==Phase::Entry&&state.Apply(Act::Enter));
 near(LighthouseBeam(0),0);near(LighthouseBeam(LighthouseLeadSeconds),1);
 near(LighthouseBeam(LighthouseLeadSeconds+LighthouseTurnSeconds),1);near(LighthouseBeam(LighthouseTotalSeconds),0);
 auto beginning=VisibleScene(state,true);near(beginning.town,1);near(beginning.ocean,0);
 state.elapsed=3.f;const auto middle=VisibleScene(state,true);assert(middle.town>0&&middle.town<1&&middle.ocean>0&&middle.ocean<1);
 OceanRetreat retreat;retreat.Begin(middle,true);assert(retreat.Active()&&retreat.frame);
 auto showing=retreat.Apply({});near(showing.ocean,middle.ocean);near(showing.town,middle.town);
 for(int i=0;i<100;++i){const auto was=showing;retreat.Advance(.025f);showing=retreat.Apply({});assert(showing.ocean<=was.ocean&&showing.town>=was.town);}
 assert(!retreat.Active());near(showing.town,1);near(showing.ocean,0);
 State halfway;halfway.starsFromOcean=true;halfway.Go(Phase::StellarEntering);halfway.elapsed=1.9f;
 const auto partial=VisibleScene(halfway,true);assert(partial.ocean>0&&partial.stars>0&&halfway.Apply(Act::StarsReturn));
 auto returnStart=HarbourTransfer(partial,0,StellarReturnSeconds);
 near(returnStart.town,partial.town);near(returnStart.ocean,partial.ocean);near(returnStart.stars,partial.stars);
 auto returnEnd=HarbourTransfer(partial,StellarReturnSeconds,StellarReturnSeconds);
 near(returnEnd.town,1);near(returnEnd.ocean,0);near(returnEnd.stars,0);
 halfway.assembled=true;State restored;assert(restored.Restore(halfway.Snapshot())&&restored.phase==Phase::Complete);
 near(VisibleScene(restored,true).town,1);near(VisibleScene(restored,true).stars,0);
 RoomScenery room;room.EnsurePlacement({.3f,.8f,-1.2f},.3f);const auto anchor=room.Pose({.5f,.1f,-2.f});
 room.EnsurePlacement({-1.f,1.4f,-4.f},2.f);const auto anchored=room.Pose({.5f,.1f,-2.f});near(anchor.position.x,anchored.position.x);near(anchor.position.z,anchored.position.z);
 const auto pair=PairDelta({XrVector3f{-.2f,1.f,-1.f},{.2f,1.f,-1.f}},{XrVector3f{.1f,1.025f,-.7f},{.5f,1.025f,-.7f}});
 near(pair.rotation,0);near(pair.vertical,.025f);
 std::cout<<"PASS: sweep/departure, fade to town, fixed room reference, pair gestures, 3 synced score loops, layer mute and continuous speech\n";
}
