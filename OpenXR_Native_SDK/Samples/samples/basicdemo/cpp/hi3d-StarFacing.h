#pragma once
#include <algorithm>
#include <cmath>
namespace Tabletop {
// Star characters face local +Z. Only yaw changes; the seat stays on the table.
inline float StarFacingYaw(float resting,float towardX,float towardZ,float blend){
 if(!std::isfinite(towardX)||!std::isfinite(towardZ)||towardX*towardX+towardZ*towardZ<.0001f)return resting;
 const float target=std::atan2(towardX,towardZ);
 const float shortest=std::remainder(target-resting,6.2831853071795864769f);
 return resting+shortest*std::clamp(blend,0.f,1.f);
}
}
