#pragma once
#include <cmath>
#include "xr_linear.h"
namespace Tabletop {
// A room backdrop is placed once per tracking space. Only a reference-space
// rebase moves its coordinates; tabletop or character transforms are never inputs.
struct RoomScenery {
 bool placed=false;
 XrPosef room{{0,0,0,1},{0,0,0}};
 static XrQuaternionf Yaw(float a){return {0,std::sin(a*.5f),0,std::cos(a*.5f)};}
 void Place(XrVector3f origin,float heading){room={Yaw(heading),origin};placed=true;}
 void EnsurePlacement(XrVector3f origin,float heading){if(!placed)Place(origin,heading);}
 void Reset(){placed=false;}
 void Rebase(const XrPosef& previousFromCurrent){
  if(!placed)return;
  XrPosef currentFromPrevious{},updated{};XrPosef_Invert(&currentFromPrevious,&previousFromCurrent);
  XrPosef_Multiply(&updated,&currentFromPrevious,&room);room=updated;
 }
 XrPosef Pose(XrVector3f offset,float heading=0)const{
  const XrPosef local{Yaw(heading),offset};XrPosef out{};XrPosef_Multiply(&out,&room,&local);return out;
 }
};
}
