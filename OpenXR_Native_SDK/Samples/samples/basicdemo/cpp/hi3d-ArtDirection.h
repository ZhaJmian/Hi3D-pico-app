#pragma once
#include "hi3d-TabletopState.h"
namespace Tabletop::Art {
enum class Surface : int { Town=1, Stars, Ocean, Beacon, DistantTown, DistantStars, DistantOcean };
inline float Mode(Surface surface){return static_cast<float>(surface);}
inline float LampIntensity(const State& state,bool townLit){return state.phase==Phase::Awakening?Ease(state.elapsed/LighthouseLeadSeconds):townLit?1.f:0.f;}
inline float Phrase(float elapsed,float start,float crest,float end){return Ease((elapsed-start)/(crest-start))*(1-Ease((elapsed-crest)/(end-crest)));}
struct Cues{float tide=0,starlight=0;};
inline constexpr float TideCrest=3.15f,StarsCrest=2.70f,HomecomingCrest=18.5f,ReturnCrest=.9f;
enum class Accent{None,Tide,Stars,Homecoming,ReturnToHarbour};
inline Accent AccentAt(const State& state,float before){
 if(state.phase==Phase::Entering&&before<TideCrest&&state.elapsed>=TideCrest)return Accent::Tide;
 if(state.phase==Phase::StellarEntering&&!state.starsReplay&&before<StarsCrest&&state.elapsed>=StarsCrest)return Accent::Stars;
 if(state.phase==Phase::Homecoming&&before<HomecomingCrest&&state.elapsed>=HomecomingCrest)return Accent::Homecoming;
 if(state.phase==Phase::StellarReturn&&before<ReturnCrest&&state.elapsed>=ReturnCrest)return Accent::ReturnToHarbour;
 return Accent::None;
}
inline Cues LightPhrase(const State& state){const float t=state.elapsed;switch(state.phase){
 case Phase::Entering:return {Phrase(t,1.30f,TideCrest,OceanEntrySeconds),0};
 case Phase::Homecoming:return {Phrase(t,15.6f,HomecomingCrest,HomecomingSeconds),0};
 case Phase::StellarEntering:return state.starsReplay?Cues{}:Cues{state.starsFromOcean?Phrase(t,.2f,1.15f,3.2f):0,Phrase(t,.85f,StarsCrest,4.2f)};
 case Phase::StellarReturn:return {0,Phrase(t,0,ReturnCrest,StellarReturnSeconds)};
 default:return {};
 }}
inline std::array<float,3> KeyColor(ScenePresence presence){const float weight=presence.town+presence.ocean+presence.stars;if(weight<.001f)return {1.29f,1.23f,1.15f};
 return {(1.29f*presence.town+1.10f*presence.ocean+1.24f*presence.stars)/weight,
         (1.23f*presence.town+1.31f*presence.ocean+1.26f*presence.stars)/weight,
         (1.15f*presence.town+1.43f*presence.ocean+1.38f*presence.stars)/weight};}
struct FocusLight {
 int shown=-1;float level=0;
 void Reset(){shown=-1;level=0;}
 void Step(int target,float amount,float dt){if(shown==target){level+=(amount-level)*(1-std::exp(-dt*8.f));return;}
  level*=std::exp(-dt*14.f);if(level<.032f){level=0;shown=target;}}
};
}
