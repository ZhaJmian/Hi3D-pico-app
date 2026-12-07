#include "hi3d-PanelIntent.h"
#include "hi3d-DualControls.h"
#include "hi3d-InteractionOwnership.h"
#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
int main(){
 const XrPosef pose{UiSafe::Yaw(.51f),{-.52f,1.2f,-.77f}};
 State state;state.phase=Phase::Explore;UiContext ctx{state,false,false,true,false,true};
 for(bool expanded:{false,true}){
  auto control=DualLayout(ctx,Act::Return,-1,-1,false,true,false,expanded);assert(control.visible);
  auto r=control.rect;const auto at=UiTargetCenter(r,pose);const XrVector3f eye{0,1.55f,0};
  auto aim=NormalizeRay(UiSafe::Sub(at,eye));XrVector3f hit{};float depth=3;
  assert(UiTargetHit(eye,aim,r,pose,.010f,depth,hit)&&PanelEdge(r,hit,pose)<1e-8f);
  auto edge=UiSafe::Add(at,UiSafe::Rotate(pose.orientation,{r.w*.55f/1600+.008f,0,0}));
  aim=NormalizeRay(UiSafe::Sub(edge,eye));depth=3;
  assert(!UiTargetHit(eye,aim,r,pose,0,depth,hit));
  assert(UiTargetHit(eye,aim,r,pose,.010f,depth,hit)&&PanelEdge(r,hit,pose)>0);
 }
 assert(PanelPinchTarget(-1,11,-1,false)==11);
 assert(PanelPinchTarget(-1,11,93,false)==11);
 assert(PanelPinchTarget(-1,-1,11,false)==11);
 assert(PanelPinchTarget(90,11,-1,true)==90);
 assert(PanelPinchTarget(-1,11,-1,true)==-1);
 for(float hz:{36,72,90}){
  PanelDwell d;const float dt=1/hz;int count=0;float validTime=0;
  for(int n=0;n<hz*2;++n){const bool blink=n>=8&&n<12;if(!blink)validTime+=dt;
   if(d.Step(11,1,!blink,true,.65f,dt)){assert(count==0&&validTime>=.65f-1e-5f&&validTime<.65f+dt+1e-4f);++count;d.Commit();}}
  assert(count==1&&d.latched);
  for(int n=0;n<hz*2;++n)assert(!d.Step(12,0,true,true,.90f,dt)); // replacement under the old gaze
  for(int n=0;n<hz/3;++n)assert(!d.Step(-1,0,true,false,.90f,dt));
  assert(!d.latched);
  for(int n=0;n<int(hz*.55f);++n)assert(!d.Step(12,1,true,false,.90f,dt));
  d.Step(12,0,true,false,.90f,dt);assert(d.Progress()<.1f); // source changes cannot inherit dwell
  InteractionOwnership owner;owner.Transfer(InteractionOwnership::Bit(0),-1);
  assert(!owner.Accept(0,true,true)&&!owner.Accept(0,true,false)&&owner.Accept(0,true,true));
 }
 assert(state.Apply(Act::Return)&&state.phase==Phase::Homecoming);
 assert(!state.Apply(Act::Return));
 std::cout<<"PASS panel hit zones, three pinch paths, blink, fresh look, source changes, exclusive handover, return transition\n";
}
