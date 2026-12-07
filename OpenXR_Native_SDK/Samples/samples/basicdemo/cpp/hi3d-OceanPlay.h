#pragma once
#include "hi3d-OceanExhibit.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Tabletop {
inline constexpr int PlayTargetId=1800;
inline constexpr int PlaySlots=3;
inline constexpr XrVector3f PlayPlaces[3][3]={
 {{-.39f,.19f,.52f},{.00f,.12f,.63f},{.39f,.19f,.52f}},
 {{-.47f,.26f,.39f},{.01f,.16f,.59f},{.47f,.26f,.39f}},
 {{-.23f,.20f,.57f},{.23f,.20f,.57f},{0,0,0}},
};
inline float PlayDistance2(XrVector3f a,XrVector3f b){const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
inline bool PlayFinite(XrVector3f p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline bool PlayIndex(int slot){return slot>=0&&slot<PlaySlots;}
inline constexpr const char* PlayNames[]={"珊瑚花火","声呐追鱼","亲手接电"};
inline constexpr const char* PlayIntro[]={"接住三颗发光的珊瑚种。","跟随发亮的声呐圈，依次扫描。","捏住光核拖入插槽，松手接通。"};
inline constexpr const char* PlayWin[]={"三颗种子齐了 · 珊瑚花火绽放","声呐追踪完成 · 鱼群汇流","接电成功 · 沉没信标已唤醒"};
struct OceanPlay {
 int mode=-1, next=0, last=-1, grab=-1;
 unsigned collected=0, finished=0;
 bool armed=false, won=false;
 float clock=0, flash=0, missing=0;
 XrVector3f cell{}, offset{};
 bool Running()const{return mode>=0;}
 int Count()const{return mode==0?int(collected&1)+int((collected>>1)&1)+int((collected>>2)&1):next;}
 int Sum()const{return int(finished&1)+int((finished>>1)&1)+int((finished>>2)&1);}
 void CancelGrab(){grab=-1;missing=0;}
 void Hide(){CancelGrab();mode=-1;}
 void Start(OceanArea area){mode=int(area);next=0;last=-1;armed=won=false;collected=0;clock=flash=0;CancelGrab();cell=PlayPlaces[2][0];}
 void Step(float dt){if(!Running()||!std::isfinite(dt)||dt<=0)return;const float step=std::min(dt,.05f);clock+=step;flash=std::max(0.f,flash-step);}
 bool Visible(int slot)const{return Running()&&PlayIndex(slot)&&(mode!=2||slot!=2)&&!(mode==2&&slot==0&&won);}
 bool Hit(int slot)const{
  if(!Visible(slot)||won||grab>=0)return false;
  if(mode==0)return !(collected&(1u<<slot));
  if(mode==1)return slot==next;
  return slot==(armed?1:0);
 }
 bool Marked(int slot)const{return Visible(slot)&&(mode==0?bool(collected&(1u<<slot)):mode==1?slot<next:won);}
 XrVector3f Local(int slot)const{
  if(!Visible(slot))return {};
  if(mode==2&&slot==0&&grab>=0)return cell;
  auto p=PlayPlaces[mode][slot];
  if(mode==0&&!(collected&(1u<<slot))){p.y+=.012f*std::sin(clock*2.4f+slot*1.7f);p.x+=.009f*std::sin(clock*1.5f+slot);}
  return p;
 }
 float Radius(int slot)const{return mode==1?.056f:mode==2&&slot==1?.058f:.047f;}
 bool Apply(int slot){
  if(!Hit(slot))return false;
  last=slot;flash=1;
  if(mode==0){collected|=1u<<slot;won=collected==7;}
  if(mode==1){++next;won=next==3;}
  if(mode==2){if(slot==0)armed=true;else won=true;}
  if(won)finished|=1u<<mode;
  return true;
 }
 bool BeginGrab(int hand,XrVector3f p){
  if(mode!=2||won||grab>=0||hand<0||hand>1||!PlayFinite(p)||PlayDistance2(p,PlayPlaces[2][0])>.095f*.095f)return false;
  grab=hand;missing=0;armed=false;auto a=PlayPlaces[2][0];cell=a;offset={a.x-p.x,a.y-p.y,a.z-p.z};return true;
 }
 void Carry(XrVector3f p){if(grab<0||!PlayFinite(p))return;missing=0;cell={std::clamp(p.x+offset.x,-.65f,.65f),std::clamp(p.y+offset.y,.09f,.65f),std::clamp(p.z+offset.z,.35f,.86f)};}
 bool NearSocket()const{return grab>=0&&PlayDistance2(cell,PlayPlaces[2][1])<=.086f*.086f;}
 bool Release(XrVector3f p){
  if(grab<0)return false;
  // An untracked release can never claim the dock.
  if(!PlayFinite(p)||missing>0){CancelGrab();return false;}
  Carry(p);const bool dock=NearSocket();CancelGrab();armed=dock;return dock;
 }
 void Lose(float dt){if(grab>=0&&std::isfinite(dt)&&(missing+=std::clamp(dt,0.f,.05f))>=.18f)CancelGrab();}
};
}
