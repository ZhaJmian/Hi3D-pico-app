#include "hi3d-ImmersiveRoom.h"
#include "hi3d-DualControls.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
using namespace Tabletop::Horizon;
static void authoredGeometry(){
 for(int world=0;world<3;++world){
  auto art=Build(world);unsigned triangles=0;
  for(const auto& part:{&art.volume,&art.detail}){
   assert(!part->vertices.empty()&&!part->indices.empty()&&part->indices.size()%3==0);
   for(auto i:part->indices)assert(i<part->vertices.size());
   for(const auto& v:part->vertices){
    const auto p=v.position;assert(std::isfinite(p.y)&&Horizontal(p)>9.6f&&Horizontal(p)<23.f);
    const auto c=v.color;assert(c.a>=0&&c.a<=1&&c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1);
   }
   triangles+=unsigned(part->indices.size()/3);
  }
  assert(triangles<21000);
  std::cout<<"Environment "<<world<<": "<<triangles<<" static ambient triangles, 2 shared draw batches\n";
 }
}
static void wrapsAround(){
 constexpr int tris[]={66000,57000,62000,75000,82000};
 int counts[5]{};for(const auto& l:Landmarks){
  assert(l.instance==counts[l.asset]++);
  const auto p=Position(l);const float radius=l.width*AssetRadius[l.asset];
  assert(Horizontal(p)-radius>2.5f);
  assert(NearClearance(100.f,100.f,radius)==1.f);
  assert(NearClearance(radius+1.f,100.f,radius)==0.f);
  assert(NearClearance(100.f,radius+.92f,radius)==0.f);
 }
 for(int i=0;i<5;++i)assert(counts[i]==Copies[i]);
 // Stand, sit or step to each side. Every facing sees textured scenery;
 // out-of-view assets are not submitted just because we have a 360-degree layout.
 int maxLive=0,maxTriangles=0,minCount=50;
 for(int world=0;world<3;++world)for(float hip:{-1.0f,0.f,1.0f})for(int i=0;i<72;++i){
  const XrVector3f eye{hip,.58f,1.15f};const auto f=Polar(Rad(i*5.f),1.f,0);
  int live=0,geometry=0;
  for(const auto& l:Landmarks)if(World(l.asset)==world){
   const auto p=Position(l);float bound=l.width*AssetRadius[l.asset];
   const float visible=Visibility(Minus(p,eye),f,bound,Rad(55.f));
   const float clear=NearClearance(Horizontal(Minus(p,eye)),Horizontal(p),bound);
   if(l.alpha*visible*clear>.016f){++live;geometry+=tris[l.asset];}
  }
  minCount=std::min(minCount,live);maxLive=std::max(maxLive,live);maxTriangles=std::max(maxTriangles,geometry);assert(live>=1);
 }
 assert(maxLive<=6&&maxTriangles<=380000);
 std::cout<<"648 viewing samples: "<<minCount<<"-"<<maxLive<<" drawable textured landmarks, maximum "<<maxTriangles<<" backdrops triangles in a steady scene.\n";
}
static void depthTransitions(){
 Grade grade;ScenePresence p{1,0,0};Art::Cues c{};
 for(int i=0;i<150;++i)grade.Step(p,c,0,true,false,1.f/72);
 assert(grade.depth[0]>.99f&&grade.depth[1]==0);
 auto phase=State{};phase.Go(Phase::Entering);int cross=0;
 for(int i=0;i<int(5.8f*72);++i){
  phase.elapsed=i/72.f;const auto visual=VisibleScene(phase,true);
  auto prior=grade.depth;
  grade.Step(visual,Art::LightPhrase(phase),0,true,false,1.f/72);
  for(int k=0;k<3;++k)assert(std::abs(grade.depth[k]-prior[k])<.05f);
  if(grade.depth[1]>.2f&&grade.depth[0]>.2f)++cross;
 }
 assert(cross>24&&grade.depth[1]>.95f);
 for(int i=0;i<250;++i)grade.Step({0,1,0},{},0,false,false,1.f/72);
 assert(grade.level>.36f&&grade.level<.40f);
 const auto x=grade;grade.Step({1,0,0},{},1,true,true,0.f);assert(grade.depth==x.depth&&grade.accent==x.accent&&grade.level==x.level);
 RoomScenery room;room.EnsurePlacement({0,.74f,-1.12f},.2f);
 auto mark=Position(Landmarks[0]);const auto at=room.Pose(mark).position;
 room.EnsurePlacement({.6f,1.2f,-.73f},2.f);
 auto stable=room.Pose(mark).position;assert(Horizontal(Minus(at,stable))<.0001f&&std::abs(at.y-stable.y)<.0001f);
 const XrPosef previousFromCurrent{{0,0,0,1},{.31f,-.04f,.24f}};
 room.Rebase(previousFromCurrent);const auto shifted=room.Pose(mark).position;
 assert(Horizontal(Minus(Plus(shifted,previousFromCurrent.position),at))<.0001f);
}
static void comfortControl(){
 for(int phase=0;phase<=int(Phase::StellarReturn);++phase){
  State s;s.Go(Phase(phase));UiContext u{s,false,false,true,false,true};
  const auto control=DualLayout(u,Act::Environment,-1,-1,false,true,false,true);
  assert(control.visible);
  assert(!DualLayout(u,Act::Environment,-1,-1,false,true,false,false).visible);
  assert(!DualLayout(u,Act::Environment,-1,-1,true,true,false,true).visible);
  u.sceneMenu=true;assert(!DualLayout(u,Act::Environment,-1,-1,false,true,false,true).visible);
 }
}
int main(){authoredGeometry();wrapsAround();depthTransitions();comfortControl();std::cout<<"PASS panoramic depth, eye-facing budget, comfort levels, transitions and room anchoring\n";}
