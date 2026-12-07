#include "hi3d-Marine.h"
#include "hi3d-DualControls.h"
#include "hi3d-InteractionTargets.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Tabletop;
int main(int argc,char** argv){
 assert(argc==2);std::ifstream file(argv[1],std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};Marine m(bytes);
 constexpr int whale=9;assert(m.Grab(whale));assert(!m.Grab(1));m.Carry({.29f,.24f,-.21f,0},{0,0,.707107f,.707107f});
 for(int k=0;k<80;++k)m.StepInteraction(.02f,true);
 m.Release(true);assert(m.IsPlaced(whale));auto p=m.displacement[whale];auto q=m.rotation[whale];
 for(int k=0;k<300;++k)m.StepInteraction(.02f,true);
 assert(m.displacement[whale]==p&&std::abs(m.rotation[whale][2]-q[2])<.0001f&&m.displacement[1]==V4{});
 m.Recall(whale);assert(!m.Grab(whale));for(int k=0;k<300;++k)m.StepInteraction(.02f,true);
 assert(!m.IsPlaced(whale)&&std::abs(m.displacement[whale][0])<.001f&&std::abs(m.rotation[whale][2])<.001f);
 assert(m.returnStage[whale]==0&&m.Grab(whale));m.Release();
 XrPosef animal{{0,0,0,1},{0,0,-1}};XrVector3f scale{1,1,1},point{};
 OceanMeta::Bounds bounds{0,0,0,.2f,.2f,.2f};float hit=2;
 assert(ModelBoundsSphereHit({0,0,0},{0,0,-1},animal,scale,bounds,0,hit,point)&&hit>.8f&&hit<1.f);
 assert(ModelBoundsContact({.11f,0,-1},animal,scale,bounds,{0,0,0,1},.018f));
 assert(!ModelBoundsContact({.14f,0,-1},animal,scale,bounds,{0,0,0,1},.018f));
 State state;EntryIntent entered;assert(state.Apply(Act::Wake));
 for(int i=0;i<200;++i)state.Tick(.02f,true);assert(state.phase==Phase::Awakening&&LighthouseProgress(state.elapsed)<1);
 for(int i=0;i<30;++i)state.Tick(.02f,true);assert(state.phase==Phase::Entry);
 entered.OnTransition(Phase::Awakening,Phase::Entry);assert(entered.pending<0);
 assert(state.Apply(Act::Enter));assert(VisibleScene(state,true).town==1&&VisibleScene(state,true).ocean==0);
 for(int i=0;i<20;++i)state.Tick(.02f,true);assert(VisibleScene(state,true).town==1);
 for(int i=0;i<130;++i)state.Tick(.02f,true);auto halfway=VisibleScene(state,true);assert(halfway.town>0&&halfway.town<1&&halfway.ocean>0&&halfway.ocean<1);
 for(int i=0;i<145;++i)state.Tick(.02f,true);assert(state.phase==Phase::Explore&&VisibleScene(state,true).ocean==1);
 assert(state.Apply(Act::Return));for(int i=0;i<2000;++i)state.Tick(.02f,true);assert(state.phase==Phase::Quiet&&state.ShowAssemblyFrame());
 State old=state;old.Go(Phase::Reality);State migrated;assert(migrated.Restore(old.Snapshot())&&migrated.phase==Phase::Quiet);
 assert(state.Apply(Act::WakeStars));assert(state.phase==Phase::StellarLoading);state.Go(Phase::StellarExplore);
 for(int i=0;i<4;++i)assert(state.Apply(Act::StarCall,i));for(int i=0;i<700;++i)state.Tick(.02f,true);
 assert(state.phase==Phase::StellarExplore&&state.starsFinished==15&&state.Apply(Act::StarCall,0));
 XrPosef panel{{0,0,0,1},{.5f,1.45f,-1.1f}};
 for(auto y:{Hi3dDock::HandleFullY,Hi3dDock::HandleCompactY}){
  UiRect r{Hi3dDock::HandleX,y,Hi3dDock::HandleW,Hi3dDock::HandleH};XrVector3f eye{0,1.6f,0},point{};
  auto target=UiTargetCenter(r,panel);float distance=3;assert(UiTargetHit(eye,NormalizeRay(UiSafe::Sub(target,eye)),r,panel,0,distance,point));
  float miss=3;auto outside=UiSafe::Add(target,{0,.10f,0});assert(!UiTargetHit(eye,NormalizeRay(UiSafe::Sub(outside,eye)),r,panel,0,miss,point));
 }
 std::cout<<"PASS: swept town stays open; free MR/no physical pickup; whale is placed, rotates and recalls independently; repeatable star responses; compact/expanded grip geometry.\n";
}
