#define Tabletop R10Tabletop
#include "hi3d-RealityStartup-r10-baseline.h"
#undef Tabletop
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-RealityPortal.h"
#include "../OpenXR_Native_SDK/Samples/framework/src/openxrWrapper/extensions/hi3d-CompositionOrder.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
struct DefaultBackend {
 int fail=0,pauses=0;bool enabled=false;std::vector<std::string> calls;
 int Initialize(){calls.push_back("init");return fail==1?XR_ERROR_RUNTIME_FAILURE:XR_SUCCESS;}
 bool CreatePassthroughLayer(int id,XrPassthroughLayerPurposeFB purpose){assert(id==69&&purpose==XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB);calls.push_back("layer");return fail!=2;}
 bool Start(){calls.push_back("start");return fail!=3;}
 bool ResumePassthroughLayer(int id){assert(id==69);calls.push_back("resume");return fail!=4;}
 bool EnablePassthroughLayer(int id,bool value){assert(id==69);calls.push_back(value?"enable":"disable");enabled=value;return fail!=(value?6:5);}
 bool Pause(){++pauses;calls.push_back("pause");return true;}
 // Deliberately no style method: default MR cannot depend on that API.
};
struct StyleRejectingBackend:DefaultBackend {
 int styles=0;
 int SetPassthroughLayerFBStyle(int,const XrPassthroughStyleFB&){++styles;return XR_ERROR_FEATURE_UNSUPPORTED;}
};
int main(){
 StyleRejectingBackend old;
 assert(R10Tabletop::BeginReality(&old)==R10Tabletop::RealityFailure::Style);
 assert(old.styles==1&&old.pauses==1&&!old.enabled);
 for(auto& call:old.calls)assert(call!="start"&&call!="resume");
 std::cout<<"REPRODUCED r10: style failure blocks otherwise working passthrough before Start/Resume\n";
 StyleRejectingBackend current;
 assert(Tabletop::BeginReality(&current)==Tabletop::RealityFailure::None);
 assert(current.EnablePassthroughLayer(69,true));
 assert(current.styles==0&&current.pauses==0&&current.enabled);
 assert((current.calls==std::vector<std::string>{"init","layer","start","resume","disable","enable"}));
 std::cout<<"PASS r11 production startup: rejecting style is never called; original-camera Start/Resume/underlay enable succeeds\n";
 assert(Tabletop::BeginReality<DefaultBackend>(nullptr)==Tabletop::RealityFailure::Unavailable);
 const Tabletop::RealityFailure expected[]={Tabletop::RealityFailure::None,Tabletop::RealityFailure::Initialize,Tabletop::RealityFailure::Layer,Tabletop::RealityFailure::Start,Tabletop::RealityFailure::Resume,Tabletop::RealityFailure::Enable};
 for(int fail=0;fail<=5;++fail){DefaultBackend b;b.fail=fail;assert(Tabletop::BeginReality(&b)==expected[fail]);assert(!b.enabled);if(fail>=3)assert(b.pauses==1);}
 DefaultBackend activation; // Final activation is separately checked by StartMR.
 activation.fail=6;assert(Tabletop::BeginReality(&activation)==Tabletop::RealityFailure::None);
 assert(!activation.EnablePassthroughLayer(69,true));
 XrCompositionLayerProjection scene{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
 scene.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
 XrCompositionLayerPassthroughFB camera{XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB};
 std::vector<XrCompositionLayerBaseHeader*> layers{reinterpret_cast<XrCompositionLayerBaseHeader*>(&scene)};
 Hi3dComposition::InsertUnderlays(layers,{reinterpret_cast<XrCompositionLayerBaseHeader*>(&camera)});
 assert(layers.size()==2&&layers[0]->type==XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB&&layers[1]->type==XR_TYPE_COMPOSITION_LAYER_PROJECTION);
 std::cout<<"PASS startup compiles with no style capability, genuine init/layer/start/resume/enable failures stay failures; camera underlay precedes alpha-enabled scene (mock runtime)\n";
}
