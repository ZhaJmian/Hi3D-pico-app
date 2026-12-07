#pragma once
#include <fstream>
#include <string>
namespace Tabletop {
enum class GuideScene : int {
 None=-1, Town, Ocean, Homecoming, Assembled, RealityAlign, RealityTake,
 Taken, Outro, Complete, StellarSafe, StellarEntry, StellarExplore,
 StellarConverge, StellarKey, StellarKeepsake, StellarFinale,
 OceanJelly, OceanSonar, OceanCrab, OceanWin, RealityUnavailable, TownReady,
 ReturningTown, OceanAll, AnimalGrab, StarGrab, PanelDrag,
 StellarSky, StellarReturn, StoryKang, StoryXu, StoryLou, StoryShi
};
inline constexpr const char* GuideClipNames[]={
 "town","ocean","homecoming","assembled","reality-align","reality-take",
 "taken","outro","complete","stellar-safe","stellar-entry","stellar-explore",
 "stellar-converge","stellar-key","stellar-keepsake","stellar-finale",
 "jelly","sonar","crab","ocean-win","reality-unavailable","town-ready",
 "returning-town","ocean-all","animal-grab","star-grab","panel-drag",
 "stellar-sky","stellar-return","story-kang","story-xu","story-lou","story-shi"
};
inline constexpr int GuideClipCount=sizeof(GuideClipNames)/sizeof(GuideClipNames[0]);
static_assert(int(GuideScene::StoryShi)+1==GuideClipCount && GuideClipCount<64);
// 0 = muted, 1 = male, 2 = female. Old "on" settings remain male.
inline int VoiceGuideSelection(const std::string& path){std::ifstream in(path);std::string setting;if(!std::getline(in,setting))return 1;return setting=="off"?0:setting=="female"?2:1;}
inline bool VoiceGuideEnabled(const std::string& path){return VoiceGuideSelection(path)!=0;}

// One clip at a time. A newer action replaces an unsaid hint; phase changes
// discard waiting hints without interrupting the clip already being spoken.
struct VoiceGuide {
 static constexpr int NoChange=-2, Stop=-1;
 GuideScene scene=GuideScene::None;
 bool enabled=true;
 int Update(GuideScene next,bool ready,float dt,bool busy=false,bool allowAmbient=true){
  SetScene(next);
  if(!enabled||!ready||scene==GuideScene::None){delay_=0;return NoChange;}
  if(busy)return NoChange;
  if(pending_==GuideScene::None&&(played_||!allowAmbient)){delay_=0;return NoChange;}
  delay_+=dt;
  if(delay_<.32f)return NoChange;
  const auto cue=pending_==GuideScene::None?scene:pending_;
  pending_=GuideScene::None;played_|=cue==scene;delay_=0;
  return int(cue);
 }
 bool Request(GuideScene current,GuideScene cue,bool incidental=false){
  if(!enabled||cue==GuideScene::None||current==GuideScene::None)return false;
  SetScene(current);
  if(incidental&&(!played_||pending_!=GuideScene::None))return false;
  pending_=cue;delay_=0;return true;
 }
 void Resume(GuideScene current,int cue){SetScene(current);if(cue==int(scene))played_=true;}
 void Drop(GuideScene cue){if(pending_==cue)Cancel();}
 void Cancel(){pending_=GuideScene::None;delay_=0;}
 void Restart(){scene=GuideScene::None;played_=false;Cancel();}
private:
 void SetScene(GuideScene next){if(next!=scene){scene=next;played_=false;Cancel();}}
 GuideScene pending_=GuideScene::None;
 bool played_=false;
 float delay_=0;
};
}
