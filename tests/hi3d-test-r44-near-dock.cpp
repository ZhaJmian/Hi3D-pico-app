#include "hi3d-DualControls.h"
#include "hi3d-UiProtectionData.h"
#include "hi3d-OceanMetadata.h"
#include "hi3d-V069Metadata.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
static std::array<XrVector3f,2> Eyes(XrPosef viewer){
 return {UiSafe::Add(viewer.position,UiSafe::Rotate(viewer.orientation,{-.032f,0,0})),UiSafe::Add(viewer.position,UiSafe::Rotate(viewer.orientation,{.032f,0,0}))};
}
static void nearDock(){
 XrPosef head{{0,0,0,1},{0,1.58f,0}};auto eyes=Eyes(head);XrVector3f table{0,1.06f,-1.12f};
 auto small=PanelFootprint(false),big=PanelFootprint(true);
 auto seed=UiSafe::NearSeed(head,table);
 assert(small.right-small.left<.38f&&small.top-small.bottom<.14f);
 auto thinObstacle=UiSafe::Add(seed.position,UiSafe::Rotate(seed.orientation,{0,.17f,-.06f}));
 std::vector<UiSafe::Box> testBoxes{UiSafe::FromMinMax(UiSafe::Sub(thinObstacle,{.008f,.008f,.008f}),UiSafe::Add(thinObstacle,{.008f,.008f,.008f}))};
 assert(UiSafe::Clear(seed,small,testBoxes,eyes)&&!UiSafe::Clear(seed,big,testBoxes,eyes));
 // Both sides of a typical tabletop and a wider scene with tall subjects.
 std::vector<std::vector<UiSafe::Box>> scenes{
  {UiSafe::FromMinMax({-.51f,.99f,-1.56f},{.51f,1.39f,-.81f})},
  {UiSafe::FromMinMax({-.63f,.95f,-1.53f},{.61f,1.35f,-.76f}),UiSafe::FromMinMax({-.12f,1.27f,-1.37f},{.14f,1.82f,-.98f})},
  {UiSafe::FromMinMax({-.65f,.88f,-1.45f},{.53f,1.30f,-.70f}),UiSafe::FromMinMax({.13f,1.27f,-1.40f},{.63f,1.66f,-.86f})},
 };
 for(auto& scene:scenes)for(auto r:{small,big}){
  XrPosef panel=seed;assert(UiSafe::ChooseNear(panel,r,scene,eyes,head,table));
  assert(UiSafe::Distance(head.position,panel.position)<.83f&&UiSafe::Clear(panel,r,scene,eyes));
  UiSafe::Placement position;position.Reset(head);
  position.UpdateNear(panel,r,scene,eyes,table,.02f,false);const auto at=panel;
  auto rotated=head;rotated.orientation=UiSafe::Yaw(.42f);
  for(int i=0;i<70;++i)position.UpdateNear(panel,r,scene,Eyes(rotated),table,1.f/72,false);
  assert(UiSafe::Distance(at.position,panel.position)<.001f);
 }
 UiSafe::Placement position;position.Reset(head);auto posed=seed;auto stoodBack=head;stoodBack.position.z=.46f;
 for(int i=0;i<45;++i)position.UpdateNear(posed,small,{},Eyes(stoodBack),table,.02f,true);
 assert(UiSafe::Distance(posed.position,seed.position)<.001f);
 for(int i=0;i<45;++i)position.UpdateNear(posed,small,{},Eyes(stoodBack),table,.02f,false);
 assert(UiSafe::Distance(posed.position,stoodBack.position)<.83f);
 DockDrag drag;drag.Begin(seed,seed.position,true);posed=seed;
 assert(drag.Move(UiSafe::Add(seed.position,{.03f,0,0}),head.position,small,{},eyes,posed));
 assert(UiSafe::Distance(seed.position,posed.position)>.01f);
}
static void builtSceneBounds(){
 const XrPosef head{{0,0,0,1},{0,1.60f,0}};const auto eyes=Eyes(head);const XrVector3f table{0,1.08f,-1.12f};
 int count=0,shown[2]{};
 for(int world=0;world<3;++world)for(int turn=0;turn<8;++turn)for(float size:{.80f,1.f,1.20f}){
  const float yaw=turn*3.14159265f/4;auto q=UiSafe::Yaw(yaw);std::vector<UiSafe::Box> boxes;
  auto mesh=[&](int slot,XrPosef at,float scale){auto next=UiSafe::ProtectedBoxes(UiSafeData::Models[slot],nullptr,at,{scale,scale,scale},slot==0);boxes.insert(boxes.end(),next.begin(),next.end());};
  if(world<2){auto b=world==0?OceanMeta::Town:OceanMeta::Ocean;float scale=world==0?1.08f/std::max({b.sx,b.sz,b.sy*1.7f})*size:1.06f*size;
   q=UiSafe::Yaw(yaw-(world==1?.72f:0));auto off=UiSafe::Rotate(q,{b.cx*scale,(b.cy-b.sy*.5f)*scale,b.cz*scale});mesh(world,{q,UiSafe::Sub(table,off)},scale);
  }else{float scale=.0315f*size;mesh(3,{q,table},scale);
   for(int i=0;i<4;++i){const auto at=V069::Seats[i];auto seat=UiSafe::Add(table,UiSafe::Rotate(q,{at[0]*scale,at[1]*scale,at[2]*scale}));mesh(4+i,{UiSafe::Yaw(yaw-i*3.14159265f/2),seat},scale);}
  }
  ++count;
  for(int full=0;full<=1;++full){auto r=PanelFootprint(full!=0);auto panel=UiSafe::NearSeed(head,table);if(UiSafe::ChooseNear(panel,r,boxes,eyes,head,table)){
   ++shown[full];assert(UiSafe::Clear(panel,r,boxes,eyes)&&UiSafe::Distance(head.position,panel.position)<.83f);
  }else std::cerr<<"No slot: world="<<world<<" turn="<<turn<<" scale="<<size<<" expanded="<<full<<"\n";}
 }
 std::cout<<"Actual scene bounds: "<<count<<" arrangements, clear reachable slots: "<<shown[0]<<" compact and "<<shown[1]<<" expanded\n";

}
static void gaze(){
 XrPosef head{{0,0,0,1},{0,1.58f,0}};XrPosef panel=UiSafe::NearSeed(head,{0,1,-1.12f});
 State state;state.phase=Phase::Explore;UiContext context{state,false,false,true,false,true};
 const auto returnZone=DualLayout(context,Act::TownBack,-1,-1,false,true,false,false).rect;
 const auto switchZone=DualLayout(context,Act::SceneMenu,-1,-1,false,true,false,false).rect;
 float depth=UiSafe::Distance(panel.position,head.position);assert(AimTolerance(depth,true)>AimTolerance(depth,false));
 auto rayFor=[&](UiRect r){return NormalizeRay(UiSafe::Sub(UiTargetCenter(r,panel),head.position));};
 assert(!SameFixation(rayFor(returnZone),rayFor(switchZone))&&SameFixation(rayFor(returnZone),rayFor(returnZone)));
 XrVector3f out{};float distance=2;
 auto justAbove=returnZone;justAbove.y-=returnZone.h/2+15;
 assert(UiTargetHit(head.position,rayFor(justAbove),returnZone,panel,AimTolerance(depth,false),distance,out));
 distance=2;assert(!UiTargetHit(head.position,rayFor(justAbove),returnZone,panel,0,distance,out));
 for(int hz:{36,72,90}){
  PanelDwell dwell;const float dt=1.f/hz;
  for(int i=0;i<int(hz*.37f);++i)assert(!dwell.Step(3,1,true,false,.66f,dt));const float progress=dwell.Progress();
  for(int n=0;n<int(hz*.21f);++n)assert(!dwell.Step(-1,1,false,false,.66f,dt));assert(progress==dwell.Progress());
  for(int i=0;i<2;++i)assert(!dwell.Step(4,1,true,false,.66f,dt)&&dwell.target==3&&dwell.Progress()==progress);
  bool fired=false;for(int i=0;i<int(hz*.47f);++i)if(dwell.Step(3,1,true,false,.66f,dt)){dwell.Commit();fired=true;break;}assert(fired);
  for(int i=0;i<2*hz;++i)assert(!dwell.Step(5,1,true,true,1.20f,dt));
  for(int i=0;i<hz/3;++i)assert(!dwell.Step(-1,1,true,false,.66f,dt));
  for(int i=0;i<hz;++i)assert(!dwell.Step(4,1,true,false,.66f,dt,true));
  assert(dwell.target==-1);
 }
 assert(PanelPinchTarget(-1,3,4,false)==4&&PanelPinchTarget(-1,3,-1,false)==3&&PanelPinchTarget(-1,3,4,true)==-1);
}
static void backAndForth(){
 using D=Destination;SceneTrail trail;
 trail.Observe(D::Town,D::Ocean);assert(trail.Previous(D::Ocean)==D::Town);
 trail.Begin(D::Ocean,D::Stars);trail.Observe(D::Ocean,D::Town);assert(trail.target==D::Stars);
 trail.Observe(D::Town,D::Stars);assert(trail.Previous(D::Stars)==D::Ocean);
 trail.Begin(D::Stars,D::Ocean);trail.Observe(D::Stars,D::Town);trail.Observe(D::Town,D::Ocean);assert(trail.Previous(D::Ocean)==D::Stars);
 trail.Begin(D::Ocean,D::Stars);trail.Observe(D::Ocean,D::Town);trail.Cancel(D::Town);assert(!trail.target&&trail.Previous(D::Town)==D::Ocean);
 State s;s.Go(Phase::Explore);UiContext ctx{s,false,false,true,false,true,true,false,true,false,true};
 auto previous=DualLayout(ctx,Act::PreviousScene,-1,-1,false,true,false,false),back=DualLayout(ctx,Act::Cancel,-1,-1,false,true,false,false);
 assert(previous.visible&&back.visible&&!Overlap(previous.rect,back.rect));
 for(int i:{0,2}){auto next=DualLayout(ctx,Act::SceneDestination,i,-1,false,true,false,false);assert(next.visible&&!Overlap(next.rect,previous.rect));}
}
int main(){nearDock();builtSceneBounds();gaze();backAndForth();std::cout<<"PASS actual visible footprint, stereo clearance, reachable dock, fixed/manual placement, eye target jitter/blink, safe rearm, and two-way scene navigation\n";}
