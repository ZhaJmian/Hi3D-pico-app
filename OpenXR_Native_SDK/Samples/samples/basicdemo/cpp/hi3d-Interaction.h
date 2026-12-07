#pragma once
#include <algorithm>
#include <cmath>
#include "hi3d-TabletopState.h"
#include "hi3d-SceneSize.h"
namespace Tabletop {
// A fresh look is required after every activation or deliberate manipulation.
// A tracking interruption/source switch never inherits dwell accumulated elsewhere.
struct Attention {
 int target=-1,source=-1,releaseTarget=-1;float elapsed=0,away=0,gap=0;bool blocked=false,requireAway=false;
 static constexpr float Seconds=1.2f,ReleaseSeconds=.22f,GapSeconds=.20f;
 float threshold=Seconds;
 void Clear(){target=-1;elapsed=0;gap=0;threshold=Seconds;}
 void Block(bool strict=false){if(target>=0)releaseTarget=target;Clear();blocked=true;requireAway=strict;away=0;}
 void Reset(){Clear();blocked=false;requireAway=false;releaseTarget=-1;source=-1;away=0;}
 bool Update(int id,int inputSource,float dt,bool manipulating=false,float trigger=Seconds,bool validSample=true){
  if(!std::isfinite(dt)||dt<=0)return false;dt=std::min(dt,.05f);
  if(source!=inputSource){source=inputSource;Clear();away=0;return false;}
  if(manipulating){Clear();return false;}
  if(!validSample){away=0;gap+=dt;if(gap>=GapSeconds)Clear();return false;}
  if(blocked){if(id<0||(!requireAway&&(releaseTarget<0||id!=releaseTarget))){away+=dt;if(away>=ReleaseSeconds){blocked=false;away=0;}}else away=0;return false;}
  // A blink or one missed edge sample pauses dwell; it never activates a cached target.
  if(id<0){gap+=dt;if(gap>=GapSeconds)Clear();return false;}
  gap=0;
  if(id!=target){target=id;elapsed=0;}
  threshold=std::clamp(trigger,.75f,2.f);
  elapsed+=dt;
  if(elapsed>=threshold){Block();return true;}return false;
 }
 float Progress()const{return std::clamp(elapsed/threshold,0.f,1.f);}
};
inline float Elevation(float x){return std::isfinite(x)?std::clamp(x,-.22f,.40f):0.f;}
inline float TableHeight(float desired,float eyes){return std::isfinite(eyes)?std::min(desired,eyes-.18f):desired;}
struct UiRect {int x,y,w,h;};
inline constexpr int UiPixels=800;
inline constexpr float UiMeters=.40f;
inline constexpr UiRect ActionRect{24,270,752,64};
inline constexpr UiRect GridCell(int i,int y=270){return {24+(i%2)*380,y+(i/2)*70,372,62};}
inline bool Overlap(UiRect a,UiRect b){return a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;}
struct UiContext {const State& state;bool confirmation,view,ready,failed,oceanReady;bool mr=true,returning=false,sceneMenu=false,travelQueued=false,previousScene=false;};
struct Control {bool visible=false;UiRect rect=ActionRect;};
inline Control Layout(const UiContext& c,Act act,int index=-1){
 const auto& s=c.state;auto p=s.phase;Control b;auto& r=b.rect;auto& v=b.visible;
 if(c.confirmation){v=act==Act::Confirm||act==Act::Cancel;r.y=act==Act::Confirm?300:380;}
 else if(act==Act::ExitApp){v=true;r=s.IsOcean()?UiRect{404,642,372,56}:UiRect{24,642,752,56};}
 else if(act==Act::ExitOcean){v=s.IsOcean();r={24,642,372,56};}
 else if(act==Act::Pause){v=!c.view;r={404,570,372,62};}
 else if(s.paused){v=act==Act::Reset;r={24,300,752,64};}
 else if(act==Act::StarsReturn&&p==Phase::StellarLoading&&!c.view){v=true;r.y=420;}
 else if(c.failed&&!c.ready){v=act==Act::Reset||(act==Act::StarsReturn&&p>=Phase::StellarSafe&&p!=Phase::StellarReturn);r.y=act==Act::Reset?300:420;}
 else if(act==Act::Reset){v=(c.failed||p==Phase::Complete)&&!c.view;r={24,490,752,62};}
 else if(act==Act::RealityRetry){v=!c.view&&(!c.mr||p==Phase::Reality);r={24,570,372,62};}
 else if(act==Act::ViewMenu){v=c.mr&&!s.IsHandoff()&&!c.failed&&c.ready;r={24,570,372,62};}
 else if(c.view){
  if(act==Act::ViewStep&&index>=0&&index<6){v=true;r=GridCell(index<4?index:index+2);}
  if(act==Act::SceneSize&&c.mr&&c.ready&&!c.failed&&!s.IsHandoff()&&SceneSize::Valid(index)){v=true;r={24+index*254,410,244,62};}
  if(act==Act::Recenter){v=true;r={404,570,372,62};}
 }
 else if(act==Act::Wake||act==Act::Enter){v=act==Act::Wake?p==Phase::Town:p==Phase::Entry;}
 else if(c.ready){switch(act){
  case Act::Return:v=p==Phase::Explore&&!s.assembled;break;case Act::Reveal:v=false;break;
  case Act::Align:v=p==Phase::Reality&&s.real&&!s.aligned;break;
  case Act::Take:v=p==Phase::Reality&&s.real&&s.aligned;break;case Act::Continue:v=p==Phase::Taken;break;
  case Act::RealityRetry:v=p==Phase::Reality&&!s.real;break;
  case Act::RealityBack:v=p==Phase::Reality&&s.real&&s.aligned;r.y=350;break;
  case Act::Nudge:v=false;break;
  case Act::WakeStars:v=p==Phase::Town||p==Phase::Entry||p==Phase::Quiet||p==Phase::Complete;r=p==Phase::Complete?ActionRect:UiRect{24,350,752,62};break;case Act::ReenterOcean:v=p==Phase::Complete;r={24,340,752,56};break;case Act::StarsLoad:v=p==Phase::StellarSafe;break;
  case Act::StarsEnter:v=p==Phase::StellarEntry;break;
  case Act::StarCall:v=s.CanCallStar(index);r=GridCell(index);break;
  case Act::StarKey:v=p==Phase::StellarKey;break;
  case Act::StarsReturn:v=p>=Phase::StellarSafe&&p!=Phase::StellarReturn;r.y=420;break;
  case Act::StarsReplay:v=p==Phase::StellarFinale;r.y=340;break;default:break;
 }}return b;
}
}
