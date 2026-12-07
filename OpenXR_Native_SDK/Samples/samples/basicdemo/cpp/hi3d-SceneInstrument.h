#pragma once
#include "hi3d-DualControls.h"
#include "hi3d-InteractionTargets.h"
#include "hi3d-InstrumentMetrics.h"
namespace Tabletop::Instrument {
inline constexpr float Depth=.033f;
inline UiRect Grip(){using namespace Hi3dInstrument;return {GripX,GripY,GripW,GripH};}
inline UiSafe::Footprint Footprint(){using namespace Hi3dInstrument;
 return {(X/float(UiPixels)-.5f)*UiMeters,((X+W)/float(UiPixels)-.5f)*UiMeters,
         (.5f-(Y+H)/float(UiPixels))*UiMeters,(.5f-Y/float(UiPixels))*UiMeters};}
inline bool Settled(Phase p){
 return p==Phase::Town||p==Phase::Entry||p==Phase::Complete||p==Phase::Explore||p==Phase::Quiet||p==Phase::StellarExplore||p==Phase::StellarFinale;
}
inline bool RouteAvailable(const UiContext& ctx,int index){
 return Settled(ctx.state.phase)&&!ctx.state.paused&&!ctx.travelQueued&&!ctx.returning&&index>=0&&index<=2&&index!=int(CurrentDestination(ctx.state));
}
inline Control Layout(const UiContext& ctx,Act a,int index){using namespace Hi3dInstrument;
 const int here=int(CurrentDestination(ctx.state));
 if(a==Act::SceneDestination){
  if(!RouteAvailable(ctx,index))return {};
  const int slot=index-(index>here?1:0);return {true,{KeysX[slot],RouteY,KeyW,KeyH}};
 }
 if(a==Act::TownBack){
  const auto phase=ctx.state.phase;
  return {!ctx.state.paused&&!ctx.returning&&(phase==Phase::Entering||phase==Phase::StellarLoading||phase==Phase::StellarSafe||phase==Phase::StellarEntry||phase==Phase::StellarEntering),{KeysX[0],RouteY,KeyW,KeyH}};
 }
 if(a==Act::Tools)return {true,{KeysX[2],RouteY,KeyW,KeyH}};
 const bool stop=ctx.travelQueued&&!ctx.returning&&here==int(Destination::Town);
 if(a==Act::Cancel&&stop)return {true,{KeysX[0],RouteY,KeyW*2+20,KeyH}};
 const bool previous=ctx.previousScene&&Settled(ctx.state.phase)&&!ctx.state.paused&&!ctx.travelQueued&&!ctx.returning;
 if(a==Act::PreviousScene)return {previous,{KeysX[2],ActionY,KeyW,KeyH}};
 return {(!stop||ctx.state.paused||ctx.failed)&&int(a)==CompactAction(ctx),{KeysX[0],ActionY,previous?KeyW*2+20:698,KeyH}};
}
inline XrPosef Incline(XrPosef pose){
 // Tilt 22 degrees toward a standing or seated viewer. No head-locked tracking.
 constexpr float s=-.190809f,c=.981627f;auto q=pose.orientation;
 pose.orientation={q.w*s,q.y*c,-q.y*s,q.w*c};return pose;
}
inline bool Clear(XrPosef pose,UiSafe::Footprint footprint,const std::vector<UiSafe::Box>& scene,const std::array<XrVector3f,2>& eyes){
 // Check front and back of the solid case, including the lower rails/feet.
 if(!UiSafe::Clear(pose,UiSafe::Padded(footprint,.006f),scene,eyes))return false;
 pose.position=UiSafe::Add(pose.position,UiSafe::Rotate(pose.orientation,{0,0,-Depth}));
 return UiSafe::Clear(pose,UiSafe::Padded(footprint,.006f),scene,eyes);
}
inline bool Choose(XrPosef& out,UiSafe::Footprint footprint,const std::vector<UiSafe::Box>& scene,
                   const std::array<XrVector3f,2>& eyes,XrPosef viewer,XrVector3f table,float tableYaw){
 // Anchor-relative edge candidates. Use stereo clearance without turning the
 // instrument with the head or with rotation of the miniature itself.
 auto neutral=UiSafe::Yaw(tableYaw);
 for(float depth:{.38f,.52f,.65f,.76f,.85f,.94f})for(float x:{-.27f,.27f,0.f,-.41f,.41f,-.55f,.55f,-.65f,.65f})for(float h:{.073f,.11f,.16f}){
  auto p=UiSafe::Add(table,UiSafe::Rotate(neutral,{x,h,depth}));
  const float reach=UiSafe::Distance(p,viewer.position);
  if(reach<.33f||reach>.87f)continue;
  auto direction=UiSafe::Sub(viewer.position,p);
  auto candidate=Incline({UiSafe::Yaw(std::atan2(direction.x,direction.z)),p});
  if(Tabletop::Instrument::Clear(candidate,footprint,scene,eyes)){out=candidate;return true;}
 }
 // Retain access when tall scenery fills every low near-table candidate.
 const auto base=UiSafe::AimAtTable(viewer,table);
 for(float y:{-.36f,-.22f,-.10f,.10f,.24f})for(float depth:{.56f,.67f})
  for(float a:{-32.f,32.f,0.f,-46.f,46.f,-60.f,60.f,-75.f,75.f}){
   auto candidate=Incline(UiSafe::DockPose(base,a,y,depth));
   if(Tabletop::Instrument::Clear(candidate,footprint,scene,eyes)){out=candidate;return true;}
  }
 return false;
}
inline float DwellSeconds(bool confirm,bool route,int source){return confirm?1.20f:route?(source==1?.77f:.97f):(source==1?.61f:.82f);}
inline bool IsRoute(Act a){return a==Act::SceneDestination||a==Act::PreviousScene||a==Act::TownBack;}
// Do not let eyes steal a hand pinch from what the hand can actually touch
// or is pointing at in front of the sign. Preserve look-and-pinch at rest.
inline bool PreferScene(bool touchingAnimal,bool touchingKey,float sceneDepth,float keyDepth){
 return touchingAnimal||(!touchingKey&&std::isfinite(sceneDepth)&&sceneDepth+.025f<keyDepth);
}
}
