#pragma once
#include <openxr/openxr.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace Tabletop::Backdrop {
inline constexpr float Tau=6.283185307f;
inline XrVector3f Plus(XrVector3f a,XrVector3f b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline XrVector3f Times(XrVector3f a,float factor){return {a.x*factor,a.y*factor,a.z*factor};}
inline XrVector3f Cross(XrVector3f a,XrVector3f b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline XrVector3f Unit(XrVector3f a){return Times(a,1/std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z));}
inline XrColor4f Shade(XrColor4f color,float factor){return {color.r*factor,color.g*factor,color.b*factor,1};}
inline XrColor4f Tint(XrColor4f a,XrColor4f b,float mix){return {a.r+(b.r-a.r)*mix,a.g+(b.g-a.g)*mix,a.b+(b.b-a.b)*mix,1};}

struct Vertex {XrVector3f position;XrColor4f color;};
struct Model {
 std::vector<Vertex> vertices;
 std::vector<uint32_t> indices;
 void Tri(XrVector3f a,XrVector3f b,XrVector3f c,XrColor4f ca,XrColor4f cb,XrColor4f cc){
  a.y=std::max(.008f,a.y);b.y=std::max(.008f,b.y);c.y=std::max(.008f,c.y);
  auto id=uint32_t(vertices.size());vertices.insert(vertices.end(),{{a,ca},{b,cb},{c,cc}});indices.insert(indices.end(),{id,id+1,id+2});
 }
 void Quad(XrVector3f a,XrVector3f b,XrVector3f c,XrVector3f d,XrColor4f ca,XrColor4f cb){Tri(a,b,c,ca,ca,cb);Tri(a,c,d,ca,cb,cb);}
 void Spire(XrVector3f a,XrVector3f b,float lower,float upper,int sides,XrColor4f base,XrColor4f top,float skew=0){
  auto axis=Unit(Plus(b,Times(a,-1)));auto u=Unit(Cross(axis,std::abs(axis.y)>.8f?XrVector3f{0,0,1}:XrVector3f{0,1,0}));auto v=Cross(axis,u);
  for(int side=0;side<sides;++side){
   float p=Tau*side/sides+skew,q=Tau*(side+1)/sides+skew;
   auto radial=[&](float angle){return Plus(Times(u,std::cos(angle)),Times(v,std::sin(angle)));};
   auto left=radial(p),right=radial(q);auto al=Plus(a,Times(left,lower)),ar=Plus(a,Times(right,lower));
   auto bl=Plus(b,Times(left,upper)),br=Plus(b,Times(right,upper));
   float light=.70f+.28f*(.5f+.5f*std::sin(p+.87f));auto low=Shade(base,light),high=Shade(top,light);
   Quad(al,ar,br,bl,low,high);Tri(b,bl,br,top,high,high);
  }
 }
 void Jewel(XrVector3f at,XrVector3f scale,XrColor4f color){
  XrVector3f sides[]={ {scale.x,0,0},{0,0,scale.z},{-scale.x,0,0},{0,0,-scale.z} };
  for(int side=0;side<4;++side){auto a=Plus(at,sides[side]),b=Plus(at,sides[(side+1)%4]);auto shade=Shade(color,.58f+.12f*side);
   Tri(Plus(at,{0,scale.y,0}),a,b,color,shade,shade);Tri(Plus(at,{0,-scale.y,0}),b,a,Shade(color,.44f),shade,shade);}
 }
};

struct Random {
 uint32_t state=1907;
 float Next(){state=state*1664525u+1013904223u;return float(state>>8)/16777216.f;}
 float Between(float lo,float hi){return lo+(hi-lo)*Next();}
};
struct Area {Model structure,life;};
inline constexpr XrColor4f DeepRock{.016f,.042f,.063f,1}, BlueEdge{.051f,.163f,.204f,1};
inline constexpr XrColor4f Violet{.34f,.090f,.32f,1}, Vermilion{.44f,.146f,.098f,1}, Cyan{.09f,.51f,.61f,1}, Amber{.64f,.34f,.113f,1};

inline void Rock(Model& model,Random& random,float x,float z,float radius,float height){
 XrVector3f start{x,.018f,z},bend{x+random.Between(-.05f,.05f),height*.56f,z+random.Between(-.03f,.03f)},tip{x+random.Between(-.04f,.04f),height,z};
 float angle=random.Between(0,Tau);
 model.Spire(start,bend,radius,radius*.74f,6,DeepRock,Shade(BlueEdge,.56f),angle);
 model.Spire(bend,tip,radius*.74f,radius*.22f,6,Shade(BlueEdge,.56f),BlueEdge,angle);
}
inline void Coral(Model& model,Random& random,XrVector3f start,float size,XrColor4f color){
 auto root=Shade(color,.33f),highlight=Tint(color,{.71f,.39f,.45f,1},.28f);
 auto fork=Plus(start,{size*.07f,size*.41f,-size*.07f});
 model.Spire(start,fork,size*.040f,size*.028f,5,root,color);
 for(int index=0;index<5;++index){
  float side=float(index-2)*.25f;float depth=random.Between(-.12f,.12f)*size;
  XrVector3f middle=Plus(fork,{side*size*.53f,size*random.Between(.19f,.28f),depth});
  XrVector3f end=Plus(middle,{side*size*.55f,size*random.Between(.17f,.34f),depth*.4f});
  model.Spire(fork,middle,size*.025f,size*.016f,5,root,color);
  model.Spire(middle,end,size*.016f,size*.005f,5,color,highlight);
  for(int twig=0;twig<2;++twig){float sign=twig?1.f:-1.f;
   auto tip=Plus(middle,{size*sign*random.Between(.079f,.17f),size*random.Between(.12f,.23f),size*random.Between(-.08f,.08f)});
   model.Spire(middle,tip,size*.011f,size*.003f,4,color,highlight);}
 }
}
inline void Frond(Model& model,XrVector3f root,float tall,float lean,XrColor4f color){
 XrVector3f oldLeft=root,oldRight=Plus(root,{.012f,0,0});
 for(int segment=1;segment<=7;++segment){float t=segment/7.f;float width=.024f*std::sin((.085f+t*.91f)*Tau*.5f);
  auto center=Plus(root,{lean*t+.018f*std::sin(t*Tau),tall*t,.032f*std::sin(t*Tau*.8f)});
  auto left=Plus(center,{-width,0,-.009f}),right=Plus(center,{width,0,.009f});
  model.Quad(oldLeft,oldRight,right,left,Shade(color,.35f+.52f*t),Shade(color,.48f+.52f*t));oldLeft=left;oldRight=right;
 }
}
inline void Fish(Model& model,XrVector3f c,float size,XrColor4f color){
 auto p=[&](float x,float y,float z){return Plus(c,{x*size,y*size,z*size});};
 auto snout=p(.56f,0,0),tail=p(-.36f,0,0);XrVector3f points[]={p(.04f,.22f,0),p(.07f,0,.16f),p(.02f,-.16f,0),p(.07f,0,-.16f)};
 for(int index=0;index<4;++index){auto a=points[index],b=points[(index+1)%4];auto shade=Shade(color,index<2?.9f:.6f);
  model.Tri(snout,a,b,color,shade,shade);model.Tri(tail,b,a,Shade(color,.55f),shade,shade);}
 model.Tri(tail,p(-.70f,.22f,.01f),p(-.70f,-.20f,-.01f),color,Shade(color,.58f),Shade(color,.60f));
 model.Tri(points[0],p(-.17f,.29f,0),tail,color,Shade(color,.58f),Shade(color,.60f));
}
inline Area Garden(){
 Area area;Random random{61273};
 for(int index=0;index<16;++index){int side=index%2?1:-1;float x=side*random.Between(.35f,.88f),z=random.Between(-1.43f,-1.06f),height=random.Between(.12f,.29f);
  Rock(area.structure,random,x,z,random.Between(.064f,.14f),height);
  if(index%3)Coral(area.structure,random,{x,height*.65f,z+.055f},random.Between(.17f,.36f),index%4?Violet:Vermilion);
  else for(int leaf=0;leaf<5;++leaf)Frond(area.structure,{x+.018f*leaf,height*.76f,z+.028f},random.Between(.23f,.42f),random.Between(-.06f,.09f),{.054f,.32f,.29f,1});
 }
 for(int index=0;index<48;++index){float a=random.Between(0,Tau),span=random.Between(.36f,.80f);float x=span*std::cos(a);
  if(std::abs(x)<.27f)x+=x>0?.29f:-.29f;float size=random.Between(.0023f,.0060f);
  area.life.Jewel({x,random.Between(.29f,.67f),-1.24f+.16f*std::sin(a)},{size,size*1.45f,size},index%3?Cyan:Violet);}
 return area;
}
inline Area Trench(){
 Area area;Random random{78541};
 for(int index=0;index<19;++index){float x=(index%2?1.f:-1.f)*random.Between(.31f,.89f),z=random.Between(-1.62f,-1.16f),height=random.Between(.14f,.68f);
  Rock(area.structure,random,x,z,random.Between(.077f,.16f),height);
  for(int stripe=0;stripe<3;++stripe){float y=height*(.19f+stripe*.11f);area.structure.Spire({x,y,z},{x+.006f,y+.018f,z},.067f-stripe*.010f,.051f-stripe*.008f,5,DeepRock,Shade(BlueEdge,.84f),1.1f);}
 }
 for(int group=0;group<3;++group)for(int index=0;index<26;++index){float t=random.Next();float x=(t-.5f)*.84f+group*.17f-.17f,y=.34f+group*.12f+.11f*std::sin(t*Tau*.65f)+random.Between(-.06f,.06f);
  Fish(area.life,{x,y,-1.31f-group*.115f+random.Between(-.10f,.10f)},random.Between(.018f,.045f),Tint({.07f,.27f,.35f,1},Cyan,random.Next()));}
 return area;
}
inline void Tower(Model& model,float x,float z,float width,float height,bool beacon){
 auto point=[&](float y){return XrVector3f{x,y,z};};
 auto brass=Shade(Amber,.54f),metal=XrColor4f{.030f,.101f,.137f,1};
 model.Spire(point(.025f),point(.10f),width*1.29f,width,8,DeepRock,metal);
 model.Spire(point(.10f),point(height*.76f),width,width*.78f,8,metal,Shade(BlueEdge,.81f));
 model.Spire(point(height*.74f),point(height*.80f),width*.87f,width*.89f,8,metal,brass);
 model.Spire(point(height*.80f),point(height*.92f),width*.48f,width*.47f,8,metal,BlueEdge);
 model.Spire(point(height*.92f),point(height),width*.49f,.005f,8,Shade(BlueEdge,.62f),brass);
 for(int index=0;index<7;++index){float floor=.18f+float(index)*.058f;if(floor>height*.67f)break;
  for(float side:{-1.f,1.f})model.Jewel({x+side*width*.35f,floor,z+width*.84f},{width*.115f,width*.23f,.006f},beacon?Amber:Shade(Cyan,.64f));}
}
inline Area Beacon(){
 Area area;Random random{40891};
 for(int side:{-1,1}){
  for(int index=0;index<5;++index){float x=side*(.38f+.108f*index),z=-1.47f+.069f*index;
   float height=index==1?.81f:random.Between(.30f,.60f);Tower(area.structure,x,z,index==1?.081f:.051f,height,index==1);
   Rock(area.structure,random,x,z+.057f,.091f,.11f);
  }
  float x=side*.488f,z=-1.397f;
  area.life.Jewel({x,.855f,z},{.017f,.029f,.017f},Amber);
  for(int arc=0;arc<3;++arc){float radius=.055f+.029f*arc,height=.848f+.025f*arc;
   for(int segment=0;segment<16;++segment){float a=Tau*segment/16,b=a+Tau*.034f;auto at=[&](float angle){return XrVector3f{x+radius*std::cos(angle),height,z+radius*std::sin(angle)};};
    area.life.Spire(at(a),at(b),.0024f,.0024f,4,Shade(Amber,.63f),Amber);}}
 }
 for(int side:{-1,1})for(int index=0;index<12;++index){float angle=.17f+.106f*index;
  auto at=[&](float t){return XrVector3f{side*(.46f+.30f*std::cos(t)),.22f+.22f*std::sin(t),-1.205f};};
  area.structure.Spire(at(angle),at(angle+.107f),.019f,.018f,5,DeepRock,Shade(BlueEdge,.84f));}
 return area;
}
inline std::array<Area,3> Build(){return {Garden(),Trench(),Beacon()};}
}
