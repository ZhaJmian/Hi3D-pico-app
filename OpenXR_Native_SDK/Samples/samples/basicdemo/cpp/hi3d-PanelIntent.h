#pragma once
#include "hi3d-InteractionTargets.h"
namespace Tabletop {
// Measurements are in metres on the actual, rendered panel plane. Exact hits
// always beat padded ones; between padded rectangles the nearest edge wins.
inline float PanelEdge(UiRect r,XrVector3f world,XrPosef pose){
 XrQuaternionf q{-pose.orientation.x,-pose.orientation.y,-pose.orientation.z,pose.orientation.w};
 const auto at=UiSafe::Rotate(q,UiSafe::Sub(world,UiTargetCenter(r,pose)));
 const float x=std::max(0.f,std::abs(at.x)-r.w*UiMeters/(2*UiPixels));
 const float y=std::max(0.f,std::abs(at.y)-r.h*UiMeters/(2*UiPixels));
 return x*x+y*y;
}
inline float AimTolerance(float distance,bool retaining){
 // Convert an angular tolerance to metres; wide enough at reach, bounded at a distance.
 return std::clamp(distance*(retaining?.041f:.025f),retaining?.013f:.007f,retaining?.031f:.020f);
}
inline bool SameFixation(XrVector3f a,XrVector3f b){return a.x*b.x+a.y*b.y+a.z*b.z>=.99966f;}
// One release gate for scenic hotspots and signs. A menu or phase change can
// replace the object under the same fixation; neither timer may arm there.
struct SharedFixation {
 XrVector3f directions[2]{};bool known[2]{};int hit=-1,lastSource=-1;float away=0;bool blocked=false;
 void Commit(int at,int source,XrVector3f ray,XrVector3f head,bool headValid){
  *this={};hit=at;blocked=true;lastSource=source;
  directions[0]=head;known[0]=headValid;directions[source]=ray;known[source]=true;
 }
 bool Step(int at,int source,XrVector3f ray,bool valid,float dt){
  if(!blocked)return false;
  if(!valid){away=0;return true;}
  if(lastSource!=source){away=0;lastSource=source;}
  // An eye ray may only just have become available. Require a real movement
  // before it can arm, rather than trusting a change of tracking source.
  if(!known[source]){known[source]=true;directions[source]=ray;return true;}
  const auto a=directions[source];const float dot=a.x*ray.x+a.y*ray.y+a.z*ray.z;
  if((hit>=0&&hit==at)||dot>=.99925f){away=0;return true;}
  away+=std::clamp(dt,0.f,.05f);
  if(away>=.16f){blocked=false;return false;}
  return true;
 }
};
struct PanelDwell {
 int target=-1,source=-1,challenger=-1;float elapsed=0,gap=0,away=0,switchTime=0,threshold=1;bool latched=false;
 void ClearAim(){target=challenger=-1;elapsed=gap=switchTime=0;}
 void Commit(){ClearAim();latched=true;away=0;}
 bool Step(int hit,int ray,bool valid,bool stillOverLast,float seconds,float dt,bool suppressed=false){
  dt=std::clamp(dt,0.f,.05f);
  if(suppressed){ClearAim();away=0;return false;}
  if(latched){if(valid&&!stillOverLast)away+=dt;else away=0;if(away>=.14f){latched=false;away=0;}return false;}
  if(!valid||hit<0){challenger=-1;switchTime=0;gap+=dt;if(gap>.24f)ClearAim();return false;}
  if(target>=0&&source==ray&&target!=hit){
   if(challenger!=hit){challenger=hit;switchTime=0;}
   switchTime+=dt;if(switchTime<.10f)return false;
  }
  if(target!=hit||source!=ray){elapsed=0;target=hit;source=ray;}
  challenger=-1;gap=switchTime=0;threshold=seconds;elapsed+=dt;
  return elapsed+1e-6f>=threshold;
 }
 float Progress()const{return std::clamp(elapsed/threshold,0.f,1.f);}
};
inline bool GazePinchReady(const PanelDwell& dwell,int hit,int source,bool fresh){
 return fresh&&hit>=0&&dwell.target==hit&&dwell.source==source&&dwell.elapsed>=.12f&&dwell.challenger<0&&dwell.gap==0;
}
inline void SeparateDwell(PanelDwell& panel,Attention& scene,bool sampleValid,bool hitPanel,bool hitScene){
 if(!sampleValid)return;
 if(hitScene)panel.ClearAim();
 else if(hitPanel)scene.Clear();
}
// Direct contact wins. Gaze + pinch also works with the hand beside the body.
// A hand pointing at a panel control still works without looking at it.
inline int PanelPinchTarget(int touch,int gaze,int pointing,bool sceneIntent){
 return touch>=0?touch:sceneIntent?-1:pointing>=0?pointing:gaze;
}
}
