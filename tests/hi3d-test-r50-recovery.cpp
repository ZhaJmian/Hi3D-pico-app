#include "hi3d-ArtDirection.h"
#include "hi3d-LoadPlan.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-SceneInstrument.h"
#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
static void routeRecovery(){
 State s;s.Go(Phase::Entry);EntryIntent entry;SceneTrail trail;
 trail.Begin(Destination::Town,Destination::Ocean);
 std::array<bool,8> ready{},failed{};ready[0]=true;failed[1]=true;
 assert(RecoveryAsset(s,failed,0)==-1);
 assert(!entry.Select(Act::Enter,s.phase,ready));
 auto queued=QueuedAssets(-1,entry.pending);
 assert(queued==QueuedAssets(int(Destination::Ocean),-1)&&queued==(TownAsset|OceanAsset));
 assert(PhaseResourcesReady(s.phase,ready)&&RecoveryAsset(s,failed,queued)==1);
 assert(NextSceneAsset(s.phase,false,false,-1,ready,failed,false,queued)==-1);
 UiContext ctx{s,false,false,false,true,false,true,false,false,true,false};
 for(bool expanded:{false,true}){
  auto get=[&](Act act){return expanded?DualLayout(ctx,act,-1,-1,false,true,false,true):Instrument::Layout(ctx,act,-1);};
  auto retry=get(Act::RetryLoad);auto stop=get(Act::Cancel);
  assert(retry.visible&&stop.visible&&!get(Act::Enter).visible&&!Overlap(retry.rect,stop.rect));
  s.paused=true;auto resume=get(Act::Pause);
  assert(resume.visible&&stop.visible&&!get(Act::RetryLoad).visible&&!Overlap(resume.rect,stop.rect));
  assert(!NextTravelAction(s,Destination::Ocean,false,false));s.paused=false;
 }
 const int slot=RecoveryAsset(s,failed,queued);failed[slot]=false;
 assert(NextSceneAsset(s.phase,false,false,slot,ready,failed,false,queued)==1&&!entry.Ready(s.phase,ready));
 ready[1]=true;assert(entry.Ready(s.phase,ready));
 const auto selected=Act(entry.pending);entry.Cancel();assert(s.Apply(selected));
 assert(s.phase==Phase::Entering&&!entry.Ready(s.phase,ready));
 trail.Observe(Destination::Town,CurrentDestination(s));assert(trail.Previous(Destination::Ocean)==Destination::Town);
 s.Go(Phase::Entry);ready[1]=false;failed[1]=true;assert(!entry.Select(Act::Enter,s.phase,ready));
 entry.Cancel();trail.Cancel(Destination::Town);assert(RecoveryAsset(s,failed,QueuedAssets(-1,entry.pending))==-1&&!entry.Ready(s.phase,ready));
 ready[0]=false;failed[0]=true;assert(RecoveryAsset(s,failed,queued)==0);
}
static void dragRecovery(){
 CarryStream drag;DockDrag dock;GripClutch grip;using C=CarrySample;
 XrPosef panel{{0,0,0,1},{.5f,0,-1.f}};
 assert(!grip.Update(true,.8f)&&!grip.Update(true,0)&&grip.Update(true,.8f));
 drag.Begin({.2f,0,-.4f});dock.Begin(panel,{.2f,0,-.4f},true);
 assert(!grip.Update(false,0,true));
 assert(drag.Update(false,false,{},.05f)==C::Freeze);
 assert(drag.Update(false,false,{},.05f)==C::Freeze);
 assert(grip.Update(true,.47f,true));
 auto resumed=XrVector3f{.24f,0,-.4f};assert(drag.Update(true,true,resumed,.02f)==C::Rebase);
 panel.position.x=.6f;dock.Rebase(panel,resumed);assert(dock.initial.position.x==.6f&&dock.handStart.x==resumed.x&&dock.gain==2.25f);
 assert(drag.Update(true,true,{.25f,0,-.4f},.02f)==C::Move);
 assert(!grip.Update(true,.15f,true)&&drag.Update(true,false,resumed,.02f)==C::Place);
 drag.Begin(resumed);assert(drag.Update(false,false,{},.06f)==C::Freeze);
 assert(drag.Update(true,true,{.55f,0,-.4f},.02f)==C::Interrupted);
 drag.Begin(resumed);assert(drag.Update(false,false,{},.08f)==C::Freeze);
 assert(drag.Update(false,false,{},.08f)==C::Interrupted);
}
static void dwellAndLight(){
 PanelDwell panel;Attention scene;
 for(int i=0;i<4;++i){panel.Step(5,1,true,false,.8f,.05f);scene.Update(10,1,.05f);}
 assert(GazePinchReady(panel,5,1,true)&&scene.elapsed>0);
 SeparateDwell(panel,scene,false,false,false);panel.Step(-1,1,false,false,.8f,.05f);
 assert(panel.target==5&&!GazePinchReady(panel,5,1,true));
 panel.Step(5,1,true,false,.8f,.05f);assert(GazePinchReady(panel,5,1,true));
 SeparateDwell(panel,scene,true,false,true);assert(panel.target<0&&!GazePinchReady(panel,5,1,true));
 SeparateDwell(panel,scene,true,true,false);assert(scene.target<0&&scene.elapsed==0);
 State s;s.Go(Phase::Awakening);s.elapsed=LighthouseLeadSeconds*.5f;assert(Art::LampIntensity(s,false)>0&&Art::LampIntensity(s,false)<1);
 s.Go(Phase::StellarReturn);assert(Art::LampIntensity(s,false)==0&&Art::LampIntensity(s,true)==1);
 s.Go(Phase::Entry);assert(Art::LampIntensity(s,true)==1);
}
int main(){routeRecovery();dragRecovery();dwellAndLight();std::cout<<"Route recovery, pause/cancel, drag recovery, fixation and lighthouse OK\n";}
