#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-UiProtectionData.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-OceanMetadata.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-BrandTheme.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <cstring>
using namespace UiSafe;
float Linear(float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);}
float Luma(Hi3dBrand::Color c){return .2126f*Linear(c.r)+.7152f*Linear(c.g)+.0722f*Linear(c.b);}
float Contrast(Hi3dBrand::Color a,Hi3dBrand::Color b){return (std::max(Luma(a),Luma(b))+.05f)/(std::min(Luma(a),Luma(b))+.05f);}
struct Motion {std::vector<uint32_t> nodes;uint32_t frames,count,fps;std::vector<float> values;};
std::vector<Motion> ReadReturn(const char* path){std::ifstream f(path,std::ios::binary);assert(f);auto u=[&](){uint32_t x;f.read(reinterpret_cast<char*>(&x),4);assert(f);return x;};assert(u()==0x39363048);auto version=u(),fps=u(),count=u();assert(version==2&&fps==30&&count==1);std::vector<Motion> out;for(uint32_t i=0;i<count;++i){auto kind=u();u();Motion t;t.fps=fps;t.count=u();t.frames=u();assert(t.frames==601&&t.count>0&&t.count<=1000);for(uint32_t j=0;j<t.count;++j)t.nodes.push_back(u());t.values.resize(size_t(t.frames)*t.count*11);f.read(reinterpret_cast<char*>(t.values.data()),t.values.size()*4);assert(f);if(kind==1)out.push_back(std::move(t));}assert(out.size()==1);return out;}
std::vector<XrMatrix4x4f> ReturnLocals(const Motion& t,float seconds){const auto& data=UiSafeData::Models[1];std::vector<XrMatrix4x4f> out;for(size_t i=0;i<data.nodeCount;++i)out.push_back(data.nodes[i].local);size_t frame=std::min(size_t(seconds*t.fps),size_t(t.frames-1));for(size_t i=0;i<t.count;++i){auto v=t.values.data()+(frame*t.count+i)*11;XrVector3f pos{v[0],v[1],v[2]},scale{v[7],v[8],v[9]};XrQuaternionf q{v[3],v[4],v[5],v[6]};XrMatrix4x4f_CreateTranslationRotationScale(&out.at(t.nodes[i]),&pos,&q,&scale);}return out;}
std::vector<Box> ModelBoxes(int slot,float angle,float zoom,XrVector3f center,const std::vector<XrMatrix4x4f>* locals=nullptr){auto b=slot==0?OceanMeta::Town:OceanMeta::Ocean;float scale=(slot==0?1.08f/std::max({b.sx,b.sz,b.sy*1.7f}):1.06f)*zoom;auto q=Yaw(angle);auto offset=Rotate(q,{b.cx*scale,(b.cy-b.sy*.5f)*scale,b.cz*scale});return ProtectedBoxes(UiSafeData::Models[slot],locals,{q,Sub(center,offset)},{scale,scale,scale});}
void Color(std::ostream& o,Hi3dBrand::Color c){o<<'['<<int(std::round(c.r*255))<<','<<int(std::round(c.g*255))<<','<<int(std::round(c.b*255))<<']';}
int main(int argc,char** argv){assert(argc==3);auto motion=ReadReturn(argv[1]);std::vector<std::vector<XrMatrix4x4f>> poses;for(float s:{0.f,7.f,14.f,20.f})poses.push_back(ReturnLocals(motion[0],s));
 int cases=0,shown=0;bool oldOverlap=false;
 for(float zoom:{.6f,1.f,1.5f})for(int turn=0;turn<8;++turn)for(float hx:{-.35f,0.f,.35f})for(float hz:{-.25f,0.f,.25f})for(float elevation:{-.22f,0.f,.4f})for(int mode=0;mode<6;++mode){
  XrPosef head{{0,0,0,1},{hx,1.6f,hz}};XrVector3f center{0,1.08f-elevation,-1.12f};std::array<XrVector3f,2> eyes{Add(head.position,{-.035f,0,0}),Add(head.position,{.035f,0,0})};
  std::vector<Box> scene;if(mode<5)scene=ModelBoxes(mode?1:0,turn*3.14159265f/4-(mode?.72f:0.f),zoom,center,mode?&poses[mode-1]:nullptr);
  if(mode==5){float r=.45f*zoom;scene.push_back(FromMinMax(Sub(center,{r,.02f,r}),Add(center,{r,.40f*zoom,r})));auto key=Add(center,{.50f*zoom+.08f,.115f*zoom,.06f*zoom});float k=.08f*zoom;scene.push_back(FromMinMax(Sub(key,{k,k,k}),Add(key,{k,k,k})));}
  XrPosef panel{{0,0,0,1},{.74f,1.28f,-1.14f}};if(!Clear(panel,.55f,scene,eyes))oldOverlap=true;
  bool visible=Choose(panel,.55f,scene,eyes,{{0,0,0,1},{0,1.6f,0}});if(hx==0&&hz==0&&elevation==0&&(mode==0||mode==1||mode==4)&&!visible){std::cerr<<"normal hidden zoom="<<zoom<<" turn="<<turn<<" mode="<<mode<<"\n";assert(visible);}if(visible){assert(Clear(panel,.55f,scene,eyes));++shown;}++cases;
 }
 std::cerr<<"placement scenarios="<<cases<<" safely visible="<<shown<<" oldOverlap="<<oldOverlap<<"\n";
 for(int slot=0;slot<2;++slot){auto b=Bounds(UiSafeData::Models[slot],nullptr,{{0,0,0,1},{0,0,0}},{1,1,1});std::cerr<<"source "<<slot<<" min="<<b.points[0].x<<","<<b.points[0].y<<","<<b.points[0].z<<" max="<<b.points[7].x<<","<<b.points[7].y<<","<<b.points[7].z<<"\n";}
 assert(oldOverlap&&shown>cases*.75f);
 // Regression: a look at a safe dock never moves it or resets attention.
 XrPosef home{{0,0,0,1},{0,1.6f,0}},dock{{0,0,0,1},{.9f,1.28f,-1.15f}};
 std::array<XrVector3f,2> stereo{{{-.035f,1.6f,0},{.035f,1.6f,0}}};
 Placement placement;placement.Reset(home);placement.Update(dock,.55f,{},stereo,.02f);auto initial=dock;
 for(int i=0;i<100;++i){assert(!placement.Update(dock,.55f,{},stereo,.02f));assert(placement.visible);assert(dock.position.x==initial.position.x);}
 auto crossing=FromMinMax({.65f,1.f,-1.15f},{1.15f,1.6f,-1.05f});
 assert(placement.Update(dock,.55f,{crossing},stereo,.02f));assert(!placement.visible); // hidden in the first conflicting frame
 for(int i=0;i<20;++i)placement.Update(dock,.55f,{crossing},stereo,.02f);
 if(placement.visible)assert(Clear(dock,.55f,{crossing},stereo));
 std::cout<<"PASS stable scene dock, immediate conflict suppression, delayed safe relocation and no repeated attention resets\n";
 // Partial near-plane boxes must never be accidentally treated as empty space.
 auto front=FromMinMax({-.1f,-.1f,-.1f},{.1f,.1f,.1f});std::array<XrVector3f,2> eyes{{{-.035f,0,0},{.035f,0,0}}};
 XrPosef panel{{0,0,0,1},{0,0,-1}};assert(!Clear(panel,.55f,{front},eyes));
 // One-eye clearance is not sufficient at a grazing panel/model boundary.
 bool stereoDifference=false;
 for(int i=0;i<200;++i){float x=.36f+i*.0005f;auto b=FromMinMax({x,-.2f,-.91f},{x+.006f,.2f,-.90f});XrPosef p{{0,0,0,1},{.75f,0,-1}};
  bool left=Clear(p,.55f,{b},{eyes[0],eyes[0]}),right=Clear(p,.55f,{b},{eyes[1],eyes[1]});if(left!=right){assert(!Clear(p,.55f,{b},eyes));stereoDifference=true;break;}}
 assert(stereoDifference);
 for(bool hot:{false,true})for(bool active:{false,true}){auto s=Hi3dBrand::Style(true,hot,active);assert(Contrast(s.background,s.text)>7);auto n=Hi3dBrand::Style(false,hot,active);assert(Contrast(n.background,n.text)>4.5f);}
 std::ofstream json(argv[2]);json<<"{\"brand\":";Color(json,Hi3dBrand::Accent);json<<",\"hover\":";Color(json,Hi3dBrand::Hover);json<<",\"active\":";Color(json,Hi3dBrand::Active);json<<",\"background\":";Color(json,Hi3dBrand::Background);json<<",\"secondary\":";Color(json,Hi3dBrand::Secondary);json<<",\"primaryContrast\":"<<Contrast(Hi3dBrand::Accent,Hi3dBrand::DarkText)<<",\"cases\":"<<cases<<",\"clearVisible\":"<<shown<<",\"hiddenConservatively\":"<<cases-shown<<"}\n";
 std::cout<<"PASS existing fixed panel overlap reproduced; "<<cases<<" actual-source rigid/return-pose, zoom, rotation, elevation and head-position scenarios; "<<shown<<" visible safely, "<<cases-shown<<" conservatively hidden\n";
 std::cout<<"PASS stereo-only boundary conflict and near-plane straddling rejected; public brand states and readable contrast checked\n";
}
