#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "hi3d-Marine.h"
#include "hi3d-GraspFrame.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Tabletop;
using namespace Tabletop::Contact;
const V4 neutral{0,0,0,1};
static void rules(){
 Box mover{{0,0,0},{.1f,.1f,.1f}},wall{{.55f,0,0},{.002f,2,2}};bool blocked;
 auto visit=[&](auto emit){emit(wall);};auto end=Resolve(mover,{},{{1.3f,.45f,0},neutral},visit,blocked);
 assert(blocked&&end.offset[0]>.44f&&end.offset[0]<.44801f&&std::abs(end.offset[1]-.45f)<.00001f&&!Overlap(At(mover,end),wall));
 assert(Sweep(mover,{0,5,0},wall).axis<0);Box contact{{.448f,0,0},mover.half};assert(Sweep(contact,{-1,0,0},wall).axis<0);
 Box intersect{{.51f,0,0},mover.half};assert(Sweep(intersect,{1,0,0},wall).axis==0&&Sweep(intersect,{-1,0,0},wall).axis<0);
 assert(Resolve(mover,end,{{NAN,0,0},neutral},visit,blocked).offset==end.offset&&blocked);
 Box blade{{},{.5f,.02f,.015f}},peg{{.29f,0,-.29f},{.018f,.05f,.018f}};Motion wanted{{},{0,.70710678f,0,.70710678f}};
 assert(!Overlap(blade,peg)&&!Overlap(At(blade,wanted),peg));auto turn=Resolve(blade,{},wanted,[&](auto emit){emit(peg);},blocked);
 assert(blocked&&Arc(neutral,turn.turn)>.05f&&Arc(neutral,turn.turn)<1.5f);for(int step=0;step<=32;++step)assert(!Overlap(At(blade,{{},Interpolate(neutral,turn.turn,step/32.f,true)}),peg));
}
static void hand(){GraspFrame grip;auto original=UiSafe::Yaw(.7f),wrist=UiSafe::Yaw(.3f),scene=UiSafe::Yaw(-.4f);XrVector3f tip{.1f,1.3f,-.5f},arm{.08f,0,0};grip.Begin(arm,original,wrist,true);auto first=grip.Sample(tip,wrist,true,scene);assert(std::abs(first.position.x-.18f)<1e-5f&&std::abs(first.orientation.y-original.y)<1e-5f);
 auto turned=grip.Sample(tip,UiSafe::Yaw(.3f+1.5707963f),true,scene);assert(std::abs(turned.position.x-tip.x)<1e-5f&&std::abs(turned.position.z+.58f)<1e-5f);
 auto gap=grip.Sample(tip,{NAN,0,0,1},true,scene);auto resume=grip.Sample(tip,UiSafe::Yaw(-.8f),true,scene);assert(std::abs(gap.position.z-turned.position.z)<1e-5f&&std::abs(resume.orientation.y-turned.orientation.y)<1e-5f);
}
int main(int argc,char** argv){assert(argc==2);rules();hand();std::string dir=argv[1];std::ifstream file(dir+"/hi3d-marine-v069.bin",std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};
 tinygltf::TinyGLTF reader;tinygltf::Model model;std::string error,warning;reader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);assert(reader.LoadBinaryFromFile(&model,&error,&warning,dir+"/hi3d-ocean-animated-high.glb"));Animation anim(model);Marine marine(bytes);int cycles=0,contacts=0;
 for(bool assembled:{false,true})for(float hz:{36.f,72.f,90.f})for(int actor=0;actor<12;++actor){marine.ResetInteraction();marine.quietFrame=assembled;for(int body=0;body<12;++body)for(int axis=0;axis<3;++axis)marine.restShift[body][axis]=anim.bind[Marine::PickNodes[body]].p[axis]-marine.reference[body][axis];
  assert(marine.Grab(actor)&&!marine.Grab((actor+1)%12));auto body=marine.Body(actor);
  for(int frame=0;frame<int(hz*1.8f);++frame){const float phase=frame/hz;marine.Carry(phase<.6f?V4{0,.34f,0,0}:phase<1.2f?V4{.35f,.48f,.06f,0}:V4{-.24f,.25f,-.07f,0},phase<.6f?neutral:V4{0,.30901699f,0,.95105652f});auto old=marine.Current(actor);marine.StepInteraction(1/hz,true);auto next=marine.Current(actor);contacts+=marine.limited[actor];for(int other=0;other<12;++other)if(other!=actor){assert(Length(marine.Current(other).offset)==0&&marine.Current(other).turn==neutral);}
   auto previous=At(body,old),actual=At(body,next);marine.Obstacles(actor,[&](Box solid){if(!Overlap(previous,solid)&&Overlap(actual,solid)){float depth=1;for(int axis=0;axis<3;++axis)depth=std::min(depth,actual.half[axis]+solid.half[axis]-std::abs(actual.center[axis]-solid.center[axis]));if(depth>1e-6f){std::cerr<<"New overlap actor="<<actor<<" frame="<<frame<<" assembled="<<assembled<<" hz="<<hz<<" depth="<<depth<<"\n";std::abort();}}});
  }
  auto away=marine.Current(actor);if(Length(away.offset)<.01f){std::cerr<<"unmovable "<<actor<<" assembled="<<assembled<<"\n";return 2;}
  marine.Release(true);marine.StepInteraction(.04f,true);assert(marine.IsPlaced(actor)&&marine.Current(actor).offset==away.offset);assert(marine.Grab(actor)&&marine.desiredRotation[actor]==away.turn);marine.Release(true);marine.Recall(actor);
  for(int frame=0;frame<int(hz*18)&&marine.returnStage[actor];++frame)marine.StepInteraction(1/hz,true);
  if(marine.returnStage[actor]||Length(marine.Current(actor).offset)>.0002f){auto mark=marine.trails[actor].points.back(),here=marine.Current(actor);std::cerr<<"Recall incomplete actor="<<actor<<" assembled="<<assembled<<" hz="<<hz<<" remaining="<<Length(here.offset)<<" trail="<<marine.trails[actor].points.size()<<" delta=";for(float axis:Add(mark.offset,here.offset,-1))std::cerr<<axis<<",";std::cerr<<" arc="<<Arc(mark.turn,here.turn)<<" limited="<<marine.limited[actor]<<"\n";return 3;}++cycles;
 }
 std::cout<<"PASS contact rules, grasp pivot/reacquisition; "<<cycles<<" asset-based moving, placement, regrasp and recall cycles; "<<contacts<<" constrained samples\n";
}
