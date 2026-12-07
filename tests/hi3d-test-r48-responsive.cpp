#include "hi3d-ArtDirection.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-SceneInstrument.h"
#include "hi3d-TrackedInput.h"
#include "hi3d-VoiceGuide.h"
#include <cassert>
#include <iostream>

using namespace Tabletop;

static void Guides(){
 VoiceGuide guide;
 using G=GuideScene;
 const auto wait=[&](G context,bool ready=true,bool busy=false,bool ambient=true){
  int result=VoiceGuide::NoChange;
  for(int frame=0;frame<25;++frame){const int cue=guide.Update(context,ready,.04f,busy,ambient);if(cue>=0){assert(result<0);result=cue;}}
  return result;
 };
 assert(wait(G::Town)==int(G::Town));
 assert(wait(G::StellarSky,true,true)==VoiceGuide::NoChange);
 assert(wait(G::StellarExplore,true,true)==VoiceGuide::NoChange);
 assert(guide.Request(G::StellarExplore,G::StoryKang));
 assert(guide.Request(G::StellarExplore,G::StoryXu));
 assert(wait(G::StellarExplore,true,true)==VoiceGuide::NoChange);
 for(int frame=0;frame<7;++frame)assert(guide.Update(G::StellarExplore,true,.04f)==VoiceGuide::NoChange);
 assert(guide.Update(G::StellarExplore,true,.05f)==int(G::StoryXu));
 assert(wait(G::StellarExplore,false,true)==VoiceGuide::NoChange);
 assert(wait(G::StellarExplore,true,true)==VoiceGuide::NoChange);
 assert(wait(G::StellarExplore,true,false,false)==VoiceGuide::NoChange);
 assert(wait(G::StellarExplore)==int(G::StellarExplore));
 assert(guide.Request(G::StellarExplore,G::StarGrab,true));
 guide.Drop(G::StarGrab);
 assert(wait(G::StellarExplore)==VoiceGuide::NoChange);
 assert(guide.Request(G::StellarExplore,G::StarGrab,true));
 assert(wait(G::StellarExplore,true,false,false)==int(G::StarGrab));
 assert(wait(G::StellarReturn,true,true)==VoiceGuide::NoChange);
 assert(wait(G::ReturningTown,true,true)==VoiceGuide::NoChange);
 assert(wait(G::ReturningTown)==int(G::ReturningTown));
}

static void ArrivalsAndRecall(){
 for(const auto phase:{Phase::Entering,Phase::StellarSafe,Phase::StellarEntry,Phase::StellarLoading,Phase::StellarEntering}){
  State state;state.Go(phase);UiContext context{state,false,false,true,false,true};
  const auto back=Instrument::Layout(context,Act::TownBack,-1);assert(back.visible);
  assert(!Overlap(back.rect,Instrument::Layout(context,Act::Tools,-1).rect));
  assert(PanelPinchTarget(2,-1,-1,false)==2&&PanelPinchTarget(-1,-1,2,false)==2);
  PanelDwell dwell;const float dt=1.f/72;
  const float seconds=Instrument::DwellSeconds(false,Instrument::IsRoute(Act::TownBack),1);
  bool chosen=false;for(int frame=0;frame<80&&!chosen;++frame)chosen=dwell.Step(2,1,true,false,seconds,dt);
  assert(chosen&&state.Apply(phase==Phase::Entering?Act::ExitOcean:Act::StarsReturn));
 }
 for(int animal:{0,11,12,15}){
  ReleasedLook release;release.Place(animal);Attention attention;const int target=250+animal;
  const auto look=[&](int hit,bool valid=true,bool holding=false){
   const bool blocked=release.Suppress(hit,valid,.02f)&&hit==target;
   return attention.Update(blocked?-1:hit,1,.02f,holding,1.40f,valid);
  };
  for(int frame=0;frame<90;++frame)assert(!look(target));
  for(int frame=0;frame<8;++frame)assert(!look(-1,false));
  for(int frame=0;frame<8;++frame)assert(!look(-1));
  assert(!look(target));
  for(int frame=0;frame<14;++frame)assert(!look(-1));
  assert(release.id<0);
  for(int frame=0;frame<80;++frame)assert(!look(target,true,true));
  bool recalled=false;for(int frame=0;frame<80&&!recalled;++frame)recalled=look(target);
  assert(recalled);
  for(int frame=0;frame<80;++frame)assert(!look(target));
 }
}

static void SixRoutes(){
 using D=Destination;
 const Phase settled[]={Phase::Town,Phase::Explore,Phase::StellarExplore};
 for(const auto origin:{D::Town,D::Ocean,D::Stars})for(const auto target:{D::Town,D::Ocean,D::Stars}){
  if(origin==target)continue;
  State state;state.Go(settled[int(origin)]);SceneTrail history;
  const UiContext before{state,false,false,true,false,true};
  assert(Instrument::Layout(before,Act::SceneDestination,int(target)).visible);
  history.Begin(origin,target);
  for(int step=0;step<4&&CurrentDestination(state)!=target;++step){
   const auto from=CurrentDestination(state);const auto action=NextTravelAction(state,target,false,false);
   assert(action&&state.Apply(*action));
   if(*action==Act::Wake){
    assert(!NextTravelAction(state,target,false,false));
    for(int frame=0;frame<500&&state.phase==Phase::Awakening;++frame)state.Tick(.01f,true);
    assert(state.phase==Phase::Entry);
   }else if(*action==Act::StarsReturn){
    assert(!NextTravelAction(state,target,false,false));state.Go(Phase::Entry);
   }else if(*action==Act::ExitOcean){
    assert(!NextTravelAction(state,target,true,false));
   }
   history.Observe(from,CurrentDestination(state));
  }
  assert(CurrentDestination(state)==target&&history.Previous(target)==origin);
  state.Go(settled[int(target)]);
  const UiContext after{state,false,false,true,false,true,true,false,false,false,true};
  assert(Instrument::Layout(after,Act::SceneDestination,int(origin)).visible);
  assert(Instrument::Layout(after,Act::PreviousScene,-1).visible);
 }
}

static void MusicalCrests(){
 using Cue=Art::Accent;
 const auto check=[](Phase phase,float crest,Cue cue,bool stars){
  State state;state.Go(phase);state.elapsed=crest-.01f;
  assert(Art::AccentAt(state,state.elapsed-.02f)==Cue::None);
  state.elapsed=crest;const auto phrase=Art::LightPhrase(state);
  assert((stars?phrase.starlight:phrase.tide)>.999f);
  assert(Art::AccentAt(state,crest-.01f)==cue);
  assert(Art::AccentAt(state,crest)==Cue::None);
 };
 check(Phase::Entering,Art::TideCrest,Cue::Tide,false);
 check(Phase::Homecoming,Art::HomecomingCrest,Cue::Homecoming,false);
 check(Phase::StellarEntering,Art::StarsCrest,Cue::Stars,true);
 check(Phase::StellarReturn,Art::ReturnCrest,Cue::ReturnToHarbour,true);
}

int main(){Guides();ArrivalsAndRecall();SixRoutes();MusicalCrests();std::cout<<"R48: contextual guides, guarded animal recall, six routes, arrival back controls and light/audio crests passed.\n";}
