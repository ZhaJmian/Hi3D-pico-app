#pragma once
#include <openxr/openxr.h>
#include <algorithm>
#include <cmath>
namespace Tabletop {
enum class Pick {None,Animal,Button,Handle};
struct PickResult{Pick kind;int priority;};
struct ReleasedLook{int id=-1;float away=0;void Place(int object){id=250+object;away=0;}
 bool Suppress(int seen,bool valid,float dt){if(id<0)return false;if(!valid||seen==id){away=0;return true;}
  away+=std::clamp(dt,0.f,.05f);if(away>=.22f)id=-1;return false;}};
// A held animal can be returned by releasing it above its visible home marker.
// Require a deliberate trip away first, so simply inspecting/turning an animal
// at its original position does not silently undo the user's placement.
struct ReturnDock {
 bool departed=false,near=false;
 void Reset(){departed=near=false;}
 static float Radius(float width,float depth){return std::clamp(std::max(width,depth)*.45f+.012f,.025f,.09f);}
 bool Update(XrVector3f offset,float radius){
  if(!std::isfinite(offset.x)||!std::isfinite(offset.y)||!std::isfinite(offset.z)||!std::isfinite(radius)||radius<=0){near=false;return false;}
  const float flat=std::hypot(offset.x,offset.z);
  if(flat>radius*1.7f||std::abs(offset.y)>.20f)departed=true;
  near=departed&&flat<=radius&&std::abs(offset.y)<=.12f;
  return near;
 }
 bool ShouldReturn(bool deliberate)const{return deliberate&&departed&&near;}
};
inline PickResult PickIntent(bool animalTouch,bool buttonTouch,bool handleTouch,float animal,float button,float handle,bool gazeHandle){
 if(buttonTouch)return {Pick::Button,4};if(handleTouch)return {Pick::Handle,4};if(animalTouch)return {Pick::Animal,4};
 if(button<=handle&&button<=animal&&std::isfinite(button))return {Pick::Button,2};
 if(handle<=animal&&std::isfinite(handle))return {Pick::Handle,2};if(std::isfinite(animal))return {Pick::Animal,2};
 return gazeHandle?PickResult{Pick::Handle,1}:PickResult{Pick::None,0};
}
struct GripClutch {
 bool armed=false,held=false;
 void Reset(){armed=held=false;}
 bool Update(bool valid,float value,bool alreadyCarrying=false){
  if(!valid||!std::isfinite(value)){Reset();return false;}
  if(value<.35f){armed=true;held=false;}
  else if(alreadyCarrying)held=true;
  else if(value>.65f&&armed)held=true;
  return held;
 }
};
inline bool Finite(XrVector3f v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
enum class CarrySample{Move,Freeze,Rebase,Place,Interrupted};
struct CarryStream{XrVector3f last{};float missing=0;
 void Begin(XrVector3f p){last=p;missing=0;}
 CarrySample Update(bool valid,bool held,XrVector3f p,float dt){if(!valid||!Finite(p)){missing+=std::clamp(dt,0.f,.08f);return missing>=.16f?CarrySample::Interrupted:CarrySample::Freeze;}if(!held)return CarrySample::Place;
  float x=p.x-last.x,y=p.y-last.y,z=p.z-last.z;bool gap=missing>0,far=x*x+y*y+z*z>.10f*.10f;Begin(p);return gap?(far?CarrySample::Interrupted:CarrySample::Rebase):CarrySample::Move;}};
inline XrVector3f NormalizeRay(XrVector3f v){float n=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);return n>.00001f?XrVector3f{v.x/n,v.y/n,v.z/n}:XrVector3f{0,0,-1};}
struct StableRay {
 XrVector3f origin{},direction{0,0,-1};bool initialized=false;float missing=10;
 bool Update(bool valid,XrVector3f o,XrVector3f d,float dt){
  dt=std::clamp(dt,0.f,.10f);valid=valid&&Finite(o)&&Finite(d)&&(d.x*d.x+d.y*d.y+d.z*d.z)>.01f;
  if(!valid){missing+=dt;return false;}
  d=NormalizeRay(d);float dot=direction.x*d.x+direction.y*d.y+direction.z*d.z;
  // Follow deliberate saccades immediately; smooth small sensor tremor.
  if(!initialized||missing>.30f||dot<.9781476f){origin=o;direction=d;}
  else {float a=1-std::exp(-dt/.045f),b=1-std::exp(-dt/.030f);origin={origin.x+(o.x-origin.x)*b,origin.y+(o.y-origin.y)*b,origin.z+(o.z-origin.z)*b};direction=NormalizeRay({direction.x+(d.x-direction.x)*a,direction.y+(d.y-direction.y)*a,direction.z+(d.z-direction.z)*a});}
  initialized=true;missing=0;return true;
 }
 bool RetainSource()const{return initialized&&missing<.30f;}
 void Reset(){initialized=false;missing=10;}
};
struct PinchRecognizer {
 bool armed=false,down=false;float closeTime=0,openTime=0,missing=0;
 bool Update(bool valid,float distance,float handWidth,float dt){
  dt=std::clamp(dt,0.f,.10f);
  if(!valid||!std::isfinite(distance)){missing+=dt;closeTime=openTime=0;if(missing>.18f){armed=down=false;}return false;}
  missing=0;float ratio=std::isfinite(handWidth)&&handWidth>.035f?std::clamp(handWidth/.065f,.8f,1.2f):1;
  float closed=.030f*ratio,opened=.043f*ratio;
  if(distance>=opened){openTime+=dt;closeTime=0;if(openTime>=.025f){armed=true;down=false;}return false;}
  openTime=0;
  if(distance<=closed){closeTime+=dt;if(armed&&!down&&closeTime>=.025f){down=true;closeTime=0;return true;}}
  else closeTime=0;
  return false;
 }
};
// A gaze-only confirm is committed on a short, stationary release. Losing the
// target, changing gaze source or moving the hand consumes this pinch safely.
struct GazeTap {
 int target=-1,source=-1;float elapsed=0;bool eligible=false;XrVector3f start{};
 bool Active()const{return target>=0;}
 void Clear(){target=-1;eligible=false;elapsed=0;}
 void Begin(int id,int inputSource,XrVector3f hand){target=id;source=inputSource;start=hand;elapsed=0;eligible=true;}
 bool Step(bool held,bool valid,int id,int inputSource,XrVector3f hand,float dt,float minimum=.035f){
  if(!Active())return false;
  const float x=hand.x-start.x,y=hand.y-start.y,z=hand.z-start.z;
  eligible=eligible&&valid&&id==target&&inputSource==source&&Finite(hand)&&x*x+y*y+z*z<.026f*.026f;
  if(held){elapsed+=dt;if(elapsed>.42f)eligible=false;return false;}
  const bool fire=eligible&&elapsed>=minimum;Clear();return fire;
 }
};
template<class H> inline H ConfirmTarget(const H& gaze,const H& hand){return gaze.id>=0?gaze:hand;}
}
