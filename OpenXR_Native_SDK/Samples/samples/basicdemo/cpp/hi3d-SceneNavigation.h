#pragma once
#include "hi3d-TabletopState.h"
#include <optional>
namespace Tabletop {
enum class Destination { Town, Ocean, Stars };
inline Destination CurrentDestination(Phase p){
 if(p>=Phase::StellarSafe&&p<Phase::StellarReturn)return Destination::Stars;
 return p>=Phase::Entering&&p<=Phase::Outro?Destination::Ocean:Destination::Town;
}
inline Destination CurrentDestination(const State& s){return CurrentDestination(s.phase);}
struct SceneTrail {
 std::optional<Destination> previous,origin,target;
 void Begin(Destination from,Destination to){origin=from;target=to;}
 void Observe(Destination from,Destination to){
  if(from==to)return;
  if(target){if(to!=*target)return;previous=origin;origin.reset();target.reset();}
  else previous=from;
 }
 void Cancel(Destination here){if(origin&&*origin!=here)previous=origin;origin.reset();target.reset();}
 std::optional<Destination> Previous(Destination here)const{return previous&&*previous!=here?previous:std::nullopt;}
};
inline bool SceneTravelBlocked(const State& s,bool returning){
 return returning||s.phase==Phase::StellarReturn||s.phase==Phase::Taken||s.phase==Phase::Closing||(s.phase==Phase::Reality&&s.aligned);
}
inline std::optional<Act> NextTravelAction(const State& state,Destination next,bool returning,bool pendingEntry){
 if(state.paused||SceneTravelBlocked(state,returning))return {};
 const auto here=CurrentDestination(state);if(here==next)return {};
 if(here!=Destination::Town)return here==Destination::Ocean?Act::ExitOcean:Act::StarsReturn;
 if(state.phase==Phase::Awakening||pendingEntry)return {};
 if(next==Destination::Stars)return Act::WakeStars;
 if(state.phase==Phase::Town)return Act::Wake;
 if(state.phase==Phase::Entry)return Act::Enter;
 if(state.phase==Phase::Complete)return Act::ReenterOcean;
 return {};
}
struct VisitProgress {bool known=false,townLit=false,physicalDone=false;std::optional<State> ocean,stars;};
inline State OceanVisit(State s){
 if(s.phase==Phase::Entering)s.Go(Phase::Explore);
 if(s.phase>=Phase::Keyreturn)s.Go(Phase::Quiet);
 s.paused=s.aligned=s.real=false;
 return s;
}
inline State StarsVisit(State s){
 if(s.phase<Phase::StellarExplore)s.Go(Phase::StellarExplore);
 s.starsFromOcean=s.starsReplay=s.paused=s.aligned=s.real=false;
 return s;
}
}
