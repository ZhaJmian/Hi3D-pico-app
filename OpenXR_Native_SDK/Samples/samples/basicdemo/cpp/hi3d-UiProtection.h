#pragma once
#include <openxr/openxr.h>
#include "xr_linear.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <vector>
namespace UiSafe {
struct Node {int parent;XrMatrix4x4f local;};
struct Group {int node;XrVector3f min,max;};
struct Data {const Node* nodes;size_t nodeCount;const Group* groups;size_t groupCount;};
struct Box {std::array<XrVector3f,8> points;};
// Eye motion is not geometry motion. Reuse exact scene bounds until the world
// pose, scale or animation revision changes; stereo overlap still runs each frame.
struct BoundsCache {
 bool valid=false;uint64_t revision=0;XrPosef pose{};XrVector3f scale{};std::vector<Box> boxes;
 template<class Compute> const std::vector<Box>& Read(uint64_t rev,XrPosef p,XrVector3f s,Compute compute){
  auto same3=[](XrVector3f a,XrVector3f b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
  bool same=valid&&revision==rev&&same3(pose.position,p.position)&&same3(scale,s)&&pose.orientation.x==p.orientation.x&&pose.orientation.y==p.orientation.y&&pose.orientation.z==p.orientation.z&&pose.orientation.w==p.orientation.w;
  if(!same){boxes=compute();revision=rev;pose=p;scale=s;valid=true;}return boxes;
 }
};
inline XrVector3f Add(XrVector3f a,XrVector3f b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline XrVector3f Sub(XrVector3f a,XrVector3f b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline XrVector3f Rotate(XrQuaternionf q,XrVector3f v){XrVector3f o;XrQuaternionf_RotateVector3f(&o,&q,&v);return o;}
inline XrQuaternionf Yaw(float a){return {0,std::sin(a/2),0,std::cos(a/2)};}
inline Box FromMinMax(XrVector3f lo,XrVector3f hi){Box b;for(int i=0;i<8;++i)b.points[i]={i&1?hi.x:lo.x,i&2?hi.y:lo.y,i&4?hi.z:lo.z};return b;}
inline std::vector<Box> ProtectedBoxes(const Data& data,const std::vector<XrMatrix4x4f>* locals,XrPosef pose,XrVector3f scale,bool orientedSingle=false){
 std::vector<XrMatrix4x4f> world(data.nodeCount);std::vector<bool> done(data.nodeCount,false);
 XrMatrix4x4f model;XrMatrix4x4f_CreateTranslationRotationScale(&model,&pose.position,&pose.orientation,&scale);
 std::function<void(size_t)> resolve=[&](size_t i){if(done[i])return;const auto& n=data.nodes[i];const auto& local=locals?locals->at(i):n.local;if(n.parent>=0){resolve(size_t(n.parent));XrMatrix4x4f_Multiply(&world[i],&world[n.parent],&local);}else XrMatrix4x4f_Multiply(&world[i],&model,&local);done[i]=true;};
 // The baked town is one mesh: keep its oriented box, so a diagonal turn
 // does not reserve the empty corners of a new world-axis-aligned cube.
 if(orientedSingle&&data.groupCount==1){
  const auto& g=data.groups[0];resolve(size_t(g.node));const auto& m=world[g.node];
  float margin[3];for(int i=0;i<3;++i){const float* a=m.m+i*4;const float norm=std::sqrt(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]);margin[i]=.025f/std::max(.001f,norm);}
  const XrVector3f grow{margin[0],margin[1],margin[2]};auto box=FromMinMax(Sub(g.min,grow),Add(g.max,grow));
  for(auto& v:box.points){auto local=v;XrMatrix4x4f_TransformVector3f(&v,&m,&local);}return {box};
 }
 float inf=std::numeric_limits<float>::infinity();std::vector<XrVector3f> lows(data.nodeCount,{inf,inf,inf}),highs(data.nodeCount,{-inf,-inf,-inf});std::vector<bool> used(data.nodeCount,false);
 for(size_t i=0;i<data.groupCount;++i){auto& g=data.groups[i];resolve(size_t(g.node));int root=g.node;while(data.nodes[root].parent>=0)root=data.nodes[root].parent;used[root]=true;auto& lo=lows[root];auto& hi=highs[root];auto box=FromMinMax(g.min,g.max);for(auto p:box.points){XrVector3f v;XrMatrix4x4f_TransformVector3f(&v,&world[g.node],&p);lo.x=std::min(lo.x,v.x);lo.y=std::min(lo.y,v.y);lo.z=std::min(lo.z,v.z);hi.x=std::max(hi.x,v.x);hi.y=std::max(hi.y,v.y);hi.z=std::max(hi.z,v.z);}}
 // Include model-associated outlines and conservative numeric/rendering tolerance.
 std::vector<Box> boxes;constexpr float pad=.025f;for(size_t i=0;i<data.nodeCount;++i)if(used[i])boxes.push_back(FromMinMax(Sub(lows[i],{pad,pad,pad}),Add(highs[i],{pad,pad,pad})));return boxes;
}
inline Box Bounds(const Data& data,const std::vector<XrMatrix4x4f>* locals,XrPosef pose,XrVector3f scale){
 auto boxes=ProtectedBoxes(data,locals,pose,scale);float inf=std::numeric_limits<float>::infinity();XrVector3f lo{inf,inf,inf},hi{-inf,-inf,-inf};
 for(const auto& b:boxes)for(auto v:b.points){lo.x=std::min(lo.x,v.x);lo.y=std::min(lo.y,v.y);lo.z=std::min(lo.z,v.z);hi.x=std::max(hi.x,v.x);hi.y=std::max(hi.y,v.y);hi.z=std::max(hi.z,v.z);}return FromMinMax(lo,hi);
}
struct Rect {float minX=1e20f,minY=1e20f,maxX=-1e20f,maxY=-1e20f;};
// Projection is in a basis facing the panel; ray overlap is independent of head
// rotation. Stereo positions are evaluated separately, including parallax.
inline int Project(const Box& box,XrVector3f eye,XrQuaternionf basis,Rect& r){
 XrQuaternionf inverse{-basis.x,-basis.y,-basis.z,basis.w};int front=0;std::array<XrVector3f,8> vertices;
 auto include=[&](XrVector3f v){float x=v.x/-v.z,y=v.y/-v.z;r.minX=std::min(r.minX,x);r.maxX=std::max(r.maxX,x);r.minY=std::min(r.minY,y);r.maxY=std::max(r.maxY,y);};
 for(size_t i=0;i<8;++i){auto v=vertices[i]=Rotate(inverse,Sub(box.points[i],eye));if(v.z>-.025f)continue;++front;include(v);}
 if(front&&front<8)for(int a=0;a<8;++a)for(int axis:{1,2,4}){int b=a^axis;if(a>=b)continue;auto p=vertices[a],q=vertices[b];if((p.z<=-.025f)==(q.z<=-.025f))continue;float t=(-.025f-p.z)/(q.z-p.z);include({p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,-.025f});}
 return front?2:0;
}
struct Footprint {float left,right,bottom,top;};
inline Footprint Square(float size){return {-size/2,size/2,-size/2,size/2};}
inline Footprint Padded(Footprint r,float d){return {r.left-d,r.right+d,r.bottom-d,r.top+d};}
inline Box PanelBox(XrPosef pose,Footprint r){Box b;for(int i=0;i<8;++i)b.points[i]=Add(pose.position,Rotate(pose.orientation,{i&1?r.right:r.left,i&2?r.top:r.bottom,0}));return b;}
inline Box PanelBox(XrPosef pose,float size){return PanelBox(pose,Square(size));}
inline bool Clear(XrPosef panel,Footprint size,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes){
 for(auto eye:eyes){Rect p;if(Project(PanelBox(panel,size),eye,panel.orientation,p)!=2)return false;
  for(const auto& box:scene){Rect s;int result=Project(box,eye,panel.orientation,s);if(result==0)continue;if(result==1)return false;constexpr float gap=.025f;
   if(p.minX<s.maxX+gap&&p.maxX>s.minX-gap&&p.minY<s.maxY+gap&&p.maxY>s.minY-gap)return false;
  }}return true;
}
inline bool Clear(XrPosef panel,float size,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes){return Clear(panel,Square(size),scene,eyes);}
inline float Distance(XrVector3f a,XrVector3f b){auto d=Sub(a,b);return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);}
inline XrPosef DockPose(XrPosef head,float degrees=-36.f,float height=-.20f,float depth=.74f){
 auto forward=Rotate(head.orientation,{0,0,-1});
 auto orientation=Yaw(std::atan2(-forward.x,-forward.z)+degrees*3.14159265358979323846f/180.f);
 return {orientation,Add(head.position,Rotate(orientation,{0,height,-depth}))};
}
inline bool Choose(XrPosef& panel,float size,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes,XrPosef head){
 if(Clear(panel,size,scene,eyes))return true;
 for(float depth:{.74f,1.0f,1.25f})for(float height:{-.20f,.18f,.50f}){
  for(float degrees:{-36.f,36.f,-48.f,48.f,-60.f,60.f,-75.f,75.f,-86.f,86.f,-108.f,108.f,-140.f,140.f}){
   auto candidate=DockPose(head,degrees,height,depth);
   if(Clear(candidate,size+.08f,scene,eyes)){panel=candidate;return true;}
  }
 }
 return false;
}
// Search just around the tabletop bearing. The automatic dock stays inside a
// reachable band; head rotation by itself is never a command to move it.
inline XrPosef AimAtTable(XrPosef viewer,XrVector3f table){
 auto d=Sub(table,viewer.position),f=Rotate(viewer.orientation,{0,0,-1});
 const float range=std::hypot(d.x,d.z),heading=std::hypot(f.x,f.z);
 if(range>.30f&&std::isfinite(range)&&(heading<.03f||d.x*f.x+d.z*f.z>.39f*range*heading))viewer.orientation=Yaw(std::atan2(-d.x,-d.z));
 return viewer;
}
inline XrPosef NearSeed(XrPosef viewer,XrVector3f table){return DockPose(AimAtTable(viewer,table),-27.f,-.25f,.55f);}
inline bool ChooseNear(XrPosef& result,Footprint footprint,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes,XrPosef viewer,XrVector3f table){
 const auto base=AimAtTable(viewer,table);
 auto place=[&](float angle,float depth,float y){auto candidate=DockPose(base,angle,y,depth);
  if(!Clear(candidate,Padded(footprint,.008f),scene,eyes))return false;
  result=candidate;return true;};
 for(float depth:{.55f,.62f,.69f})for(float angle:{-27.f,27.f,-34.f,34.f,-44.f,44.f,0.f,-16.f,16.f,-55.f,55.f})
  for(float y:{-.25f,-.36f,-.14f,-.45f,.03f})if(place(angle,depth,y))return true;
 // Tall or wide scenes can occupy every low slot. Try just above the scene
 // while staying within the same reach budget.
 for(float y:{.12f,.23f,.29f})for(float depth:{.55f,.62f,.69f})
  for(float angle:{-27.f,27.f,0.f,-38.f,38.f,-48.f,48.f,-55.f,55.f})if(place(angle,depth,y))return true;
 // The widest layouts may need a near side slot beyond the usual viewing angle.
 for(float angle:{-62.f,62.f,-68.f,68.f,-74.f,74.f,-80.f,80.f})for(float depth:{.56f,.66f})
  for(float y:{-.24f,-.35f,-.13f,.12f,.25f})if(place(angle,depth,y))return true;
 return false;
}
// A scene-owned dock: gaze/head rotation never becomes a placement command.
// Collision suppresses both drawing and picking immediately. Relocation waits
// for persistence and uses extra clearance, avoiding boundary chatter.
struct Placement {
 XrPosef reference{{0,0,0,1},{0,1.6f,0}};bool visible=true,placed=false;
 float relocateTime=0,clearTime=0;
 XrVector3f lastEye{};float settled=0,cooldown=0;bool sampled=false;
 void Reset(XrPosef head){reference=head;visible=true;placed=false;relocateTime=clearTime=settled=cooldown=0;sampled=false;}
 template<class Check,class Find>
 bool UpdateNearWith(XrPosef& panel,Footprint footprint,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes,XrVector3f table,float dt,bool manual,Check check,Find find){
  auto eye=Add(eyes[0],eyes[1]);eye={eye.x*.5f,eye.y*.5f,eye.z*.5f};
  if(!sampled||Distance(eye,lastEye)>.018f){lastEye=eye;settled=0;sampled=true;}else settled+=dt;
  cooldown=std::max(0.f,cooldown-dt);
  auto next=panel;const bool was=visible;
  const bool clear=check(panel,footprint,scene,eyes);
  const bool tooFar=!manual&&Distance(panel.position,eye)>.88f;
  if(clear){clearTime+=dt;visible=was||clearTime>=.09f;}else{clearTime=0;visible=false;}
  relocateTime=clear&&!tooFar?0:relocateTime+dt;
  if((!placed||(!manual&&relocateTime>=.30f&&settled>=.27f&&cooldown==0))&&(!clear||tooFar)){
   const XrPosef viewer{reference.orientation,eye};
   if(find(next,footprint,scene,eyes,viewer,table)){visible=true;relocateTime=0;clearTime=.09f;cooldown=.85f;}
   else cooldown=.38f;
  }
  const bool moved=Distance(panel.position,next.position)>.001f;
  panel=next;placed=true;return moved||visible!=was;
 }
 bool UpdateNear(XrPosef& panel,Footprint footprint,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes,XrVector3f table,float dt,bool manual){
  return UpdateNearWith(panel,footprint,scene,eyes,table,dt,manual,
   [](XrPosef p,Footprint f,const auto& s,const auto& e){return Clear(p,f,s,e);},ChooseNear);
 }
 bool Update(XrPosef& panel,float size,const std::vector<Box>& scene,const std::array<XrVector3f,2>& eyes,float dt){
  auto eye=Add(eyes[0],eyes[1]);eye={eye.x*.5f,eye.y*.5f,eye.z*.5f};
  auto motion=Sub(eye,lastEye);float movement=motion.x*motion.x+motion.y*motion.y+motion.z*motion.z;
  if(!sampled||movement>.015f*.015f){lastEye=eye;settled=0;sampled=true;}else settled+=dt;
  cooldown=std::max(0.f,cooldown-dt);
  XrPosef next=panel;bool wasVisible=visible;visible=false;
  if(Clear(next,size,scene,eyes)){clearTime+=dt;relocateTime=0;visible=wasVisible||clearTime>=.10f;}
  else {clearTime=0;relocateTime+=dt;
   // Never chase the user while they move. Relocate at most once per 1.5s,
   // after both a persistent conflict and a settled eye position.
   if(!placed||(relocateTime>=.45f&&settled>=.35f&&cooldown<=0)){visible=Choose(next,size,scene,eyes,reference);if(visible){relocateTime=0;clearTime=.10f;cooldown=1.5f;}}
  }
  auto d=Sub(next.position,panel.position);bool moved=d.x*d.x+d.y*d.y+d.z*d.z>.000001f;
  panel=next;placed=true;return moved||visible!=wasVisible;
 }
};
}
