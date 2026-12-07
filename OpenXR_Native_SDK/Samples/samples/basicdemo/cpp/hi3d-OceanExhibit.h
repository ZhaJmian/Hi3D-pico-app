#pragma once
#include "hi3d-OceanMetadata.h"
#include "hi3d-TabletopState.h"
#include <openxr/openxr.h>

namespace Tabletop {
// X/Z are meters relative to the table anchor; GLBs are one unit wide, floor at zero.
struct SceneryPose{float x,z,width,yaw;};
inline constexpr SceneryPose Scenery[3][2]={
 {{-.95f,-1.10f,.85f,.30f},{-1.46f,-1.78f,.65f,-.32f}},
 {{1.02f,-1.50f,1.07f,-.30f},{1.22f,-2.26f,.81f,.50f}},
 {{.02f,-1.94f,1.09f,.14f},{.67f,-2.46f,.69f,-.49f}},
};
inline float SceneryOpacity(float presence,float weight,int side){
 return presence*(side==0?.77f+.23f*weight:Ease((weight-.56f)/.44f));
}
enum class OceanArea {Garden, Trench, Beacon};
struct ExhibitTarget {OceanMeta::Bounds bounds; Act action; OceanArea area;};
inline constexpr ExhibitTarget ExhibitTargets[] = {
 {{-.28932927f,.12014317f,.20973131f,.14460994f,.07086958f,.12555597f},Act::OceanDiscover,OceanArea::Beacon},
 {{-.32511778f,.50426728f,.15506174f,.09781331f,.05047929f,.09872252f},Act::OceanDiscover,OceanArea::Garden},
 {{.31493965f,.64451062f,.07991364f,.06607029f,.04082099f,.07209087f},Act::OceanDiscover,OceanArea::Garden},
 {{.52497870f,.40559153f,.24301111f,.15101204f,.06253169f,.06349950f},Act::OceanDiscover,OceanArea::Trench},
 {{.41262928f,.33000846f,.28126924f,.05076040f,.02086184f,.02126074f},Act::OceanDiscover,OceanArea::Trench},
};
inline constexpr int ExhibitId=1000;
inline constexpr int ExhibitCount=sizeof(ExhibitTargets)/sizeof(*ExhibitTargets);
inline bool ExhibitIndex(int index){return index>=0&&index<ExhibitCount;}
inline int ExhibitActor(int index){constexpr int actors[]={0,1,2,7,8};return ExhibitIndex(index)?actors[index]:-1;}
inline bool ExhibitAvailable(Phase phase,bool ready,bool placed,bool paused,bool modal){return phase==Phase::Explore&&ready&&placed&&!paused&&!modal;}
inline constexpr float SettledReefPresence=.72f;
inline float ExhibitPresence(Phase phase,float elapsed,float ocean=1.f){
 if(phase==Phase::Entering)return Ease((elapsed-3.20f)/(OceanEntrySeconds-3.20f));
 if(phase==Phase::Explore)return 1;
 if(phase==Phase::Homecoming)return SettledReefPresence+(1-SettledReefPresence)*Ease((HomecomingSeconds-elapsed)/3.f);
 if(phase==Phase::Quiet||phase==Phase::Keyreturn||phase==Phase::Ready||phase==Phase::StellarLoading||phase==Phase::StellarEntry||phase==Phase::StellarEntering||phase==Phase::StellarReturn)
    return SettledReefPresence*ocean;
 return 0;
}
inline constexpr const char* ExhibitNames[]={"荧光珊瑚园","海沟鱼潮","沉没信标"};
inline constexpr const char* ExhibitPrompts[]={"注视水母 · 唤醒珊瑚","注视潜航器 · 发出声呐","注视机械蟹 · 点亮信标"};
inline constexpr const char* ExhibitResponses[]={"水母唤亮了珊瑚尖端","声呐扫过海沟，鱼群穿行","机械蟹唤醒了远处信标"};

struct OceanExhibit {
 OceanArea area=OceanArea::Garden;
 std::array<float,3> weight{1,0,0};
 unsigned visited=0;
 int active=-1;
 float age=0, clock=0;
 bool Trigger(int index){
  if(!ExhibitIndex(index)||ExhibitTargets[index].action!=Act::OceanDiscover||(active>=0&&age<.60f))return false;
  area=ExhibitTargets[index].area;visited|=1u<<unsigned(area);active=index;age=0;return true;
 }
 void Step(float dt){
  if(dt<=0)return;
  clock+=dt;
  for(int index=0;index<3;++index){float target=index==int(area)?1.f:0.f;weight[index]+=(target-weight[index])*(1-std::exp(-5.8f*dt));}
  if(active>=0&&(age+=dt)>=3.7f){active=-1;age=0;}
 }
 int Discoveries()const{return int(visited&1)+int((visited>>1)&1)+int((visited>>2)&1);}
 float Pulse(int ring)const{
  if(active<0)return -1;
  float end=area==OceanArea::Trench?1.70f:1.26f;
  float time=(age-ring*.24f)/end;
  return time>=0&&time<1?time:-1;
 }
};
}
