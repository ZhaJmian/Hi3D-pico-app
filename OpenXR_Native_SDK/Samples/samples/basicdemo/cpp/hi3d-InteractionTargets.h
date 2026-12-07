#pragma once
#include "hi3d-Interaction.h"
#include "hi3d-TrackedInput.h"
#include "hi3d-UiProtection.h"
#include "hi3d-DockMetrics.h"
#include "hi3d-V069Metadata.h"
#include "hi3d-LoadPlan.h"
namespace Tabletop {
inline OceanMeta::Bounds LighthouseBody(){auto l=V069::Lighthouse,t=OceanMeta::Town;float lo=t.cy-t.sy*.41f,hi=t.cy+t.sy*.5f;return {l.cx,(lo+hi)*.5f,l.cz,l.sx*1.12f,hi-lo,l.sz*1.12f};}
inline bool ModelBoundsTargetHit(XrVector3f origin,XrVector3f direction,XrPosef pose,XrVector3f scale,OceanMeta::Bounds b,float tolerance,float& distance,XrVector3f& point){
 XrQuaternionf inv{-pose.orientation.x,-pose.orientation.y,-pose.orientation.z,pose.orientation.w};
 auto o=UiSafe::Rotate(inv,UiSafe::Sub(origin,pose.position)),d=UiSafe::Rotate(inv,direction);
 float oo[]={o.x,o.y,o.z},dd[]={d.x,d.y,d.z},ss[]={scale.x,scale.y,scale.z},cc[]={b.cx,b.cy,b.cz},size[]={b.sx,b.sy,b.sz};float near=0,far=distance;
 for(int k=0;k<3;k++){if(ss[k]<=.00001f)return false;oo[k]/=ss[k];dd[k]/=ss[k];float half=size[k]*.5f+tolerance/ss[k],lo=cc[k]-half,hi=cc[k]+half;
  if(std::abs(dd[k])<.000001f){if(oo[k]<lo||oo[k]>hi)return false;continue;}float a=(lo-oo[k])/dd[k],z=(hi-oo[k])/dd[k];if(a>z)std::swap(a,z);near=std::max(near,a);far=std::min(far,z);if(near>far)return false;}
  if(near<=0||near>=distance)return false;distance=near;point=UiSafe::Add(origin,{direction.x*near,direction.y*near,direction.z*near});return true;
}
inline XrVector3f ModelBoundsCenter(XrPosef pose,XrVector3f scale,OceanMeta::Bounds b){
 return UiSafe::Add(pose.position,UiSafe::Rotate(pose.orientation,{b.cx*scale.x,b.cy*scale.y,b.cz*scale.z}));
}
inline bool AnimalBoundsRay(XrVector3f origin,XrVector3f direction,XrPosef pose,XrVector3f scale,OceanMeta::Bounds bounds,XrQuaternionf turn,float margin,float& distance){
 XrQuaternionf orientation{};XrQuaternionf_Multiply(&orientation,&pose.orientation,&turn);
 XrVector3f point{};
 return ModelBoundsTargetHit(origin,direction,{orientation,ModelBoundsCenter(pose,scale,bounds)},scale,{0,0,0,bounds.sx,bounds.sy,bounds.sz},margin,distance,point);
}
inline bool ModelBoundsContact(XrVector3f hand,XrPosef pose,XrVector3f scale,OceanMeta::Bounds b,XrQuaternionf animalRotation,float margin){
 if(scale.x<=0||scale.y<=0||scale.z<=0)return false;
 XrQuaternionf inverse{-pose.orientation.x,-pose.orientation.y,-pose.orientation.z,pose.orientation.w};
 XrQuaternionf unturn{-animalRotation.x,-animalRotation.y,-animalRotation.z,animalRotation.w};
 auto p=UiSafe::Rotate(inverse,UiSafe::Sub(hand,pose.position));
 auto relative=UiSafe::Rotate(unturn,{p.x/scale.x-b.cx,p.y/scale.y-b.cy,p.z/scale.z-b.cz});
 const float dx=std::max(0.f,std::abs(relative.x)-b.sx*.5f)*scale.x;
 const float dy=std::max(0.f,std::abs(relative.y)-b.sy*.5f)*scale.y;
 const float dz=std::max(0.f,std::abs(relative.z)-b.sz*.5f)*scale.z;
 return dx*dx+dy*dy+dz*dz<=margin*margin;
}
inline bool SphereSurfaceHit(XrVector3f origin,XrVector3f direction,XrVector3f center,float radius,float& distance,XrVector3f& point){
 auto to=UiSafe::Sub(center,origin);const float along=to.x*direction.x+to.y*direction.y+to.z*direction.z;
 if(along<=0)return false;
 const float perpendicular=to.x*to.x+to.y*to.y+to.z*to.z-along*along;
 if(perpendicular>radius*radius)return false;
 const float near=along-std::sqrt(std::max(0.f,radius*radius-perpendicular));
 if(near<=0||near>=distance)return false;
 distance=near;point=UiSafe::Add(origin,{direction.x*near,direction.y*near,direction.z*near});return true;
}
inline bool ModelBoundsSphereHit(XrVector3f origin,XrVector3f direction,XrPosef pose,XrVector3f scale,OceanMeta::Bounds b,float margin,float& distance,XrVector3f& point){
 auto center=ModelBoundsCenter(pose,scale,b);
 const float x=b.sx*scale.x*.5f,y=b.sy*scale.y*.5f,z=b.sz*scale.z*.5f;
 return SphereSurfaceHit(origin,direction,center,std::sqrt(x*x+y*y+z*z)+margin,distance,point);
}
inline bool LighthouseActive(Phase p){return p==Phase::Town||p==Phase::Entry||p==Phase::Complete;}
inline Act LighthouseAction(Phase p){return p==Phase::Town?Act::Wake:p==Phase::Entry?Act::Enter:Act::ReenterOcean;}
// ImGui pixels, picking, and the protected visual footprint use one transform.
inline UiSafe::Footprint PanelFootprint(bool full){
 if(full)return UiSafe::Square(UiMeters);
 using namespace Hi3dDock;
 return {(X/float(UiPixels)-.5f)*UiMeters,((X+W)/float(UiPixels)-.5f)*UiMeters,
         (.5f-(Y+H)/float(UiPixels))*UiMeters,(.5f-Y/float(UiPixels))*UiMeters};
}
inline XrVector3f UiTargetCenter(UiRect r,XrPosef panel){
 return UiSafe::Add(panel.position,UiSafe::Rotate(panel.orientation,
   {((r.x+r.w*.5f)/UiPixels-.5f)*UiMeters,(.5f-(r.y+r.h*.5f)/UiPixels)*UiMeters,0}));
}
inline bool UiTargetHit(XrVector3f o,XrVector3f d,UiRect r,XrPosef panel,float tolerance,float& distance,XrVector3f& point){
 XrQuaternionf inv{-panel.orientation.x,-panel.orientation.y,-panel.orientation.z,panel.orientation.w};
 auto p=UiSafe::Rotate(inv,UiSafe::Sub(o,panel.position)),v=UiSafe::Rotate(inv,d);
 if(std::abs(v.z)<.00001f)return false;
 float t=-p.z/v.z;if(t<=0||t>=distance)return false;
 float x=(p.x+t*v.x)/UiMeters*UiPixels+UiPixels*.5f;
 float y=UiPixels*.5f-(p.y+t*v.y)/UiMeters*UiPixels;
 float margin=tolerance/UiMeters*UiPixels;
 if(x<r.x-margin||x>r.x+r.w+margin||y<r.y-margin||y>r.y+r.h+margin)return false;
 distance=t;point=UiSafe::Add(o,{d.x*t,d.y*t,d.z*t});return true;
}
struct DockDrag {
 XrPosef initial{};XrVector3f handStart{};float gain=1.f;
 void Rebase(XrPosef panel,XrVector3f hand){initial=panel;handStart=hand;}
 void Begin(XrPosef panel,XrVector3f hand,bool remote){Rebase(panel,hand);gain=remote?2.25f:1.f;}
 template<class Footprint,class Adjust,class Check> bool MoveWith(XrVector3f hand,XrVector3f head,Footprint size,const std::vector<UiSafe::Box>& scene,const std::array<XrVector3f,2>& eyes,XrPosef& panel,float dt,Adjust adjust,Check check)const{
  auto travel=UiSafe::Sub(hand,handStart);
  auto relative=UiSafe::Sub(UiSafe::Add(initial.position,{travel.x*gain,travel.y*gain,travel.z*gain}),head);
  auto outward=UiSafe::Rotate(initial.orientation,{0,0,-1});
  float correction=std::max(0.f,.43f-relative.x*outward.x-relative.z*outward.z);
  relative=UiSafe::Add(relative,{outward.x*correction,0,outward.z*correction});
  if(relative.x*relative.x+relative.y*relative.y+relative.z*relative.z>2.6f*2.6f)return false;
  auto position=UiSafe::Add(head,relative),delta=UiSafe::Sub(position,panel.position);
  const float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z),limit=1.6f*std::clamp(dt,0.f,.033f);
  if(distance>limit&&distance>0)position=UiSafe::Add(panel.position,{delta.x*limit/distance,delta.y*limit/distance,delta.z*limit/distance});
  relative=UiSafe::Sub(position,head);
  XrPosef candidate{UiSafe::Yaw(std::atan2(-relative.x,-relative.z)),position};
  candidate=adjust(candidate);
  if(!check(candidate,size,scene,eyes))return false;
  panel=candidate;return true;
 }
 template<class Footprint> bool Move(XrVector3f hand,XrVector3f head,Footprint size,const std::vector<UiSafe::Box>& scene,const std::array<XrVector3f,2>& eyes,XrPosef& panel,float dt=.022f)const{
  return MoveWith(hand,head,size,scene,eyes,panel,dt,[](auto p){return p;},[](auto p,auto f,const auto& s,const auto& e){return UiSafe::Clear(p,f,s,e);});
 }
};
// Pig companion offsets are relative to its resting center above the beam.
// Bound the yaw sweep by a horizontal radius and lift before reaching the beam.
inline float PigBeamFloor(float x,float z,float extra=0){
 constexpr float radius=.88f;
 const float gap=std::max({0.f,-.30f-radius-(1.20f+x),(1.20f+x)-(2.70f+radius),std::abs(z)-(.22f+radius)});
 return .35f+(3.4f+.525f+extra-.35f)*(1-Ease(gap/.35f));
}
// An explicit entrance selection can wait for its asset, but never moves the
// user into an empty world. It is cancelled on pause/reset or a phase mismatch.
inline constexpr int PanelWakeIndex=-19;
struct EntryIntent {
 int pending=-1,pendingIndex=-1;bool manualLight=false;
 void Cancel(){pending=pendingIndex=-1;}
 void OnTransition(Phase,Phase to){Cancel();if(to!=Phase::Awakening)manualLight=false;}
 static bool Matches(Act a,Phase p){return (a==Act::Wake&&p==Phase::Town)||(a==Act::Enter&&p==Phase::Entry)||(a==Act::ReenterOcean&&p==Phase::Complete);}
 bool Select(Act a,Phase p,const std::array<bool,8>& r,int index=-1){
  if(!Matches(a,p))return false;
  pending=int(a);pendingIndex=index;if(a==Act::Wake)manualLight=index==PanelWakeIndex;return Ready(p,r);
 }
 bool Ready(Phase p,const std::array<bool,8>& r){
  if(pending<0)return false;
  if(!Matches(Act(pending),p)){Cancel();return false;}
  return r[0]&&(pending==int(Act::Wake)||r[1]);
 }
};
// Closed fingers alone are not a drag. Require a fresh empty-space pinch and
// deliberate movement; looking at a control cancels a not-yet-started drag.
struct PairChange{float rotation=0,vertical=0;};
inline PairChange PairDelta(const std::array<XrVector3f,2>& previous,const std::array<XrVector3f,2>& next){
 auto a=UiSafe::Sub(previous[1],previous[0]),b=UiSafe::Sub(next[1],next[0]);
 PairChange k;
 if(a.x*a.x+a.z*a.z>.0049f&&b.x*b.x+b.z*b.z>.0049f)k.rotation=std::clamp(std::remainder(std::atan2(b.x,b.z)-std::atan2(a.x,a.z),6.2831853f),-.12f,.12f);
 k.vertical=std::clamp((next[0].y+next[1].y-previous[0].y-previous[1].y)*.5f,-.04f,.04f);
 return k;
}
struct DragIntent {
 bool candidate=false,active=false;XrVector3f start{};
 bool Update(bool valid,bool press,bool held,bool overControl,XrVector3f p){
  if(!valid||!held){candidate=active=false;return false;}
  if(press){candidate=!overControl;active=false;start=p;}
  if(overControl&&!active)candidate=false;
  auto d=UiSafe::Sub(p,start);
  if(candidate&&d.x*d.x+d.y*d.y+d.z*d.z>=.008f*.008f)active=true;
  return active;
 }
};
}
