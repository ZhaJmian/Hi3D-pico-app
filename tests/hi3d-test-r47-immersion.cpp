#include "hi3d-ImmersiveRoom.h"
#include "hi3d-PanelIntent.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
using namespace Tabletop::Horizon;

static void fixation(){
 const XrVector3f old{0,0,-1}, next=Polar(Rad(8),1,0), drift=Polar(Rad(1.5f),1,0);
 for(float hz:{36,72,90,120}){
  const float dt=1/hz;SharedFixation lock;PanelDwell panel;Attention scene;
  auto feed=[&](int panelId,int sceneId,int source,XrVector3f ray,bool valid,bool held=false){
   const bool wait=lock.Step(panelId>=0?panelId:sceneId,source,ray,valid,dt);
   return panel.Step(panelId,source,valid,false,.61f,dt,wait||held)||scene.Update(sceneId,source,dt,wait||held,Attention::Seconds,valid);
  };
  for(int i=0;i<int(hz*.09f);++i){assert(!feed(4,-1,1,old,true));assert(!GazePinchReady(panel,4,1,true));}
  for(int i=0;i<int(hz*.13f);++i)assert(!feed(4,-1,1,old,true));
  assert(GazePinchReady(panel,4,1,true)&&!GazePinchReady(panel,4,0,true)&&!GazePinchReady(panel,4,1,false));
  // A modal or scene can replace the object at the exact same fixation.
  lock.Commit(4,1,old,old,true);
  for(int i=0;i<int(hz*2);++i)assert(!feed(-1,202,1,drift,true));
  for(int i=0;i<int(hz*2);++i)assert(!feed(9,-1,0,old,true)); // loss of eye tracking
  for(int i=0;i<int(hz*.10f);++i)assert(!feed(9,-1,0,next,true));
  for(int i=0;i<int(hz*.24f);++i)assert(!feed(-1,-1,0,next,false)); // blink isn't leaving
  for(int i=0;i<int(hz*2);++i)assert(!feed(4,-1,0,next,true)); // same control
  for(int i=0;i<int(hz*.60f);++i)assert(!feed(9,-1,0,next,true,true)); // hand owns input
  assert(!lock.blocked&&panel.Progress()==0);
  bool fired=false;
  for(int i=0;i<int(hz*.85f)&&!fired;++i)fired=feed(9,-1,0,next,true);
  assert(fired);
  // Explicit touch/point can still select during the automatic gaze lock.
  assert(PanelPinchTarget(3,-1,5,false)==3&&PanelPinchTarget(-1,-1,5,false)==5);
  assert(PanelPinchTarget(-1,9,5,true)==-1);
 }
}
static XrQuaternionf Orientation(float yaw,float pitch,float roll){
 const XrQuaternionf p{std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)},r{0,0,std::sin(roll*.5f),std::cos(roll*.5f)};
 const auto y=RoomScenery::Yaw(yaw);XrQuaternionf q{},out{};XrQuaternionf_Multiply(&q,&y,&p);XrQuaternionf_Multiply(&out,&q,&r);return out;
}
static bool OnScreen(XrPosef eye,XrFovf f,XrVector3f p){
 const XrQuaternionf inv{-eye.orientation.x,-eye.orientation.y,-eye.orientation.z,eye.orientation.w};
 const auto a=Minus(p,eye.position);XrVector3f b{};XrQuaternionf_RotateVector3f(&b,&inv,&a);
 return b.z<0&&f.angleLeft<std::atan2(b.x,-b.z)&&std::atan2(b.x,-b.z)<f.angleRight&&
        f.angleDown<std::atan2(b.y,-b.z)&&std::atan2(b.y,-b.z)<f.angleUp;
}
static void stereo(){
 ViewCull empty;assert(empty.Keep({0,0,100},{0,1,0},1,1));
 const XrFovf fov[]={{Rad(-53),Rad(40),Rad(49),Rad(-42)},{Rad(-41),Rad(54),Rad(48),Rad(-40)}};
 unsigned poses=0,visible=0,culled=0;
 for(float x:{-1.f,0.f,1.f})for(float pitch:{-67.f,-35.f,0.f,35.f,67.f})for(int i=0;i<72;++i){
  const float yaw=Rad(i*5.f);const auto rotation=Orientation(yaw,Rad(pitch),Rad(x*12));
  ViewCull view;XrPosef pose[2];
  for(int k=0;k<2;++k){const XrVector3f side{k==0?-.034f:.034f,0,0};XrVector3f shift{};XrQuaternionf_RotateVector3f(&shift,&rotation,&side);
   pose[k]={Orientation(yaw+Rad(k==0?1.5f:-1.5f),Rad(pitch),Rad(x*12)),Plus({x,.65f,1.12f},shift)};
   view.eyes[k]=ViewCull::BuildEye(pose[k],fov[k]);assert(view.eyes[k].valid);
  }
  for(const auto& l:Landmarks){const auto base=Position(l);auto r=l.width*AssetRadius[l.asset],h=l.width*AssetHeight[l.asset];const bool keep=view.Keep(base,{0,1,0},r,h);culled+=!keep;
   for(int ring=0;ring<12;++ring)for(float y:{0.f,h*.5f,h}){const auto p=Plus(base,Polar(Rad(ring*30.f),r,y));
    // Also sample one degree of display pose correction after CPU submission.
    for(int k=0;k<2;++k){auto late=pose[k];late.orientation=Orientation(yaw+Rad(k==0?2.5f:-2.5f),Rad(pitch+1.f),Rad(x*12));
     if(OnScreen(pose[k],fov[k],p)||OnScreen(late,fov[k],p)){assert(keep);++visible;}}
   }
  }
  ++poses;
 }
 assert(visible>150000&&culled>poses*5);
 std::cout<<poses<<" stereo viewing poses, "<<visible<<" visible samples retained, "<<culled<<" offscreen instances culled\n";
}
static void grade(){
 Grade g;constexpr float dt=1.f/72;
 for(int i=0;i<400;++i)g.Step({0,1,0},{1,0},0,true,false,dt,1);
 assert(g.level>.87f&&g.level<.89f&&g.accent[1]>.99f);
 for(int i=0;i<140;++i){auto past=g;g.Step({0,1,0},{1,0},0,true,true,dt);assert(g.level<past.level&&past.level-g.level<.015f);}
 assert(g.level<.73f&&g.level>.71f);
 for(int world:{1,2}){
  const auto a=Polar(Rad(0),8,0),b=Polar(Rad(95),8,0);
  assert(HorizonLight(world,a,0,1)>HorizonLight(world,a,0,0));
  assert(std::abs(HorizonLight(world,a,0,1)-HorizonLight(world,b,0,1))>.025f);
  assert(std::abs(HorizonLight(world,a,5,1)-HorizonLight(world,a,5+dt,1))<.01f);
 }
}
int main(){fixation();stereo();grade();std::cout<<"Shared gaze rearm, direct input and room lighting envelopes pass.\n";}
