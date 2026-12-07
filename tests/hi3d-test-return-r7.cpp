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
void states(){
 State s;assert(!s.Apply(Act::Return));s.Apply(Act::Wake);tick(s,7.1f);assert(s.phase==Phase::Entry);s.Apply(Act::Enter);tick(s,4.3f);assert(s.phase==Phase::Explore&&!s.assembled&&!s.ShowAssemblyFrame());
 tick(s,120);assert(s.phase==Phase::Explore&&!s.ShowAssemblyFrame());assert(!s.Apply(Act::Reveal));assert(s.Apply(Act::Return));assert(s.phase==Phase::Homecoming);tick(s,5);float t=s.elapsed;assert(!s.Apply(Act::Return)&&s.elapsed==t);s.Apply(Act::Pause);tick(s,10);assert(s.elapsed==t);s.Apply(Act::Pause);tick(s,10,false);assert(s.elapsed==t);
 State recovered;assert(recovered.Restore(s.Snapshot()));assert(recovered.phase==Phase::Homecoming&&recovered.paused&&!recovered.ShowAssemblyFrame());recovered.Apply(Act::Pause);tick(recovered,20-recovered.elapsed-.1f);assert(recovered.phase==Phase::Homecoming&&!recovered.ShowAssemblyFrame());tick(recovered,.2f);assert(recovered.phase==Phase::Quiet&&recovered.assembled&&recovered.ShowAssemblyFrame());
 s=recovered;tick(s,4.1f);assert(s.phase==Phase::Keyreturn&&s.ShowAssemblyFrame());tick(s,2.7f);assert(s.phase==Phase::Ready&&s.ShowAssemblyFrame());State saved;assert(saved.Restore(s.Snapshot())&&saved.ShowAssemblyFrame());assert(s.Apply(Act::Reveal)&&!s.ShowAssemblyFrame());s.real=true;tick(s,4.7f);assert(s.phase==Phase::Reality);assert(!s.Apply(Act::Take));State safe;assert(safe.Restore(s.Snapshot())&&safe.phase==Phase::Ready&&safe.ShowAssemblyFrame());assert(s.Apply(Act::Align));assert(s.Apply(Act::Take));assert(s.Apply(Act::Continue));tick(s,3.7f);tick(s,24.1f);assert(s.phase==Phase::Complete&&!s.ShowAssemblyFrame());
 assert(s.Apply(Act::WakeStars));s.Apply(Act::StarsLoad);s.Go(Phase::StellarEntry);s.Apply(Act::StarsEnter);tick(s,4.3f);for(int i=0;i<4;i++)assert(s.Apply(Act::StarCall,i));tick(s,11.1f);assert(s.phase==Phase::StellarConverge);tick(s,8.1f);s.Apply(Act::StarKey);tick(s,12.1f);assert(s.phase==Phase::StellarFinale);s.Apply(Act::StarsReturn);tick(s,3.7f);assert(s.phase==Phase::Complete);s.Apply(Act::Reset);assert(s.phase==Phase::Town&&!s.assembled&&!s.ShowAssemblyFrame());assert(!s.Restore("6901 4 0 0 0 0 0 0 0 0 0 0 0"));
 std::cout<<"PASS manual return only; no timed departure/autostart; duplicate/focus/pause protection; completion-gated frame; recovery/reset; downstream handoff and stellar flow\n";
}
void geometry(){auto frame=CreateAssemblyFrame(OceanMeta::Ocean);assert(frame.vertices.size()==96&&frame.indices.size()==432);for(auto p:frame.vertices)for(int i=0;i<3;i++)assert(std::isfinite(p[i])&&p[i]>=frame.min[i]-.000651f&&p[i]<=frame.max[i]+.000651f);for(auto i:frame.indices)assert(i<frame.vertices.size());for(size_t i=0;i<frame.indices.size();i+=3){auto p=frame.vertices[frame.indices[i]],q=frame.vertices[frame.indices[i+1]],r=frame.vertices[frame.indices[i+2]];float a[3],b[3];for(int j=0;j<3;++j){a[j]=q[j]-p[j];b[j]=r[j]-p[j];}float x=a[1]*b[2]-a[2]*b[1],y=a[2]*b[0]-a[0]*b[2],z=a[0]*b[1]-a[1]*b[0];assert(x*x+y*y+z*z>1e-14f);}std::cout<<"PASS native 12-edge frame; bounds fit completed source model; 96 vertices/144 nondegenerate triangles\n";}
int main(int argc,char** argv){assert(argc==2);states();geometry();std::string root=argv[1];tinygltf::Model gltf;tinygltf::TinyGLTF loader;loader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);std::string err,warn;assert(loader.LoadBinaryFromFile(&gltf,&err,&warn,root+"/hi3d-ocean-animated-high.glb"));Animation a(gltf);FakeModel model(gltf.nodes.size());std::ifstream f(root+"/hi3d-marine-v069.bin",std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};Marine marine(bytes);
 State s;s.Go(Phase::Entering);marine.Update(s,a,model);auto initial=a.current;size_t written=model.instance.writes;for(int frame=0;frame<720;++frame)marine.Update(s,a,model);assert(model.instance.writes==written);std::cout<<"PASS unchanged ocean pose does not upload bone transforms over 720 idle frames\n";s.Go(Phase::Explore);tick(s,120);marine.Update(s,a,model);assert(delta(initial,a.current)==0);
 const char* actors[]={"Fish_School","Whale_Primary","Whale_School_0","Whale_School_1","Jellyfish_Left","Jellyfish_Right","Plankton_Jelly_0","Plankton_Jelly_1","Plankton_Jelly_2","Plankton_Jelly_3","Submarine_Primary","Submarine_Small","Crab"};
 for(auto name:actors){auto it=std::find_if(gltf.nodes.begin(),gltf.nodes.end(),[&](const auto& n){return n.name==name;});assert(it!=gltf.nodes.end());size_t i=it-gltf.nodes.begin();float d=0;for(int c=0;c<3;c++)d+=std::abs(initial[i].p[c]-a.bind[i].p[c]);assert(d>.01f);}for(auto v:model.instance.Hi3dOpacity)assert(v==1);
 assert(s.Apply(Act::Return));marine.Update(s,a,model);assert(delta(initial,a.current)==0);tick(s,6);marine.Update(s,a,model);assert(delta(initial,a.current)>.01f);auto moving=a.current;s.Apply(Act::Pause);tick(s,5);marine.Update(s,a,model);assert(delta(moving,a.current)==0);s.Apply(Act::Pause);tick(s,14.1f);assert(s.ShowAssemblyFrame());marine.Update(s,a,model);assert(delta(a.current,a.bind)<.002f);for(auto v:model.instance.Hi3dOpacity)assert(v==1);for(auto m:model.instance.transforms)for(float v:m.m)assert(std::isfinite(v));
 std::cout<<"PASS actual high GLB: 13 visible scattered roots; entering/waiting/trigger poses continuous; forward return moves real joints; all roots and bones finish at bind pose; opacity remains visible\n";
 std::cout<<"SCOPE CPU state/geometry/data only; native stereo, frame appearance and headset performance remain unverified.\n";
}
