#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "hi3d-Marine.h"
#include "hi3d-InteractionTargets.h"
#include "hi3d-OceanExhibit.h"
#include "hi3d-SceneGestures.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Tabletop;

int main(int argc,char** argv){
 assert(argc==2);
 const std::string assets=argv[1];
 const XrPosef head{{0,0,0,1},{0,1.6f,0}};
 const std::array<XrVector3f,2> eyes{{{-.032f,1.6f,0},{.032f,1.6f,0}}};
 const auto dock=UiSafe::DockPose(head,36.f);
 const std::vector<UiSafe::Box> scene{UiSafe::FromMinMax({-.20f,1.25f,-1.25f},{.20f,1.72f,-.89f})};
 DockDrag dockDrag;auto panel=dock;
 const XrVector3f handStart{0,1.3f,0},handEnd{-.02f,1.35f,.06f};
 const auto stepLength=[](XrVector3f a,XrVector3f b){
  const auto delta=UiSafe::Sub(a,b);return std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
 };
 auto dragSafe=[&](bool remote,float expectedZ){
  panel=dock;dockDrag.Begin(dock,handStart,remote);
  assert(dockDrag.Move(handEnd,head.position,.24f,scene,eyes,panel));
  assert(stepLength(panel.position,dock.position)<=1.6f*.022f+.0001f);
  assert(panel.position.z>dock.position.z&&panel.position.z<dock.position.z+expectedZ);
  for(int i=0;i<16;++i){
   assert(dockDrag.Move(handEnd,head.position,.24f,scene,eyes,panel));
   assert(UiSafe::Clear(panel,.24f,scene,eyes));
  }
  assert(std::abs(panel.position.z-dock.position.z-expectedZ)<.001f);
 };
 dragSafe(true,.135f);
 const XrVector3f blockedHand{-dock.position.x/2.25f,1.3f,0};
 auto unprotected=panel;
 for(int i=0;i<48;++i)assert(dockDrag.Move(blockedHand,head.position,.24f,{},eyes,unprotected));
 assert(!UiSafe::Clear(unprotected,.24f,scene,eyes));
 bool rejected=false;
 for(int i=0;i<48;++i){
  const auto before=panel;
  if(!dockDrag.Move(blockedHand,head.position,.24f,scene,eyes,panel)){
   rejected=true;
   assert(stepLength(panel.position,before.position)<.0001f);
  }
  assert(UiSafe::Clear(panel,.24f,scene,eyes));
 }
 assert(rejected&&panel.position.x*dock.position.x>0);
 dragSafe(false,.06f);

 float range=.50f;const XrPosef animal{{0,0,0,1},{0,0,-1.1f}};
 const OceanMeta::Bounds b{0,0,0,.32f,.17f,.16f};
 const auto yaw=UiSafe::Yaw(1.5707963f);
 assert(!AnimalBoundsRay({0,0,0},{0,0,-1},animal,{1,1,1},b,yaw,0,range));
 range=1.65f;assert(AnimalBoundsRay({0,0,0},{0,0,-1},animal,{1,1,1},b,yaw,0,range)&&std::abs(range-.94f)<.001f);
 range=1.65f;assert(!AnimalBoundsRay({.14f,0,0},{0,0,-1},animal,{1,1,1},b,yaw,0,range));
 for(auto t:ExhibitTargets)assert(t.action==Act::OceanDiscover);
 State state;state.Go(Phase::Explore);
 SceneHold hold;assert(!hold.Step(true,true,true,false,true,.02f,Attention::Seconds));
 for(int i=0;i<72;++i)assert(!hold.Step(true,false,true,true,true,.02f,Attention::Seconds));
 int actions=0;for(int i=0;i<72;++i)actions+=hold.Step(true,i==0,true,true,true,.02f,Attention::Seconds);
 assert(actions==1&&SceneForward(state,false,false,false,true)==int(Act::Return)&&state.Apply(Act::Return));
 auto step=[&](bool focused,bool modal){state.Tick(SceneClockStep(state.phase,.02f,focused,false,true,true,modal),focused);};
 for(int i=0;i<250;++i)step(true,true);
 const auto before=state.elapsed;assert(before>4.9f);
 for(int i=0;i<300;++i)step(false,false);
 assert(state.elapsed==before&&state.phase==Phase::Homecoming);
 for(int i=0;i<760;++i)step(true,false);
 assert(state.phase==Phase::Quiet&&state.ShowAssemblyFrame());

 tinygltf::Model gltf; tinygltf::TinyGLTF reader;std::string error,warning;
 reader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);
 assert(reader.LoadBinaryFromFile(&gltf,&error,&warning,assets+"/hi3d-ocean-animated-high.glb"));
 Animation anim(gltf);
 std::ifstream f(assets+"/hi3d-marine-v069.bin",std::ios::binary);
 const std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};
 for(int actor:{0,1,2,7,9}){
  Marine marine(bytes),idle(bytes);
  assert(marine.Grab(actor));
  for(int i=0;i<25;++i){marine.StepInteraction(.02f,true);idle.StepInteraction(.02f,true);}
  state.Go(Phase::Explore);idle.ApplyPose(state,anim);idle.ApplyInspectionMotion(anim);const auto base=anim.current;
  marine.ApplyPose(state,anim);marine.ApplyInspectionMotion(anim);
  int moving=0;
  for(size_t n=0;n<gltf.nodes.size();++n)if(anim.current[n].q!=base[n].q||anim.current[n].s!=base[n].s){
   auto name=gltf.nodes[n].name;
   assert(name.find(actor==0?"Crab_":actor==1?"Jellyfish_Left_":actor==2?"Jellyfish_Right_":actor==7?"Submarine_Primary_Turbine":"Whale_Primary_")==0);
   ++moving;
  }
  assert(moving==(actor==0?14:actor==1||actor==2?69:actor==7?1:5));
  if(actor==1||actor==2){
   const int bell=Marine::PickNodes[actor]-3;const auto& chains=gltf.nodes[bell].children;assert(chains.size()==17);
   for(int chain:chains){int joints=0;for(;;){assert(anim.current[chain].q!=base[chain].q);++joints;const auto& links=gltf.nodes[chain].children;if(links.empty())break;assert(links.size()==1);chain=links[0];}assert(joints==4);}
  }
 }
 const float clearance=PigBeamFloor(0,0)-.525f;
 assert(std::abs(clearance-3.4f)<.001f&&PigBeamFloor(0,0,.12f)>PigBeamFloor(0,0));
 assert(PigBeamFloor(0,1.17f)>PigBeamFloor(0,1.35f)&&PigBeamFloor(0,2.f)<.36f);
 assert(std::abs(SceneryOpacity(1,0,0)-.77f)<.001f&&SceneryOpacity(1,0,1)==0&&SceneryOpacity(1,1,1)>.99f);
 std::cout<<"PASS: dock hand gain/occlusion, rotated whale reach, explicit return, focus recovery, 34 animated tentacles and independent creature joints, pig beam clearance, layered scenery.\n";
}
