#pragma once
#include "hi3d-DeskLayout.h"
#include "hi3d-DockMetrics.h"
#include "hi3d-SceneNavigation.h"
namespace Tabletop {
inline bool SceneModal(bool confirmation,bool view,bool placing,int guide){return confirmation||view||placing||guide>=0;}
inline int CompactAction(const UiContext& c){auto& s=c.state;if(s.paused)return int(Act::Pause);if(c.failed&&!c.ready)return int(Act::RetryLoad);
 if(c.returning)return -1;
 if(s.phase==Phase::StellarLoading)return -1;
 switch(s.phase){case Phase::Town:return int(Act::Wake);case Phase::Entry:return int(Act::Enter);default:break;}
 if(!c.ready)return -1;
 switch(s.phase){case Phase::Explore:return int(Act::Return);case Phase::Quiet:case Phase::StellarExplore:return -1;case Phase::Reality:return int(!c.mr?Act::RealityRetry:s.aligned?Act::Take:Act::Align);case Phase::Taken:return int(Act::Continue);
 case Phase::Complete:return -1;case Phase::StellarSafe:return int(Act::StarsLoad);case Phase::StellarEntry:return int(Act::StarsEnter);case Phase::StellarKey:return int(Act::StarKey);case Phase::StellarFinale:return -1;default:return -1;}}
inline Control DualLayout(const UiContext& ctx,Act a,int index,int page,bool moving,bool placed,bool pinned,bool expanded){
 const auto current=CurrentDestination(ctx.state);
 const bool blocked=SceneTravelBlocked(ctx.state,ctx.returning);
 constexpr UiRect Back{24,642,752,66};
 if(ctx.confirmation)return {a==Act::Confirm||a==Act::Cancel,a==Act::Cancel?Back:UiRect{24,295,752,76}};
 if(ctx.sceneMenu){
  if(a==Act::Cancel)return {true,Back};
  if(a==Act::PreviousScene)return {ctx.previousScene&&!blocked,{24,546,752,74}};
  return {a==Act::SceneDestination&&!blocked&&index>=0&&index<=2&&index!=int(current),{24,267+index*91,752,72}};
 }
 if(a==Act::ExitOcean||a==Act::StarsReturn||a==Act::ReenterOcean||a==Act::PreviousScene)return {};
 if(a==Act::WakeStars&&ctx.state.phase!=Phase::Quiet)return {};
 bool modal=SceneModal(ctx.confirmation,ctx.view,moving,page);
 if(modal&&a==Act::Cancel)return {true,Back};
 if(ctx.view&&a!=Act::ViewStep&&a!=Act::SceneSize&&a!=Act::Recenter)return {};
 if(!modal&&(a==Act::SceneMenu||a==Act::TownBack||a==Act::Cancel)){
  const bool away=current!=Destination::Town,canCancel=ctx.travelQueued&&!away;
  const int y=expanded?642:Hi3dDock::NavY,h=expanded?62:Hi3dDock::NavH;
  return {(a==Act::Cancel?canCancel:!blocked&&(a==Act::SceneMenu||away)),a!=Act::SceneMenu?UiRect{46,y,344,h}:away||canCancel?UiRect{416,y,338,h}:UiRect{46,y,708,h}};
 }
 if(!modal&&expanded&&a==Act::Environment)return {true,{24,420,752,56}};
 if(!modal&&expanded&&a==Act::Reset)return {true,{24,717,352,56}};
 if(!modal&&expanded&&a==Act::ExitApp)return {true,{428,717,348,56}};
 if(ctx.returning&&(a==Act::Enter||a==Act::ReenterOcean||a==Act::WakeStars))return {};
 if(modal||expanded){if(a==Act::VoiceGuide)return {!modal,{24,204,176,56}};if(a==Act::MusicLevel)return {!modal,{216,204,176,56}};if(a==Act::EffectsLevel)return {!modal,{408,204,176,56}};if(a==Act::Tools)return {!modal,{600,204,176,56}};return DeskLayout(ctx,a,index,page,moving,placed,pinned);}
 int primary=CompactAction(ctx);
 if(a==Act::Tools)return {true,{primary<0?241:Hi3dDock::ToolsX,Hi3dDock::ButtonY,primary<0?318:Hi3dDock::ToolsW,Hi3dDock::ButtonH}};
 return {int(a)==primary,{Hi3dDock::PrimaryX,Hi3dDock::ButtonY,Hi3dDock::PrimaryW,Hi3dDock::ButtonH}};
}
template<class H> inline H PinchChoice(const H& gaze,const H& hand,int buttons){auto isButton=[&](int id){return id>=0&&id<buttons;};if(isButton(gaze.id))return gaze;if(isButton(hand.id))return hand;return gaze.id>=0?gaze:hand;}
}
