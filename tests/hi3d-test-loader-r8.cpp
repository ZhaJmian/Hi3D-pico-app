#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "tiny_gltf.h"
#include "GltfLoader.h"
#include "PbrMaterial.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <thread>
struct Mock: Pbr::IGltfBuilder {
 int units=0,materials=0,textures=0,primitives=0,drops=0;bool fail=false,slow=false;
 void Unit(){++units;if(fail)throw std::runtime_error("Mock upload failed");if(slow)std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 std::shared_ptr<Pbr::Material> CreateMaterial()override{Unit();++materials;return std::make_shared<Pbr::Material>();}
 std::shared_ptr<Pbr::Material> CreateFlatMaterial(Pbr::RGBAColor,float,float,Pbr::RGBColor)override{return CreateMaterial();}
 void LoadTexture(const std::shared_ptr<Pbr::Material>&,Pbr::ShaderSlots::PSMaterial,const tinygltf::Image*,const tinygltf::Sampler*,bool,Pbr::RGBAColor)override{Unit();++textures;}
 Pbr::PrimitiveHandle MakePrimitive(const Pbr::PrimitiveBuilder& p,const std::shared_ptr<Pbr::Material>&)override{
  Unit();assert(!p.Vertices.empty()&&p.Indices.size()%3==0);for(auto i:p.Indices)assert(i<p.Vertices.size());
  for(const auto& v:p.Vertices){assert(std::isfinite(v.Position.x)&&std::isfinite(v.Normal.x)&&std::isfinite(v.Tangent.x));}
  return Pbr::PrimitiveHandle(uint64_t(primitives++));
 }
 void DropLoaderCaches()override{++drops;}
};
std::shared_ptr<tinygltf::Model> fixture(){
 auto m=std::make_shared<tinygltf::Model>();m->scenes.resize(1);m->scenes[0].nodes={0};m->nodes.resize(1);m->nodes[0].mesh=0;m->materials.resize(1);m->meshes.resize(1);m->buffers.resize(1);m->bufferViews.resize(1);m->accessors.resize(1);
 float vertices[]={0,0,0,1,0,0,0,1,0};auto& b=m->buffers[0].data;b.resize(sizeof(vertices));memcpy(b.data(),vertices,sizeof(vertices));m->bufferViews[0].buffer=0;m->bufferViews[0].byteLength=b.size();auto& a=m->accessors[0];a.bufferView=0;a.componentType=TINYGLTF_COMPONENT_TYPE_FLOAT;a.type=TINYGLTF_TYPE_VEC3;a.count=3;
 tinygltf::Primitive p;p.material=0;p.mode=TINYGLTF_MODE_TRIANGLES;p.attributes["POSITION"]=0;m->meshes[0].primitives.push_back(p);return m;
}
int main(int argc,char** argv){assert(argc==2);
 Mock backend;backend.slow=true;Gltf::ModelBuilder staged(fixture());std::shared_ptr<Pbr::Model> result;
 for(int i=0;i<30&&!result;++i){int before=backend.units;result=staged.BuildStep(backend,.5);assert(backend.units-before<=1);}
 assert(result&&backend.materials==1&&backend.textures==5&&backend.primitives==1&&backend.drops==1);
 bool consumed=false;try{staged.BuildStep(backend);}catch(const std::logic_error&){consumed=true;}assert(consumed);
 Gltf::ModelBuilder failed(fixture());Mock bad;bad.fail=true;bool failure=false;try{failed.BuildStep(bad);}catch(...){failure=true;}assert(failure&&bad.drops==0);
 bool invalid=false;try{failed.BuildStep(bad,0);}catch(const std::invalid_argument&){invalid=true;}assert(invalid);
 std::cout<<"PASS staged GPU-work scheduler yields after atomic resource exceeds budget, publishes only complete model, clears caches once, propagates upload failure and rejects invalid/reused calls (mock GPU)\n";
 auto gltf=std::make_shared<tinygltf::Model>();tinygltf::TinyGLTF loader;loader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);std::string err,warn;assert(loader.LoadBinaryFromFile(gltf.get(),&err,&warn,argv[1]));
 Mock actual;Gltf::ModelBuilder builder(gltf);int calls=0;while(!(result=builder.BuildStep(actual,.05)))assert(++calls<10000);assert(actual.primitives>0&&actual.materials>0&&actual.drops==1);
 std::cout<<"PASS actual runtime GLB native CPU preparation and staged mock upload; "<<actual.materials<<" material batches, "<<actual.primitives<<" primitives, "<<calls+1<<" slices; no real GPU/headset timing\n";
}
