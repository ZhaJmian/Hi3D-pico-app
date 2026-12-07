#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "hi3d-Marine.h"
#include "hi3d-StellarLife.h"
#include "hi3d-AudioMixer.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <numeric>
#include <set>
using namespace Tabletop;

auto Read(const std::filesystem::path& path){std::ifstream f(path,std::ios::binary);assert(f);return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});}
void VoiceTests(const std::filesystem::path& assets){
 using G=GuideScene; VoiceGuide v;const int none=VoiceGuide::NoChange;
 auto take=[&](G phase,bool ready,bool busy){int result=none;for(int i=0;i<20;++i){int cue=v.Update(phase,ready,.05f,busy);if(cue!=none){assert(result==none&&cue>=0);result=cue;}}return result;};
 assert(take(G::Town,false,false)==none&&take(G::Town,true,false)==int(G::Town));
 assert(take(G::TownReady,true,true)==none&&take(G::Ocean,true,true)==none);
 assert(v.Request(G::Ocean,G::OceanJelly)&&v.Request(G::Ocean,G::OceanCrab));
 assert(take(G::Ocean,true,true)==none&&take(G::Ocean,true,false)==int(G::OceanCrab));
 assert(v.Request(G::Ocean,G::OceanWin)&&v.Request(G::Ocean,G::OceanAll));
 assert(take(G::Ocean,false,false)==none&&take(G::Ocean,true,false)==int(G::OceanAll));
 assert(v.Request(G::Ocean,G::OceanSonar));assert(take(G::Homecoming,true,true)==none);
 assert(take(G::Homecoming,true,false)==int(G::Homecoming));v.Cancel();
 assert(take(G::Homecoming,true,false)==none);
 v.enabled=false;assert(!v.Request(G::Ocean,G::PanelDrag)&&take(G::StellarExplore,true,false)==none);
 AudioMixer audio;auto read=[&](const std::string& name){return Read(assets/name.substr(6));};
 assert(audio.Init(read)&&audio.InitGuide(read));audio.Pause(false);audio.Level(0);
 float out[480*2]{};
 for(int voice:{0,1}){audio.SetGuideVoice(voice);audio.Guide(int(G::PanelDrag));assert(audio.GuideBusy());double body=0;int i=0;
  while(audio.GuideBusy()){audio.Mix(out,480,48000);for(float x:out)body+=std::abs(x);assert(++i<500);}
  assert(body>100&&i>300);
 }
 audio.Guide(int(G::Homecoming));assert(audio.GuideBusy());audio.Guide(VoiceGuide::Stop);assert(!audio.GuideBusy());
}
struct Fake {
 struct Geometry{std::vector<uint16_t> GltfNodes;size_t GetNodeCount()const{return GltfNodes.size();}} g;
 struct Instance{std::vector<float> Hi3dOpacity;void SetNodeTransform(size_t,const XrMatrix4x4f&){};} inst;
 explicit Fake(size_t n){g.GltfNodes.resize(n);std::iota(g.GltfNodes.begin(),g.GltfNodes.end(),0u);}
 int GetDefaultGLTFModelHandle(){return 0;}int GetDefaultGLTFModelInstanceHandle(){return 0;}
 Geometry* GetPbrModel(int){return &g;} Instance& GetModelInstance(int){return inst;}
};
int main(int argc,char** argv){
 assert(argc==2);const std::filesystem::path assets=argv[1];VoiceTests(assets);
 tinygltf::TinyGLTF loader;std::string error,warning;loader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);
 auto open=[&](const char* name){tinygltf::Model d;assert(loader.LoadBinaryFromFile(&d,&error,&warning,(assets/name).string()));return d;};
 auto model=open("hi3d-ocean-animated-high.glb");Animation a(model);std::vector<std::string> names;
 for(const auto& n:model.nodes)names.push_back(n.name);assert(model.skins.size()==17);
 auto bytes=Read(assets/"hi3d-marine-v069.bin");Marine m(bytes),idle(bytes);
 assert(m.BindPlankton(names)&&idle.BindPlankton(names));
 const auto& tracks=m.tracks[0].nodes;assert(tracks.size()==509);
 for(int i=429;i<589;++i)assert(std::find(tracks.begin(),tracks.end(),uint32_t(i))!=tracks.end());
 for(int actor=0;actor<12;++actor){
  m.ResetInteraction();m.life=idle.life=0;
  assert(m.Grab(actor));for(int f=0;f<22;++f){m.StepInteraction(.024f,true);idle.StepInteraction(.024f,true);}
  State scene;scene.Go(Phase::Explore);Fake mesh(model.nodes.size()),fake(model.nodes.size());
  m.lastPose=idle.lastPose=-1;idle.Update(scene,a,fake);auto base=a.current;m.Update(scene,a,mesh);
  int diff=0;for(size_t i=0;i<a.current.size();++i)if(a.current[i].q!=base[i].q||a.current[i].s!=base[i].s)++diff;
  assert(diff==(actor==0?14:actor<=2?69:actor<=6?37:actor<=8?1:5));
  if(actor>=3&&actor<=6){const auto& shape=model.nodes[Marine::PickNodes[actor]-1];const auto& skin=model.skins[shape.skin];
   assert(skin.joints.size()==37&&skin.skeleton==m.planktonJoints[actor-3][0]);
   std::set<int> weighted;
   for(const auto& prim:model.meshes[shape.mesh].primitives){
    auto ja=prim.attributes.at("JOINTS_0"),wa=prim.attributes.at("WEIGHTS_0");const auto& acc=model.accessors[ja];
    const auto& view=model.bufferViews[acc.bufferView];const auto* buf=model.buffers[view.buffer].data.data()+view.byteOffset+acc.byteOffset;
    for(size_t i=0;i<acc.count;++i){float sum=0;
     for(int j=0;j<4;++j){uint16_t idx;memcpy(&idx,buf+(i*4+j)*2,2);float w=Animation::Scalar(model,wa,i,j);assert(idx<37&&w>=0&&w<=1);sum+=w;if(w>.01f)weighted.insert(idx);}
     assert(std::abs(sum-1)<.00001f);
    }
   }
   assert(weighted.size()==37);
  }
 }
 // A displaced whale and bent tentacles must retain their last rendered pose on the first return frame.
 for(int actor:{1,Marine::PrimaryWhale}){
  State scene;scene.Go(Phase::Explore);Fake mesh(model.nodes.size());m.ResetInteraction();m.lastPose=-1;
  assert(m.Grab(actor));m.Carry({.46f,.28f,-.31f,0});for(int i=0;i<36;++i)m.StepInteraction(.025f,true);
  m.Release(true);m.Recall(actor);m.StepInteraction(.05f,true);assert(m.returnStage[actor]>0);
  auto moving=m.displacement[actor];assert(m.Grab(actor)&&m.returnStage[actor]==0&&m.desired[actor]==moving);
  m.Update(scene,a,mesh);auto held=a.current;const int root=Marine::PickNodes[actor];
  m.BeginHomecoming(a);m.ResetInteraction();assert(scene.Apply(Act::Return));m.Update(scene,a,mesh);
  for(size_t i=0;i<held.size();++i){assert(a.current[i].p==held[i].p&&a.current[i].s==held[i].s);
   for(int j=0;j<4;++j)assert(std::abs(a.current[i].q[j]-held[i].q[j])<.00001f);}
  scene.elapsed=.65f;m.Update(scene,a,mesh);assert(a.current[root].p!=held[root].p);
  scene.elapsed=1.61f;m.Update(scene,a,mesh);assert(m.transitionStart.empty());
 }
 for(int i=0;i<4;++i){constexpr const char* files[]={"hi3d-kang-runtime.glb","hi3d-xu-runtime.glb","hi3d-lou-runtime.glb","hi3d-shi-runtime.glb"};
  auto star=open(files[i]);Animation rigs(star);int flex=0;
  for(const auto& n:star.nodes){Pose idle,held;StellarCompanionJoint(idle,n.name,i,.63f,.35f,0,1.42f);StellarCompanionJoint(held,n.name,i,.63f,.35f,1,1.42f);
   if(held.p!=idle.p||held.q!=idle.q){assert(n.name.find("Companion_")==0);++flex;}}
  assert(flex==(i==0?4:i==1?7:6));
 }
 std::cout<<"PASS: queued speech/focus/mute, male and female playback, all 12 marine actors, 36 new chains, 80 baked fish rigs, all 4 stellar companions.\n";
}
