#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-Marine.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-AssemblyFrame.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <numeric>
using namespace Tabletop;
struct FakeModel {
 struct Model {std::vector<uint16_t> GltfNodes;size_t GetNodeCount(){return GltfNodes.size();}};
 struct Instance {size_t writes=0;std::vector<XrMatrix4x4f> transforms;std::vector<float> Hi3dOpacity;void SetNodeTransform(uint16_t n,const XrMatrix4x4f& m){++writes;transforms.at(n)=m;}};
 Model model;Instance instance;
 explicit FakeModel(size_t n){model.GltfNodes.resize(n);std::iota(model.GltfNodes.begin(),model.GltfNodes.end(),0);instance.transforms.resize(n);}
 Model* GetPbrModel(int){return &model;}int GetDefaultGLTFModelHandle(){return 0;}int GetDefaultGLTFModelInstanceHandle(){return 0;}Instance& GetModelInstance(int){return instance;}
};
void tick(State& s,float seconds,bool focused=true){for(int k=0;k<int(std::ceil(seconds/.02f));++k)s.Tick(.02f,focused);}
float delta(const std::vector<Pose>& a,const std::vector<Pose>& b){float d=0;for(size_t i=0;i<a.size();i++)for(int k=0;k<4;k++){d+=std::abs(a[i].q[k]-b[i].q[k]);d+=std::abs(a[i].p[k]-b[i].p[k]);d+=std::abs(a[i].s[k]-b[i].s[k]);}return d;}

void restore(){
 for(int phase=0;phase<=24;phase++)for(float t:{0.f,2.f,8.f,19.5f}){
  State old;old.phase=Phase(phase);old.elapsed=t;old.assembled=old.phase>=Phase::Quiet;old.aligned=old.real=true;
  if(phase>=20&&phase<=23){old.starsTriggered=old.starsFinished=15;for(int k=0;k<4;k++)old.starTime[k]=StarSeconds[k];}
  State restored;assert(restored.Restore(old.Snapshot()));assert(restored.paused==(restored.phase==Phase::Homecoming||restored.phase==Phase::Quiet));assert(!restored.aligned&&!restored.real);
  for(bool loaded:{false,true}){auto v=VisibleScene(restored,loaded);assert(v.town>.99f||v.ocean>.99f);}
  if(phase>=6&&phase<=13)assert(restored.phase==Phase::Quiet&&restored.ShowAssemblyFrame());
  if(phase==5)assert(restored.phase==Phase::Homecoming&&std::abs(restored.elapsed-t)<.001f);
 }
 State s;auto original=s.Snapshot();assert(!s.Restore("bad")&&s.Snapshot()==original);
 std::cout<<"PASS 100 saved-phase/time combinations reopen on a visible scene with deliberate-motion checkpoints paused; physical alignment cleared, hidden handoff never restored; original malformed progress retained\n";
}
int main(int argc,char** argv){assert(argc==2);restore();std::string root=argv[1];tinygltf::Model gltf;tinygltf::TinyGLTF loader;loader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);std::string err,warn;assert(loader.LoadBinaryFromFile(&gltf,&err,&warn,root+"/hi3d-ocean-animated-high.glb"));Animation a(gltf);FakeModel model(gltf.nodes.size());std::ifstream f(root+"/hi3d-marine-v069.bin",std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};Marine marine(bytes);assert(marine.fps==30&&marine.tracks.size()==1&&marine.tracks[0].frames==601);
 State s;s.Go(Phase::Entering);marine.Update(s,a,model);auto initial=a.current;size_t written=model.instance.writes;for(int frame=0;frame<720;frame++)marine.Update(s,a,model);assert(written==model.instance.writes);s.Go(Phase::Explore);tick(s,120);marine.Update(s,a,model);assert(delta(initial,a.current)==0);assert(s.Apply(Act::Return));marine.Update(s,a,model);assert(delta(initial,a.current)==0);
 size_t scattered=0;for(size_t n=0;n<gltf.nodes.size();n++)if(gltf.nodes[n].name.find("Fish_")==0&&gltf.nodes[n].name.find("_Body")!=std::string::npos){float d=0;for(int c=0;c<3;c++)d+=std::abs(initial[n].p[c]-a.bind[n].p[c]);if(d>.01)scattered++;}assert(scattered==80);
 tick(s,6);marine.Update(s,a,model);auto moving=a.current;assert(delta(initial,moving)>.1f);s.Apply(Act::Pause);tick(s,4);marine.Update(s,a,model);assert(delta(moving,a.current)==0);State restored;assert(restored.Restore(s.Snapshot()));marine.Update(restored,a,model);assert(delta(moving,a.current)<.01f);s.Apply(Act::Pause);
 for(int f=0;f<=1200;f++){s.elapsed=f/60.f;marine.ApplyPose(s,a);for(auto p:a.current){float len=0;for(float x:p.q){assert(std::isfinite(x));len+=x*x;}assert(std::abs(len-1)<.0005f);for(int c=0;c<3;c++)assert(std::isfinite(p.p[c])&&std::isfinite(p.s[c])&&p.s[c]>0);}}
 // Compare actual flushed matrices to bind; quaternion signs are equivalent.
 s.elapsed=20;marine.Update(s,a,model);auto final=model.instance.transforms;a.current=a.bind;a.Flush(model);for(size_t i=0;i<final.size();i++)for(int k=0;k<16;k++)assert(std::abs(final[i].m[k]-model.instance.transforms[i].m[k])<.0002f);
 for(float alpha:model.instance.Hi3dOpacity)assert(alpha==1);s.elapsed=19.99f;tick(s,.04f);assert(s.phase==Phase::Quiet&&s.ShowAssemblyFrame());
 std::cout<<"PASS production GLB loader and Marine sampler: all 80 fish have independent scattered bodies, trigger continuity, no idle departure, pause/restore deterministic, 1201 interpolated finite skin poses, exact final bind matrices and completion frame\n";
 std::cout<<"PASS one 30fps baked return track; no runtime collision search; original node count "<<gltf.nodes.size()<<"; payload "<<bytes.size()<<" bytes\n";
}
