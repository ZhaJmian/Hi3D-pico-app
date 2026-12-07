#pragma once
#include <openxr/openxr.h>
#include "xr_linear.h"
#include "hi3d-TabletopState.h"
#include <limits>
#include <cstring>
#include "tiny_gltf.h"
#include <array>
#include <map>
#include <cmath>
#include <stdexcept>
namespace Tabletop {
using V4=std::array<float,4>;
inline V4 Interpolate(V4 a,V4 b,float t,bool quat){
 if(quat){float dot=0;for(int i=0;i<4;++i)dot+=a[i]*b[i];if(dot<0){dot=-dot;for(float& x:b)x=-x;}
  if(dot<.9995f){float angle=std::acos(std::clamp(dot,-1.f,1.f)),s=std::sin(angle),u=std::sin((1-t)*angle)/s,v=std::sin(t*angle)/s;for(int i=0;i<4;++i)a[i]=u*a[i]+v*b[i];return a;}}
 for(int i=0;i<4;++i)a[i]+=(b[i]-a[i])*t;
 if(quat){float n=0;for(float x:a)n+=x*x;n=std::sqrt(n);for(float& x:a)x/=std::max(n,.000001f);}return a;
}
struct Pose {V4 p{0,0,0,0},q{0,0,0,1},s{1,1,1,0};};
inline void BendJoint(Pose& pose,float pitch,float roll){
 XrQuaternionf x{std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)},z{0,0,std::sin(roll*.5f),std::cos(roll*.5f)},delta{},out{};
 XrQuaternionf base{pose.q[0],pose.q[1],pose.q[2],pose.q[3]};
 XrQuaternionf_Multiply(&delta,&x,&z);XrQuaternionf_Multiply(&out,&base,&delta);pose.q={out.x,out.y,out.z,out.w};
}
inline void YawJoint(Pose& pose,float angle){
 XrQuaternionf delta{0,std::sin(angle*.5f),0,std::cos(angle*.5f)},base{pose.q[0],pose.q[1],pose.q[2],pose.q[3]},out{};
 XrQuaternionf_Multiply(&out,&base,&delta);pose.q={out.x,out.y,out.z,out.w};
}
struct Channel {int node=0,path=0;bool step=false;std::vector<float> times;std::vector<V4> values;
 V4 Sample(float t)const{if(times.empty())return {};if(t<=times.front())return values.front();if(t>=times.back())return values.back();auto k=size_t(std::upper_bound(times.begin(),times.end(),t)-times.begin()-1);float u=step?0:(t-times[k])/(times[k+1]-times[k]);return Interpolate(values[k],values[k+1],u,path==1);}
};
struct Clip {std::string name,root;float duration=0;std::vector<Channel> channels;};
class Animation {
 public:
 std::vector<Pose> bind,current,restStart;std::vector<bool> matrix;std::vector<XrMatrix4x4f> original;
 std::vector<Clip> clips;float clock=0,rest=0;bool collecting=false;std::map<std::string,float> active;
 uint64_t hi3dPoseRevision=0;
 static float Scalar(const tinygltf::Model& m,int ai,size_t i,int c){const auto& a=m.accessors.at(ai);const auto& bv=m.bufferViews.at(a.bufferView);const auto& b=m.buffers.at(bv.buffer).data;float x;memcpy(&x,b.data()+bv.byteOffset+a.byteOffset+i*a.ByteStride(bv)+c*4,4);return x;}
 explicit Animation(const tinygltf::Model& m){
  for(const auto& n:m.nodes){Pose p;for(size_t i=0;i<n.translation.size();++i)p.p[i]=float(n.translation[i]);for(size_t i=0;i<n.rotation.size();++i)p.q[i]=float(n.rotation[i]);for(size_t i=0;i<n.scale.size();++i)p.s[i]=float(n.scale[i]);bind.push_back(p);matrix.push_back(!n.matrix.empty());XrMatrix4x4f mat;XrMatrix4x4f_CreateIdentity(&mat);for(size_t i=0;i<n.matrix.size();++i)mat.m[i]=float(n.matrix[i]);original.push_back(mat);}
  for(const auto& a:m.animations){Clip clip;clip.name=a.name;clip.root=a.name.substr(0,a.name.rfind('_'));
   for(const auto& ch:a.channels){const auto& s=a.samplers.at(ch.sampler);if(s.interpolation!="LINEAR"&&s.interpolation!="STEP")throw std::runtime_error("Unsupported animation interpolation: "+s.interpolation);Channel c;c.node=ch.target_node;c.path=ch.target_path=="translation"?0:ch.target_path=="rotation"?1:ch.target_path=="scale"?2:-1;if(c.path<0)throw std::runtime_error("Unsupported animation path");c.step=s.interpolation=="STEP";const auto& ti=m.accessors.at(s.input);for(size_t k=0;k<ti.count;++k){float t=Scalar(m,s.input,k,0);c.times.push_back(t);V4 v{};for(int z=0;z<(c.path==1?4:3);++z)v[z]=Scalar(m,s.output,k,z);c.values.push_back(v);clip.duration=std::max(clip.duration,t);}clip.channels.push_back(std::move(c));}
   clips.push_back(std::move(clip));
  }current=bind;
 }
 void Trigger(int group){const std::string prefix=group==0?"Whale":group==1?"Jellyfish":group==2?"Submarine":"Crab";for(const auto& c:clips)if(c.name.find(prefix)==0&&c.name.find(group==0?"_Awaken":group==1?"_Bloom":group==2?"_Launch":"_Salute")!=std::string::npos)active[c.name]=clock;}
 void Reset(){clock=rest=0;collecting=false;active.clear();current=bind;}
 void BeginRest(){restStart=current;rest=0;collecting=true;active.clear();}
 template<class Model> void Update(float dt,Model& model){
  if(collecting){rest=std::min(1.1f,rest+dt);float k=Ease(rest/1.1f);for(size_t i=0;i<current.size();++i){current[i].p=Interpolate(restStart[i].p,bind[i].p,k,false);current[i].q=Interpolate(restStart[i].q,bind[i].q,k,true);current[i].s=Interpolate(restStart[i].s,bind[i].s,k,false);}}
  else{
   clock+=dt;current=bind;
   for(const auto& c:clips)if(c.name.size()>=5&&c.name.substr(c.name.size()-5)=="_Idle")Apply(c,c.duration>0?std::fmod(clock,c.duration):0,1);
   for(const auto& c:clips){auto a=active.find(c.name);if(a==active.end()||c.name.find("_Idle")!=std::string::npos)continue;float t=clock-a->second;if(t>c.duration)continue;float w=std::min(Ease(t/.7f),Ease((c.duration-t)/.7f));Apply(c,t,w);}
   for(auto a=active.begin();a!=active.end();){float duration=0;for(const auto& c:clips)if(c.name==a->first)duration=std::max(duration,c.duration);if(clock-a->second>duration)a=active.erase(a);else ++a;}
  }
  Flush(model);
 }
 template<class Model> void Flush(Model& model){
  ++hi3dPoseRevision;
  auto m=model.GetPbrModel(model.GetDefaultGLTFModelHandle());auto& inst=model.GetModelInstance(model.GetDefaultGLTFModelInstanceHandle());
  for(size_t i=0;i<current.size();++i){auto id=m->GltfNodes.at(i);if(id==std::numeric_limits<uint16_t>::max())continue;XrMatrix4x4f mat=original[i];if(!matrix[i]){const auto& p=current[i];XrVector3f pos{p.p[0],p.p[1],p.p[2]},s{p.s[0],p.s[1],p.s[2]};XrQuaternionf q{p.q[0],p.q[1],p.q[2],p.q[3]};XrMatrix4x4f_CreateTranslationRotationScale(&mat,&pos,&q,&s);}inst.SetNodeTransform(id,mat);}
 }
 public:
 void Apply(const Clip& c,float t,float w){for(const auto& ch:c.channels){auto& p=current.at(ch.node);V4* v=ch.path==0?&p.p:ch.path==1?&p.q:&p.s;*v=Interpolate(*v,ch.Sample(t),w,ch.path==1);}}
};
}
