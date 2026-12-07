#pragma once
#include "hi3d-Animation.h"
#include "hi3d-OceanMetadata.h"
namespace Tabletop::Contact {
using Vec=std::array<float,3>;
struct Box{Vec center,half;};
struct Motion{Vec offset{};V4 turn{0,0,0,1};};
inline Vec Add(Vec first,Vec second,float gain=1){for(int axis=0;axis<3;++axis)first[axis]+=second[axis]*gain;return first;}
inline float Length(Vec value){return std::sqrt(value[0]*value[0]+value[1]*value[1]+value[2]*value[2]);}
inline Box Shape(OceanMeta::Bounds bounds){return {{bounds.cx,bounds.cy,bounds.cz},{bounds.sx*.5f,bounds.sy*.5f,bounds.sz*.5f}};}
inline bool Valid(Motion value){float norm=0;for(float component:value.turn)norm+=component*component;return std::isfinite(norm)&&std::abs(norm-1)<.015f&&std::all_of(value.offset.begin(),value.offset.end(),[](float component){return std::isfinite(component);});}
inline float Arc(V4 first,V4 second){float dot=0,chord=0;for(int axis=0;axis<4;++axis)dot+=first[axis]*second[axis];for(int axis=0;axis<4;++axis){float delta=first[axis]-(dot<0?-second[axis]:second[axis]);chord+=delta*delta;}return 4*std::asin(std::min(1.f,std::sqrt(chord)*.5f));}
inline Box At(Box base,Motion motion){Box result{Add(base.center,motion.offset),{}};XrQuaternionf turn{motion.turn[0],motion.turn[1],motion.turn[2],motion.turn[3]};XrVector3f axes[]={{base.half[0],0,0},{0,base.half[1],0},{0,0,base.half[2]}};
 for(auto basis:axes){XrVector3f out;XrQuaternionf_RotateVector3f(&out,&turn,&basis);result.half=Add(result.half,{std::abs(out.x),std::abs(out.y),std::abs(out.z)});}return result;}
struct Hit{float time=1;int axis=-1;bool inside=false;};
inline Hit Sweep(Box body,Vec delta,Box solid){float entry=-INFINITY,exit=INFINITY,minDepth=INFINITY;int entryAxis=-1,escape=-1;bool inside=true;
 for(int axis=0;axis<3;++axis){float rel=body.center[axis]-solid.center[axis],radius=body.half[axis]+solid.half[axis],depth=radius-std::abs(rel);if(depth<minDepth){minDepth=depth;escape=axis;}inside&=depth>0;
  if(std::abs(delta[axis])<1e-10f){if(depth<=0)return {};continue;}
  float first=(-radius-rel)/delta[axis],last=(radius-rel)/delta[axis];if(first>last)std::swap(first,last);if(first>entry){entry=first;entryAxis=axis;}exit=std::min(exit,last);}
 if(inside){float side=body.center[escape]-solid.center[escape];if(side*delta[escape]<0)return {0,escape,true};return {1,-1,true};}
 return entryAxis>=0&&entry>=0&&entry<1&&entry<exit?Hit{entry,entryAxis,false}:Hit{};}
inline bool Overlap(Box first,Box second){for(int axis=0;axis<3;++axis)if(std::abs(first.center[axis]-second.center[axis])>=first.half[axis]+second.half[axis])return false;return true;}
template<class Visit>bool ClearSegment(Vec origin,Vec delta,Visit visit){bool clear=true;Box point{origin,{}};visit([&](Box solid){if(!clear)return;auto hit=Sweep(point,delta,solid);if(hit.inside||(hit.axis>=0&&hit.time<.999f))clear=false;});return clear;}
template<class Emit>void RestPocket(Box seat,Box solid,Emit emit){if(!Overlap(seat,solid)){emit(solid);return;}Vec lower=Add(solid.center,solid.half,-1),upper=Add(solid.center,solid.half);
 auto slice=[&](Vec low,Vec high){Box part{};for(int axis=0;axis<3;++axis){part.center[axis]=(high[axis]+low[axis])*.5f;part.half[axis]=(high[axis]-low[axis])*.5f;if(part.half[axis]<1e-6f)return;}emit(part);};
 for(int axis=0;axis<3;++axis){float margin=std::max(.00002f,seat.half[axis]*.0008f);float low=seat.center[axis]-seat.half[axis]-margin,high=seat.center[axis]+seat.half[axis]+margin;
  if(lower[axis]<low){auto end=upper;end[axis]=low;slice(lower,end);lower[axis]=low;}if(upper[axis]>high){auto start=lower;start[axis]=high;slice(start,upper);upper[axis]=high;}}}
struct IgnoreStep{void operator()(Motion)const{}};
template<class Visit,class Record=IgnoreStep> Motion Resolve(Box base,Motion from,Motion to,Visit visit,bool& limited,Record record={}){
 limited=false;if(!Valid(to)||!Valid(from)){limited=true;return from;}Box current=At(base,from);auto remaining=Add(to.offset,from.offset,-1);Motion accepted=from;
 for(int pass=0;pass<3&&Length(remaining)>1e-8f;++pass){Hit nearest;visit([&](Box solid){auto hit=Sweep(current,remaining,solid);if(hit.axis>=0&&hit.time<nearest.time)nearest=hit;});
  const float travel=nearest.axis<0?1.f:std::max(0.f,nearest.time-std::max(.0001f,2e-6f/std::max(1e-10f,std::abs(remaining[nearest.axis]))));accepted.offset=Add(accepted.offset,remaining,travel);current.center=Add(base.center,accepted.offset);
  record(accepted);if(nearest.axis<0)break;limited=true;for(float& component:remaining)component*=1-travel;remaining[nearest.axis]=0;}
 if(from.turn!=to.turn){const float radius=Length(base.half),angle=Arc(from.turn,to.turn);
  XrQuaternionf destination{to.turn[0],to.turn[1],to.turn[2],to.turn[3]},inverse{-from.turn[0],-from.turn[1],-from.turn[2],from.turn[3]},relative;XrQuaternionf_Multiply(&relative,&destination,&inverse);Vec axisVector{relative.x,relative.y,relative.z};float axisLength=Length(axisVector);
  auto clear=[&](float fraction){float sine=std::sin(.25f*angle*fraction);float pad=2*radius*sine*sine;Box envelope=At(base,{accepted.offset,Interpolate(from.turn,to.turn,fraction,true)});for(int axis=0;axis<3;++axis){float unit=axisVector[axis]/std::max(axisLength,1e-10f);envelope.half[axis]=std::max(envelope.half[axis],current.half[axis])+pad*std::sqrt(std::max(0.f,1-unit*unit));}bool ok=true;visit([&](Box solid){if(Overlap(envelope,solid))ok=false;});return ok;};
  float fraction=1;if(angle>1e-5f&&!clear(1)){limited=true;float low=0,high=1;for(int count=0;count<8;++count){float mid=(low+high)*.5f;if(clear(mid))low=mid;else high=mid;}fraction=low;}accepted.turn=Interpolate(from.turn,to.turn,fraction,true);}
 record(accepted);return accepted;}
struct Trail{
 std::vector<Motion> points;
 void Record(Motion previous,Motion current,float spacing){if(points.empty())points.push_back(previous);if(Length(Add(points.back().offset,current.offset,-1))<spacing*.001f&&Arc(points.back().turn,current.turn)<.0009f)return;
  if(points.size()>1&&current.turn==points.back().turn&&current.turn==points[points.size()-2].turn){auto first=Add(points.back().offset,points[points.size()-2].offset,-1),second=Add(current.offset,points.back().offset,-1);float product=Length(first)*Length(second);if(product>1e-12f&&first[0]*second[0]+first[1]*second[1]+first[2]*second[2]>product*.999999f){points.back()=current;return;}}
  if(points.size()>=8192){size_t write=1;for(size_t read=2;read<points.size();read+=2)points[write++]=points[read];points.resize(write);}points.push_back(current);}
 Motion Next(Motion current,float dt,float speed){while(points.size()>1&&Length(Add(current.offset,points.back().offset,-1))<speed*.002f&&Arc(current.turn,points.back().turn)<.016f)points.pop_back();Motion target=points.empty()?Motion{}:points.back();float distance=Length(Add(target.offset,current.offset,-1)),angle=Arc(current.turn,target.turn);float ratio=std::min({1.f,speed*dt/std::max(distance,1e-6f),3.5f*dt/std::max(angle,1e-6f)});return {Add(current.offset,Add(target.offset,current.offset,-1),ratio),Interpolate(current.turn,target.turn,ratio,true)};}
};
struct BlockedReturn{float elapsed=0;bool Step(bool blocked,Motion before,Motion after,float dt,float epsilon){bool still=Length(Add(before.offset,after.offset,-1))<epsilon&&Arc(before.turn,after.turn)<.002f;elapsed=blocked&&still?elapsed+dt:0;if(elapsed<1.2f)return false;elapsed=0;return true;}};
}
#include "hi3d-ContactData.h"
