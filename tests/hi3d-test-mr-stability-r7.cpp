#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-RealityPortal.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-InteractionTargets.h"
#include "../OpenXR_Native_SDK/Samples/framework/src/openxrWrapper/extensions/hi3d-CompositionOrder.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
struct Backend {
 int fail=0,calls=0,pauses=0;bool enabled=false;XrPassthroughLayerPurposeFB purpose{};float opacity=0;
 int Initialize(){++calls;return fail==1?XR_ERROR_RUNTIME_FAILURE:XR_SUCCESS;}
 bool CreatePassthroughLayer(int id,XrPassthroughLayerPurposeFB p){assert(id==69);++calls;purpose=p;return fail!=2;}
 int SetPassthroughLayerFBStyle(int id,const XrPassthroughStyleFB& s){assert(id==69&&s.edgeColor.a==0);opacity=s.textureOpacityFactor;++calls;return fail==3?XR_ERROR_RUNTIME_FAILURE:XR_SUCCESS;}
 bool Start(){++calls;return fail!=4;}
 bool ResumePassthroughLayer(int){++calls;return fail!=5;}
 bool EnablePassthroughLayer(int,bool on){enabled=on;++calls;return fail!=6;}
 bool Pause(){++pauses;return true;}
};
int main(){
 assert(BeginReality<Backend>(nullptr)==RealityFailure::Unavailable);
 for(int fail=0;fail<=6;++fail){Backend b;b.fail=fail;auto result=BeginReality(&b);
  assert(result==(fail==0?RealityFailure::None:RealityFailure(fail+1)));
  assert(!b.enabled);if(fail==0){assert(b.purpose==XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB&&b.opacity==1);}
  if(fail>=3)assert(b.pauses==1);
 }
 XrCompositionLayerProjection virtualWorld{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
 XrCompositionLayerPassthroughFB camera{XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB};
 std::vector<XrCompositionLayerBaseHeader*> layers{reinterpret_cast<XrCompositionLayerBaseHeader*>(&virtualWorld)};
 Hi3dComposition::InsertUnderlays(layers,{reinterpret_cast<XrCompositionLayerBaseHeader*>(&camera)});
 assert(layers.size()==2&&layers[0]->type==XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB&&layers[1]->type==XR_TYPE_COMPOSITION_LAYER_PROJECTION);
 std::cout<<"PASS reconstruction-layer configuration, explicit opacity, all six backend failure points, rollback, and camera-before-virtual composition order (mock backend)\n";
 State s;s.phase=Phase::Reality;assert(!s.Apply(Act::Take));
 assert(Layout({s,false,false,true,false,true},Act::RealityRetry).visible);
 assert(Layout({s,false,false,true,false,true},Act::RealityBack).visible);
 assert(!Layout({s,false,false,true,false,true},Act::Take).visible);
 auto retry=Layout({s,false,false,true,false,true},Act::RealityRetry).rect,back=Layout({s,false,false,true,false,true},Act::RealityBack).rect;assert(!Overlap(retry,back));
 assert(s.Apply(Act::RealityBack)&&s.phase==Phase::Ready&&!s.real);
 s.phase=Phase::Reality;s.real=true;assert(!s.Apply(Act::Take));assert(s.Apply(Act::Align)&&s.Apply(Act::Take));
 GripClutch clutch;for(int i=0;i<100;++i)assert(!clutch.Update(true,.9f));
 assert(!clutch.Update(true,.1f));assert(clutch.Update(true,.9f));assert(!clutch.Update(false,0));assert(!clutch.Update(true,.9f));
 assert(!clutch.Update(true,.1f));assert(clutch.Update(true,.9f));assert(!clutch.Update(true,.1f));
 std::cout<<"PASS no synthetic Take success without live passthrough/alignment; retry/back layouts; fresh controller squeeze and immediate release/loss stop\n";
 UiSafe::Placement dock;XrPosef head{{0,0,0,1},{0,1.6f,0}},panel{{0,0,0,1},{.90f,1.28f,-1.15f}};
 dock.Reset(head);std::array<XrVector3f,2> eyes{{{-.035f,1.6f,0},{.035f,1.6f,0}}};
 dock.Update(panel,.55f,{},eyes,.014f);auto initial=panel;
 for(int i=0;i<720;++i){float f=float(i)*.014f;std::array<XrVector3f,2> moving{{{-.035f+.06f*std::sin(f*3),1.6f+.03f*std::sin(f*2),.02f*std::sin(f)},{.035f+.06f*std::sin(f*3),1.6f+.03f*std::sin(f*2),.02f*std::sin(f)}}};
  assert(!dock.Update(panel,.55f,{},moving,.014f));assert(panel.position.x==initial.position.x&&panel.position.y==initial.position.y&&panel.position.z==initial.position.z);
 }
 auto conflict=UiSafe::FromMinMax({.65f,1.f,-1.15f},{1.15f,1.6f,-1.05f});
 assert(dock.Update(panel,.55f,{conflict},eyes,.014f)&&!dock.visible);
 for(int i=0;i<120;++i){auto moving=eyes;moving[0].x+=.2f*std::sin(i*.2f);moving[1].x+=.2f*std::sin(i*.2f);dock.Update(panel,.55f,{conflict},moving,.014f);assert(panel.position.x==initial.position.x);}
 for(int i=0;i<150;++i)dock.Update(panel,.55f,{conflict},eyes,.014f);
 assert(dock.visible&&UiSafe::Clear(panel,.55f,{conflict},eyes));
 std::cout<<"PASS 10 seconds of moving-eye samples keep safe UI world-fixed; conflicts hide immediately, moving users are not chased, settled safe relocation succeeds\n";
}
