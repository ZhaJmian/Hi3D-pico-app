#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-InteractionTargets.h"
#include "../OpenXR_Native_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/conformance/framework/pbr/GlslBuffers.h"
#include <cassert>
#include <iostream>
#include <cstddef>
using namespace Tabletop;
void tick(State& s,float seconds){for(int k=0;k<int(std::ceil(seconds/.02f));k++)s.Tick(.02f,true);}
int main(){
 static_assert(offsetof(Pbr::Glsl::ModelConstantBuffer,LampCenter)==112);
 static_assert(offsetof(Pbr::Glsl::ModelConstantBuffer,LampShape)==128);
 static_assert(sizeof(Pbr::Glsl::ModelConstantBuffer)==144);
 auto b=LighthouseBody();int rays=0;
 for(float yaw:{-2.f,-.8f,0.f,1.2f,3.f})for(float scale:{.6f,.98f,1.5f})for(int band=0;band<11;band++){
  XrPosef pose{{0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)},{.2f,.9f,-1.1f}};XrVector3f s{scale,scale,scale};
  auto local=XrVector3f{b.cx,b.cy-b.sy*.45f+b.sy*.09f*band,b.cz};auto point=UiSafe::Add(pose.position,UiSafe::Rotate(pose.orientation,{local.x*scale,local.y*scale,local.z*scale}));auto origin=UiSafe::Add(point,UiSafe::Rotate(pose.orientation,{0,.02f,.8f}));auto direction=NormalizeRay(UiSafe::Sub(point,origin));float distance=100;XrVector3f hit{};
  assert(ModelBoundsTargetHit(origin,direction,pose,s,b,0,distance,hit));assert(distance>0&&distance<1);rays++;
 }
 State state;std::array<bool,8> ready{};ready[0]=true;Attention gaze;EntryIntent pending;int wakes=0,enters=0;
 for(int frame=0;frame<900;frame++){
  int id=LighthouseActive(state.phase)?100:-1;
  if(gaze.Update(id,1,.02f)){
   auto act=LighthouseAction(state.phase);
   if(act==Act::Wake){assert(state.Apply(act));wakes++;}
   if(act==Act::Enter){if(pending.Select(act,state.phase,ready)){pending.Cancel();assert(state.Apply(act));enters++;}}
  }
  if(frame==300)ready[1]=true;
  if(pending.Ready(state.phase,ready)){pending.Cancel();assert(state.Apply(Act::Enter));enters++;}
  state.Tick(PhaseResourcesReady(state.phase,ready)?.02f:0,true);
 }
 assert(wakes==1&&enters==1&&state.phase==Phase::Explore);
 State reopened;State before;assert(reopened.Restore(before.Snapshot())&&!reopened.paused);before.Go(Phase::Entry);assert(reopened.Restore(before.Snapshot())&&!reopened.paused);
 PinchRecognizer pinch;assert(!pinch.Update(true,.06f,.065f,.04f));assert(pinch.Update(true,.02f,.065f,.04f));
 struct H{int id;Act action;};auto target=ConfirmTarget(H{100,Act::Enter},H{-1,Act::Wake});assert(target.id==100&&target.action==Act::Enter);
 std::cout<<"PASS "<<rays<<" whole-tower gaze rays over height/rotation/scale; continuous gaze lights once and enters once after streamed model readiness; idle reopen accepts interaction; gaze+pinch target preserved; native GLSL std140 lamp layout matched\n";
}
