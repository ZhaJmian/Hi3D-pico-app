#include "hi3d-SceneInstrument.h"
#include "hi3d-UiProtectionData.h"
#include "hi3d-OceanMetadata.h"
#include "hi3d-V069Metadata.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
namespace Dock=Tabletop::Instrument;
static std::array<XrVector3f,2> Eyes(XrPosef head){
 return {UiSafe::Add(head.position,UiSafe::Rotate(head.orientation,{-.032f,0,0})),UiSafe::Add(head.position,UiSafe::Rotate(head.orientation,{.032f,0,0}))};
}
static void routes(){
 State s;UiContext ctx{s,false,false,true,false,true};ctx.previousScene=true;
 for(auto p:{Phase::Town,Phase::Entry,Phase::Explore,Phase::Quiet,Phase::StellarExplore,Phase::StellarFinale}){
  s.Go(p);int here=int(CurrentDestination(s));int keys=0;std::vector<UiRect> hitRects{Dock::Grip()};
  auto add=[&](Control c){if(c.visible){for(auto r:hitRects)assert(!Overlap(r,c.rect));hitRects.push_back(c.rect);}};
  for(int i=0;i<3;++i){auto c=Dock::Layout(ctx,Act::SceneDestination,i);assert(c.visible==(i!=here));keys+=c.visible;add(c);}
  assert(keys==2);add(Dock::Layout(ctx,Act::Tools,-1));add(Dock::Layout(ctx,Act::PreviousScene,-1));
  int a=CompactAction(ctx);if(a>=0)add(Dock::Layout(ctx,Act(a),-1));
 }
 s.Go(Phase::Awakening);ctx.travelQueued=true;assert(Dock::Layout(ctx,Act::Cancel,-1).visible);
 for(int i=0;i<3;++i)assert(!Dock::Layout(ctx,Act::SceneDestination,i).visible);
 s.Go(Phase::StellarLoading);ctx.travelQueued=false;assert(Dock::Layout(ctx,Act::TownBack,-1).visible);
 s.Go(Phase::Explore);ctx.returning=true;assert(!Dock::Layout(ctx,Act::SceneDestination,2).visible);
 SceneTrail trail;using D=Destination;trail.Begin(D::Ocean,D::Stars);trail.Observe(D::Ocean,D::Town);assert(!trail.Previous(D::Town));trail.Observe(D::Town,D::Stars);assert(trail.Previous(D::Stars)==D::Ocean);
 trail.Begin(D::Stars,D::Ocean);trail.Observe(D::Stars,D::Town);trail.Observe(D::Town,D::Ocean);assert(trail.Previous(D::Ocean)==D::Stars);
}
static void input(){
 assert(Dock::PreferScene(true,true,.1f,.08f));assert(!Dock::PreferScene(false,true,.1f,.08f));
 assert(Dock::PreferScene(false,false,.32f,.68f));assert(!Dock::PreferScene(false,false,.68f,.32f));
 assert(!Dock::PreferScene(false,false,INFINITY,INFINITY));
 assert(Dock::DwellSeconds(false,false,1)<Dock::DwellSeconds(false,true,1));
 for(float hz:{36,72,90}){
  const float dt=1/hz,delay=Dock::DwellSeconds(false,true,1);PanelDwell dwell;
  for(int i=0;i<int(hz*.44f);++i)assert(!dwell.Step(11,1,true,false,delay,dt));
  const float progress=dwell.Progress();
  for(int i=0;i<int(hz*.14f);++i)assert(!dwell.Step(-1,1,false,false,delay,dt));
  assert(!dwell.Step(12,1,true,false,delay,dt)&&dwell.Progress()==progress);
  int fired=0;for(int i=0;i<int(hz*.5f);++i)if(dwell.Step(11,1,true,false,delay,dt)){++fired;dwell.Commit();break;}
  assert(fired==1);
  for(int i=0;i<int(hz*1.2f);++i)assert(!dwell.Step(17,1,true,true,delay,dt)); // next scene replaces keys at the same fixation
  for(int i=0;i<int(hz*.22f);++i)assert(!dwell.Step(-1,1,true,false,delay,dt));
  for(int i=0;i<int(hz*1.f);++i)assert(!dwell.Step(17,1,true,false,delay,dt,true)); // grab or drag owns the frame
  assert(dwell.Progress()==0);
 }
}
static void scenePlacement(){
 const XrPosef head{{0,0,0,1},{0,1.60f,0}};const auto eyes=Eyes(head);const XrVector3f table{0,1.08f,-1.12f};
 const auto footprint=Dock::Footprint();int count=0,tableSide=0;
 for(int world=0;world<3;++world)for(int turn=0;turn<8;++turn)for(float size:{.8f,1.f,1.2f}){
  float yaw=turn*3.14159265f/4;auto q=UiSafe::Yaw(yaw);std::vector<UiSafe::Box> boxes;
  auto mesh=[&](int slot,XrPosef at,float scale){auto next=UiSafe::ProtectedBoxes(UiSafeData::Models[slot],nullptr,at,{scale,scale,scale},slot==0);boxes.insert(boxes.end(),next.begin(),next.end());};
  if(world<2){auto b=world==0?OceanMeta::Town:OceanMeta::Ocean;float scale=world==0?1.08f/std::max({b.sx,b.sz,b.sy*1.7f})*size:1.06f*size;
   q=UiSafe::Yaw(yaw-(world==1?.72f:0));auto off=UiSafe::Rotate(q,{b.cx*scale,(b.cy-b.sy*.5f)*scale,b.cz*scale});mesh(world,{q,UiSafe::Sub(table,off)},scale);
  }else{float scale=.0315f*size;mesh(3,{q,table},scale);
   for(int i=0;i<4;++i){const auto at=V069::Seats[i];auto seat=UiSafe::Add(table,UiSafe::Rotate(q,{at[0]*scale,at[1]*scale,at[2]*scale}));mesh(4+i,{UiSafe::Yaw(yaw-i*3.14159265f/2),seat},scale);}
  }
  XrPosef panel{};assert(Dock::Choose(panel,footprint,boxes,eyes,head,table,0));
  assert(Dock::Clear(panel,footprint,boxes,eyes)&&UiSafe::Distance(panel.position,head.position)<.88f);
  ++count;const float height=panel.position.y-table.y;if(std::abs(height-.073f)<1e-4f||std::abs(height-.11f)<1e-4f||std::abs(height-.16f)<1e-4f)++tableSide;
  auto normal=UiSafe::Rotate(panel.orientation,{0,0,1});assert(normal.y>.36f&&normal.y<.39f);
  State s;s.Go(world==0?Phase::Entry:world==1?Phase::Explore:Phase::StellarExplore);UiContext ui{s,false,false,true,false,true};
  for(int i=0;i<3;++i){auto key=Dock::Layout(ui,Act::SceneDestination,i);if(!key.visible)continue;auto at=UiTargetCenter(key.rect,panel);
   for(auto eye:eyes){float d=2;XrVector3f point;auto aim=NormalizeRay(UiSafe::Sub(at,eye));assert(UiTargetHit(eye,aim,key.rect,panel,0,d,point));
    for(int j=0;j<3;++j){auto other=Dock::Layout(ui,Act::SceneDestination,j);if(j!=i&&other.visible){float t=2;assert(!UiTargetHit(eye,aim,other.rect,panel,.012f,t,point));}}
   }
  }
  UiSafe::Placement stable;stable.Reset(head);const auto before=panel;
  const auto headTurn=XrPosef{UiSafe::Yaw(.44f),head.position};
  for(int i=0;i<50;++i)stable.UpdateNearWith(panel,footprint,boxes,Eyes(headTurn),table,1.f/72,false,Dock::Clear,
     [](auto& p,auto f,const auto& s,const auto& e,auto h,auto t){return Dock::Choose(p,f,s,e,h,t,0);});
  assert(UiSafe::Distance(panel.position,before.position)<.001f);
 }
 std::cout<<count<<" model/angle/size combinations: "<<tableSide<<" table-edge positions; "<<count-tableSide<<" nearby alternatives."<<std::endl;
 assert(tableSide>=60);
}
int main(){routes();input();scenePlacement();std::cout<<"Scene instrument: route round trips, gaze/hand arbitration and both-eye key hits pass.\n";}
