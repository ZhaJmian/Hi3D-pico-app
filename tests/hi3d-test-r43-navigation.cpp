#include "hi3d-DualControls.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-Checkpoint.h"
#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace Tabletop;
static void focus(){
 assert(PanelPinchTarget(-1,10,11,false)==11);
 assert(PanelPinchTarget(-1,10,-1,false)==10);
 assert(PanelPinchTarget(-1,10,-1,true)==-1);
 assert(PanelPinchTarget(90,10,11,true)==90);
 for (float hz:{36,72,90}){
  PanelDwell d;float dt=1/hz;
  for(int i=0;i<int(hz*.5f);++i)assert(!d.Step(10,1,true,false,.90f,dt));
  float progress=d.Progress();assert(progress>.5f);
  for(int i=0;i<int(hz*.14f);++i)assert(!d.Step(-1,1,false,false,.90f,dt));
  assert(d.target==10&&d.Progress()==progress);
  assert(!d.Step(11,1,true,false,.90f,dt)&&d.target==10&&d.Progress()==progress);
  int count=0;
  for(int i=0;i<int(hz*.6f);++i)if(d.Step(10,1,true,false,.90f,dt)){++count;d.Commit();break;}
  assert(count==1);
  for(int i=0;i<int(hz*1.8f);++i)assert(!d.Step(12,1,true,true,1.25f,dt));
  for(int i=0;i<int(hz*.3f);++i)assert(!d.Step(-1,1,true,false,.90f,dt));
  for(int i=0;i<int(hz*1.6f);++i)assert(!d.Step(12,1,true,false,.9f,dt,true));
  assert(d.target==-1);
  for(int i=0;i<int(hz*.6f);++i)assert(!d.Step(12,1,true,false,.9f,dt));
  assert(!d.Step(12,0,true,false,.9f,dt)&&d.Progress()<.06f);
 }
}
static void routes(){
 State s;using D=Destination;
 assert(NextTravelAction(s,D::Ocean,false,false)==Act::Wake&&s.Apply(Act::Wake));
 assert(!NextTravelAction(s,D::Ocean,false,false));
 for(int i=0;i<449;++i)s.Tick(.01f,true);
 assert(s.phase==Phase::Awakening&&!NextTravelAction(s,D::Ocean,false,false));
 for(int i=0;i<4;++i)s.Tick(.01f,true);
 assert(s.phase==Phase::Entry&&NextTravelAction(s,D::Ocean,false,false)==Act::Enter);
 assert(!NextTravelAction(s,D::Ocean,false,true)&&s.Apply(Act::Enter));
 s.Go(Phase::Explore);s.elapsed=12;auto ocean=OceanVisit(s);
 assert(NextTravelAction(s,D::Stars,false,false)==Act::ExitOcean&&s.Apply(Act::ExitOcean));
 assert(!NextTravelAction(s,D::Stars,true,false));
 assert(NextTravelAction(s,D::Stars,false,false)==Act::WakeStars&&s.Apply(Act::WakeStars));
 s.Go(Phase::StellarExplore);assert(s.Apply(Act::StarCall,0));for(int i=0;i<180;++i)s.Tick(1.f/72,true);
 auto stars=StarsVisit(s);
 assert(NextTravelAction(s,D::Ocean,false,false)==Act::StarsReturn&&s.Apply(Act::StarsReturn));
 assert(!NextTravelAction(s,D::Ocean,false,false));
 s.Go(Phase::Entry);s.assembled=false;assert(NextTravelAction(s,D::Ocean,false,false)==Act::Enter);
 assert(ocean.phase==Phase::Explore&&ocean.elapsed==12&&stars.starsTriggered==1&&stars.starTime[0]>2.f);
 s.Go(Phase::Reality);s.aligned=true;assert(SceneTravelBlocked(s,false));s.aligned=false;assert(!SceneTravelBlocked(s,false));
 s.Go(Phase::Taken);assert(SceneTravelBlocked(s,false));
 // Save after returning to town; cached scene progress must survive a process restart.
 s=State{};s.Go(Phase::Entry);ResumeData save;save.state=s;save.visits={true,true,false,ocean,stars};
 auto payload=Journal::Payload(save);auto offset=payload.find("6902");assert(offset!=std::string::npos);ResumeData restored;
 assert(Journal::DecodeState(payload.substr(offset),restored)&&restored.visits.known&&restored.visits.townLit);
 assert(restored.visits.ocean->elapsed==12&&restored.visits.stars->starsTriggered==1&&restored.visits.stars->starTime[0]>2.f);
 assert(Journal::DecodeState(s.Snapshot(),restored));
 assert(!Journal::DecodeState(s.Snapshot()+"|12|-|-",restored));
}
static void layout(){
 const auto actions={Act::Place,Act::Guide,Act::Tools,Act::VoiceGuide,Act::MusicLevel,Act::EffectsLevel,Act::RetryLoad,Act::Wake,Act::Enter,Act::Return,Act::ExitApp,Act::RealityRetry,Act::WakeStars,Act::StarsEnter,Act::ViewMenu,Act::Recenter,Act::Pause,Act::Reset,Act::Confirm,Act::Cancel,Act::SceneMenu,Act::TownBack};
 const XrPosef panel{UiSafe::Yaw(.52f),{-.52f,1.2f,-.77f}};
 State s;
 for(int phase=0;phase<=int(Phase::StellarReturn);++phase)for(bool expanded:{false,true})for(bool level:{false,true})for(int ui=0;ui<6;++ui){
  s.Go(Phase(phase));s.paused=level;s.aligned=level;
  const bool view=ui==1,nav=ui==2,confirm=ui==3,desk=ui==4;
  const int guide=ui==5?1:-1;
  const UiContext ctx{s,confirm,view,true,false,true,true,false,nav,true};
  const bool large=expanded||ui!=0;
  std::vector<UiRect> shown;
  auto sample=[&](Act a,int i=-1){auto c=DualLayout(ctx,a,i,guide,desk,true,false,expanded);if(!c.visible)return;
   auto r=c.rect;
   for(auto prior:shown){if(Overlap(prior,r)){std::cerr<<phase<<' '<<expanded<<' '<<level<<' '<<ui<<' '<<int(a)<<" rect "<<r.x<<','<<r.y<<" overlaps "<<prior.x<<','<<prior.y<<'\n';assert(false);}}
   shown.push_back(r);
   assert(r.x>=0&&r.y>=0&&r.x+r.w<=800&&r.y+r.h<=800);
   if(!large)assert(r.x>=Hi3dDock::X&&r.x+r.w<=Hi3dDock::X+Hi3dDock::W&&r.y>=Hi3dDock::Y&&r.y+r.h<=Hi3dDock::Y+Hi3dDock::H);
   auto at=UiTargetCenter(r,panel);XrVector3f eye{0,1.55f,0},out{};float d=2.8f;
   assert(UiTargetHit(eye,NormalizeRay(UiSafe::Sub(at,eye)),r,panel,0,d,out));
  };
  for(auto a:actions)sample(a);
  for(int i=0;i<6;++i)sample(Act::ViewStep,i);
  for(int i=0;i<4;++i)sample(Act::StarCall,i);
  for(int i=0;i<3;++i){sample(Act::SceneSize,i);sample(Act::SceneDestination,i);}
  sample(Act::GuidePage,-1);sample(Act::GuidePage,1);
  if(ui!=0)assert(DualLayout(ctx,Act::Cancel,-1,guide,desk,true,false,expanded).visible);
  if(ui==0&&CurrentDestination(s)!=Destination::Town&&!SceneTravelBlocked(s,false))assert(DualLayout(ctx,Act::TownBack,-1,-1,false,true,false,expanded).visible);
 }
}
int main(){focus();routes();layout();std::cout<<"PASS input ownership, blink, adjacent targets, one-shot confirmation, repeatable scene routing, checkpoint and UI hit zones\n";}
