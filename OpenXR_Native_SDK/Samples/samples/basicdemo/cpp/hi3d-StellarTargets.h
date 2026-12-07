#pragma once
#include "hi3d-InteractionTargets.h"
namespace Tabletop {
inline constexpr int StarFocusId=120;
// Local bounds from the four Deity hierarchies, including the head and sleeves.
inline constexpr OceanMeta::Bounds StarDeities[]={{0,2.75f,0,2.53f,5.50f,2.62f},
 {0,2.75f,0,2.72f,5.50f,2.45f},{0,2.30f,0,2.22f,4.60f,2.91f},{0,2.75f,0,2.91f,5.50f,2.34f}};
inline bool StarFigureHit(int i,XrVector3f origin,XrVector3f direction,XrPosef pose,XrVector3f scale,float margin,float& distance,XrVector3f& point){
 return i>=0&&i<4&&ModelBoundsTargetHit(origin,direction,pose,scale,StarDeities[i],.019f+margin,distance,point);
}
}
