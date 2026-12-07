#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>
namespace Tabletop {
enum class Phase {Town,Awakening,Entry,Entering,Explore,Homecoming,Quiet,Keyreturn,Ready,Revealing,Reality,Taken,Closing,Outro,Complete,StellarSafe,StellarLoading,StellarEntry,StellarEntering,StellarExplore,StellarConverge,StellarKey,StellarKeepsake,StellarFinale,StellarReturn};
enum class Act {Wake,Enter,Return,Reveal,Align,Take,Continue,Pause,Reset,Nudge,Recenter,WakeStars,StarsLoad,StarsEnter,StarCall,StarKey,StarsReturn,StarsReplay,ViewMenu,ViewStep,Confirm,Cancel,RealityRetry,RealityBack,ExitOcean,ExitApp,Place,Guide,GuidePage,RetryLoad,Tools,OceanDiscover,OceanPlay,VoiceGuide,ReenterOcean,OceanGlow,OceanRecall,MusicLevel,EffectsLevel,SceneSize,SceneMenu,SceneDestination,TownBack,PreviousScene,Environment};
inline float Ease(float x){x=std::clamp(x,0.f,1.f);return x*x*x*(x*(x*6-15)+10);}
inline constexpr float LighthouseTurnSeconds=4.0f,LighthouseLeadSeconds=.20f,LighthouseTailSeconds=.30f;
inline constexpr float LighthouseTotalSeconds=LighthouseLeadSeconds+LighthouseTurnSeconds+LighthouseTailSeconds;
inline float LighthouseProgress(float elapsed){return std::clamp((elapsed-LighthouseLeadSeconds)/LighthouseTurnSeconds,0.f,1.f);}
inline float LighthouseBeam(float elapsed){return Ease(elapsed/LighthouseLeadSeconds)*(1-Ease((elapsed-LighthouseLeadSeconds-LighthouseTurnSeconds)/LighthouseTailSeconds));}
inline constexpr float OceanEntrySeconds=5.8f,StellarReturnSeconds=3.6f;
inline constexpr float HomecomingSeconds=20.f;
inline float SceneClockStep(Phase phase,float dt,bool focused,bool paused,bool ready,bool placed,bool modal){
 return focused&&!paused&&ready&&placed&&(!modal||phase==Phase::Homecoming)?dt:0.f;
}
inline constexpr float StarSeconds[4]={11,8,9,10};
struct State {
 Phase phase=Phase::Town;float elapsed=0;unsigned starsTriggered=0,starsFinished=0;
 std::array<float,4> starTime{};bool assembled=false,paused=false,aligned=false,real=false,starsFromOcean=false,starsReplay=false;
 bool IsPortal()const{return phase>=Phase::Revealing&&phase<=Phase::Closing;}
 bool IsOcean()const{return phase>=Phase::Entering&&phase<=Phase::Outro;}
 bool IsHandoff()const{return phase==Phase::Reality||phase==Phase::Taken;}
 bool CanCallStar(int i)const{return phase==Phase::StellarExplore&&!paused&&i>=0&&i<4&&(!(starsTriggered&(1u<<i))||(starsFinished&(1u<<i)));}
 bool IsStars()const{return phase>=Phase::StellarEntering&&phase<=Phase::StellarReturn;}
 bool ShowAssemblyFrame()const{return assembled&&((phase>=Phase::Quiet&&phase<=Phase::Ready)||(phase==Phase::Reality&&!aligned));}
 void Go(Phase p){phase=p;elapsed=0;}
 bool Apply(Act a,int i=-1){
  if(a==Act::ExitOcean){if(!IsOcean())return false;bool taken=phase>=Phase::Taken;*this=State{};assembled=taken;Go(taken?Phase::Complete:Phase::Entry);return true;}
  if(a==Act::Pause){paused=!paused;return true;}if(a==Act::Reset){*this=State{};return true;}if(paused)return false;
  switch(a){
  case Act::Wake:if(phase!=Phase::Town)return false;Go(Phase::Awakening);return true;
  case Act::Enter:if(phase!=Phase::Entry)return false;Go(Phase::Entering);return true;
  case Act::Return:if(phase!=Phase::Explore||assembled)return false;Go(Phase::Homecoming);return true;
  case Act::Reveal:return false; // Retained enum value for historical callers; MR has no portal step.
  case Act::Align:if(phase!=Phase::Reality||!real)return false;aligned=true;return true;
  case Act::Take:if(phase!=Phase::Reality||!real||!aligned)return false;Go(Phase::Taken);return true;
  case Act::RealityBack:if(phase!=Phase::Reality)return false;aligned=false;return true;
  case Act::Continue:if(phase!=Phase::Taken)return false;Go(Phase::Closing);return true;
  case Act::WakeStars:if(phase!=Phase::Town&&phase!=Phase::Entry&&phase!=Phase::Quiet&&phase!=Phase::Complete)return false;starsFromOcean=phase==Phase::Quiet;starsReplay=false;assembled=true;Go(Phase::StellarLoading);return true;
  case Act::ReenterOcean:if(phase!=Phase::Complete)return false;assembled=false;Go(Phase::Entering);return true;
  case Act::StarsLoad:if(phase!=Phase::StellarSafe)return false;Go(Phase::StellarLoading);return true;
  case Act::StarsEnter:if(phase!=Phase::StellarEntry)return false;Go(Phase::StellarEntering);return true;
  case Act::StarCall:if(!CanCallStar(i))return false;starsTriggered|=1u<<i;starsFinished&=~(1u<<i);starTime[i]=0;return true;
  case Act::StarKey:if(phase!=Phase::StellarKey)return false;Go(Phase::StellarKeepsake);return true;
  case Act::StarsReturn:if(phase<Phase::StellarSafe||phase==Phase::StellarReturn)return false;starsTriggered=starsFinished=0;starTime={};Go(phase<Phase::StellarEntering?Phase::Complete:Phase::StellarReturn);return true;
  case Act::StarsReplay:if(phase!=Phase::StellarExplore&&phase!=Phase::StellarKey&&phase!=Phase::StellarFinale)return false;starsTriggered=starsFinished=0;starTime={};starsFromOcean=false;starsReplay=true;Go(Phase::StellarEntering);return true;
  default:return false;
  }
 }
 bool Tick(float dt,bool focused){
  if(paused||!focused||!std::isfinite(dt)||dt<=0)return false;dt=std::min(dt,.08f);elapsed=std::min(3600.f,elapsed+dt);bool changed=false;
  if(phase==Phase::StellarExplore){for(int i=0;i<4;++i)if((starsTriggered&(1u<<i))&&!(starsFinished&(1u<<i))){starTime[i]=std::min(StarSeconds[i]+.1f,starTime[i]+dt);if(starTime[i]>=StarSeconds[i]){starsFinished|=1u<<i;changed=true;}}}
  float duration=0;Phase next=phase;
  switch(phase){
  case Phase::Awakening:duration=LighthouseTotalSeconds;next=Phase::Entry;break;
  case Phase::Entering:duration=OceanEntrySeconds;next=Phase::Explore;break;
  case Phase::Homecoming:duration=HomecomingSeconds;next=Phase::Quiet;break;
  case Phase::Quiet:break;
  case Phase::Keyreturn:case Phase::Ready:case Phase::Revealing:duration=.01f;next=Phase::Reality;break; // Legacy in-memory states.
  case Phase::Taken:duration=4.f;next=Phase::Closing;break;
  case Phase::Closing:duration=3.6f;next=Phase::Outro;break;
  case Phase::Outro:duration=24;next=Phase::Complete;break;
  case Phase::StellarEntering:duration=4.2f;next=Phase::StellarExplore;break;
  case Phase::StellarConverge:duration=8;next=Phase::StellarKey;break;
  case Phase::StellarKeepsake:duration=12;next=Phase::StellarFinale;break;
  case Phase::StellarReturn:duration=StellarReturnSeconds;next=Phase::Complete;break;
  default:break;}
  if(duration>0&&elapsed>=duration){if(phase==Phase::Homecoming)assembled=true;Go(next);changed=true;}return changed;
 }
 void MovedWindow(){aligned=false;}
 int Stage()const{return phase<=Phase::Entry?0:phase<=Phase::Explore?1:phase<=Phase::Ready?2:phase<=Phase::Closing?3:4;}
 std::string Snapshot()const{std::ostringstream s;s<<6902<<' '<<int(phase)<<' '<<elapsed<<' '<<int(assembled)<<' '<<starsTriggered<<' '<<starsFinished;for(float t:starTime)s<<' '<<t;s<<' '<<(starsReplay?2:int(starsFromOcean));return s.str();}
 bool Restore(const std::string& text,bool visit=false){State s;int v,p,done;std::istringstream in(text);if(!(in>>v>>p>>s.elapsed>>done>>s.starsTriggered>>s.starsFinished)||v!=6902||p<0||p>24||done<0||done>1||s.starsTriggered>15||s.starsFinished>15||(s.starsFinished&~s.starsTriggered)||!std::isfinite(s.elapsed)||s.elapsed<0||s.elapsed>3600)return false;for(int i=0;i<4;++i)if(!(in>>s.starTime[i])||!std::isfinite(s.starTime[i])||s.starTime[i]<0||s.starTime[i]>StarSeconds[i]+.2f||((s.starsFinished&(1u<<i))&&s.starTime[i]+.001f<StarSeconds[i]))return false;in>>std::ws;if(!in.eof()){int source;if(!(in>>source)||(source<0||source>2))return false;s.starsFromOcean=source==1;s.starsReplay=source==2;in>>std::ws;if(!in.eof())return false;}s.phase=Phase(p);s.assembled=done;if((s.phase>=Phase::Quiet)!=s.assembled)return false;if(s.phase>=Phase::StellarConverge&&s.phase<=Phase::StellarFinale&&s.starsFinished!=15)return false;// A physical alignment and hidden-model acknowledgement is session-local.
 // Reopen on a visible assembled model, never on a previously hidden pickup stage.
 // Preserve animation clocks, return route and star masks. Never resume with an invisible pickup or inherit a physical alignment.
 if(s.phase>=Phase::Keyreturn&&s.phase<=Phase::Outro)s.Go(Phase::Quiet);
 if(s.phase==Phase::StellarSafe||s.phase==Phase::StellarEntry)s.Go(Phase::StellarLoading);
 if((s.phase==Phase::StellarKey||s.phase==Phase::StellarConverge||(!visit&&s.phase>=Phase::StellarKeepsake&&s.phase<=Phase::StellarFinale))){s.Go(Phase::StellarExplore);s.starsTriggered=s.starsFinished=0;s.starTime={};}
 // The outgoing live pose exists only in memory; reopen a completed return in the harbour.
 if(s.phase==Phase::StellarReturn){s.Go(Phase::Complete);s.starsFromOcean=s.starsReplay=false;}
 s.paused=s.aligned=s.real=false;*this=s;return true;}

};
struct ScenePresence {float town=1,ocean=0,stars=0;};
inline ScenePresence HarbourTransfer(ScenePresence start,float elapsed,float duration){
 const float p=Ease(elapsed/duration),remain=1-p;
 return {start.town+(1-start.town)*p,start.ocean*remain,start.stars*remain};
}
inline ScenePresence VisibleScene(const State& s,bool oceanReady){
 ScenePresence v;auto p=s.phase;float e=s.elapsed;
 if(p>=Phase::Explore&&p<=Phase::Taken){v.town=0;v.ocean=1;}
 if((p==Phase::Reality&&s.aligned)||p==Phase::Taken)v.ocean=0;
 if(s.IsStars()){v.town=0;v.stars=1;}
 auto transfer=[&](float duration,float& from,float& to){float u=Ease(e/duration);from=1-u;to=u;};
 if(p==Phase::Entering){
  // Hold the illuminated town before it sinks; bring the ocean up afterward.
  v.town=1-Ease((e-.40f)/4.75f);
  v.ocean=Ease((e-1.30f)/(OceanEntrySeconds-1.30f));
 }
 if(p==Phase::Closing){v.ocean=0;v.town=Ease(e/3.6f);}
 if(s.starsFromOcean&&(p==Phase::StellarLoading||p==Phase::StellarEntry)){v.town=0;v.ocean=1;}
 if(p==Phase::StellarEntering){v.stars=0;
  if(s.starsReplay){v.town=0;v.stars=1;}
  else if(s.starsFromOcean){v.town=0;v.ocean=1;transfer(4.2f,v.ocean,v.stars);}
  else{v.town=1;transfer(4.2f,v.town,v.stars);}
 }
 if(p==Phase::StellarReturn)v=HarbourTransfer({0,0,1},e,StellarReturnSeconds);
 if(v.ocean>.002f&&!oceanReady)v.town=1;
 return v;
}
struct OceanRetreat {
 static constexpr float Duration=2.35f;
 float elapsed=Duration;ScenePresence start{};bool frame=false;
 bool Active()const{return elapsed<Duration;}
 void Begin(ScenePresence prior,bool hasFrame){start=prior;frame=hasFrame;elapsed=prior.ocean>.01f?0:Duration;}
 void Advance(float dt){elapsed=std::min(Duration,elapsed+dt);}
 float Remaining()const{return 1-Ease(elapsed/Duration);}
 ScenePresence Apply(ScenePresence next)const{if(!Active())return next;const float k=Remaining();return {next.town+(start.town-next.town)*k,start.ocean*k,0};}
};
struct PinchGate {bool armed=false,down=false;bool Update(bool valid,float d){if(!valid||!std::isfinite(d)){armed=down=false;return false;}if(d>.044f){armed=true;down=false;}if(armed&&!down&&d<.024f){down=true;return true;}return false;}};
struct Dwell {int id=-1;float elapsed=0;bool fired=false;void Clear(){id=-1;elapsed=0;fired=false;}bool Update(int target,float dt){if(target<0){Clear();return false;}if(id!=target){id=target;elapsed=0;fired=false;}if(dt>0&&std::isfinite(dt))elapsed+=std::min(dt,.08f);if(!fired&&elapsed>=1.6f){fired=true;return true;}return false;}};
}
