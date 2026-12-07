#pragma once
#include "hi3d-TabletopState.h"
namespace Tabletop {
// One fire per fresh pinch. A lost track, new state, early motion or an occupied ray cancels the candidate.
struct SceneHold {bool armed=false;float age=0;
 void Clear(){armed=false;age=0;}
 bool Step(bool valid,bool pressed,bool held,bool empty,bool steady,float dt,float limit){
  if(!valid||!held||!empty||!steady||!std::isfinite(dt)||dt<0||dt>.15f){Clear();return false;}
  if(pressed){armed=true;age=0;}if(!armed)return false;
  age+=dt;if(age<limit)return false;Clear();return true;
 }
};
struct PickupTap {
 bool active=false;float seconds=0;
 void Clear(){active=false;seconds=0;}
 bool Step(bool eligible,bool fresh,bool held,float dt){
  if(!eligible||!(dt>0&&dt<=.1f)){Clear();return false;}
  if(fresh&&held){active=true;seconds=0;}
  if(!active)return false;
  if(!held){bool ok=seconds>=.035f&&seconds<=.5f;Clear();return ok;}
  seconds+=dt;if(seconds>.5f)Clear();return false;
 }
};
inline bool CanPickUp(const State& s,bool live,bool sceneActive){return sceneActive&&live&&s.real&&!s.paused&&s.phase==Phase::Reality&&s.assembled&&s.aligned;}
inline int SceneForward(const State& s,bool modal,bool tool,bool failed,bool mr){
 if(modal)return int(Act::Confirm);if(tool)return int(Act::Cancel);if(s.paused)return int(Act::Pause);if(failed)return int(Act::RetryLoad);
 switch(s.phase){case Phase::Explore:return int(Act::Return);case Phase::Quiet:return int(Act::WakeStars);
 case Phase::Reality:return int(!mr?Act::RealityRetry:s.aligned?Act::Take:Act::Align);
 case Phase::Taken:return int(Act::Continue);case Phase::StellarSafe:return int(Act::StarsLoad);
 case Phase::StellarEntry:return int(Act::StarsEnter);case Phase::StellarFinale:return int(Act::StarsReturn);default:return -1;}
}
inline Act SceneBack(const State& s,bool modal,bool tool){if(modal||tool)return Act::Cancel;if(s.phase==Phase::Reality&&s.aligned&&!s.paused)return Act::RealityBack;if(s.IsOcean())return Act::ExitOcean;if(s.phase>=Phase::StellarSafe)return Act::StarsReturn;return Act::ExitApp;}
}
