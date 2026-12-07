#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "hi3d-Marine.h"
#include "hi3d-StellarLife.h"
#include "hi3d-StarContact.h"
#include "hi3d-InteractionTargets.h"
#include <cassert>
#include <fstream>
using namespace Tabletop;
int main(int argc,char** argv){assert(argc==3);std::string root=argv[1],out=argv[2];std::ifstream motion(root+"/hi3d-marine-v069.bin",std::ios::binary);Marine animal(std::vector<uint8_t>{std::istreambuf_iterator<char>(motion),{}});for(std::string name:{"ocean-animated-high","lou-runtime","xu-runtime"}){bool crab=name[0]=='o';int seat=name[0]=='l'?2:1;tinygltf::Model model;tinygltf::TinyGLTF reader;reader.SetImageLoader([](tinygltf::Image*,int,std::string*,std::string*,int,int,const unsigned char*,int,void*){return true;},nullptr);std::string error,warning;assert(reader.LoadBinaryFromFile(&model,&error,&warning,root+"/hi3d-"+name+".glb"));Animation pose(model);std::ofstream stream(out+"/hi3d-pet-"+name+".bin",std::ios::binary);assert(stream);State state;state.Go(Phase::Explore);
 auto envelope=crab?Marine::Envelope(0):Contact::StarHome(seat);auto body=Contact::Shape(envelope);std::ofstream shape(out+"/hi3d-pet-"+name+"-shape.bin",std::ios::binary);shape.write(reinterpret_cast<const char*>(body.center.data()),12);shape.write(reinterpret_cast<const char*>(body.half.data()),12);assert(shape);
 for(float angle:{-.8f,0.f,1.3f}){XrPosef scene{UiSafe::Yaw(angle),{.07f,1.1f,-.8f}};float uniform=crab?1.f:.0315f;XrVector3f scale{uniform,uniform,uniform};auto center=ModelBoundsCenter(scene,scale,envelope);auto turn=UiSafe::Yaw(.6f);assert(ModelBoundsContact(center,scene,scale,envelope,turn,0));auto miss=UiSafe::Add(center,{0,envelope.sy*.5f*uniform+.025f,0});assert(!ModelBoundsContact(miss,scene,scale,envelope,turn,.018f));float distance=2;assert(AnimalBoundsRay(UiSafe::Add(center,{0,0,.6f}),{0,0,-1},scene,scale,envelope,turn,.004f,distance));distance=2;assert(!AnimalBoundsRay(UiSafe::Add(miss,{0,0,.6f}),{0,0,-1},scene,scale,envelope,turn,.004f,distance));}
 for(int frame=0;frame<16;++frame)for(int held:{0,1}){float seconds=.13f*frame+.07f;pose.current=pose.bind;if(crab){animal.ApplyPose(state,pose);animal.life=seconds;animal.inspectionMotion[0]=float(held);animal.ApplyInspectionMotion(pose);}else for(size_t index=0;index<model.nodes.size();++index)if(!pose.matrix[index])StellarCompanionJoint(pose.current[index],model.nodes[index].name,seat,seconds,0,float(held),seconds);
  for(size_t index=0;index<pose.current.size();++index){auto matrix=pose.original[index];if(!pose.matrix[index]){auto local=pose.current[index];XrVector3f position{local.p[0],local.p[1],local.p[2]},scale{local.s[0],local.s[1],local.s[2]};XrQuaternionf turn{local.q[0],local.q[1],local.q[2],local.q[3]};XrMatrix4x4f_CreateTranslationRotationScale(&matrix,&position,&turn,&scale);}stream.write(reinterpret_cast<const char*>(matrix.m),sizeof(matrix.m));}
 }assert(stream);}}
