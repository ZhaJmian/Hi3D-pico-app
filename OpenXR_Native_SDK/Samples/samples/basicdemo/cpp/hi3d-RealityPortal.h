#pragma once
#include <openxr/openxr.h>
namespace Tabletop {
inline constexpr int RealityLayer=69;
// Style retains its historical diagnostic value; startup uses runtime defaults.
enum class RealityFailure {None,Unavailable,Initialize,Layer,Style,Start,Resume,Enable};
template<class Backend> RealityFailure BeginReality(Backend* b){
 if(!b)return RealityFailure::Unavailable;
 if(XR_FAILED(b->Initialize()))return RealityFailure::Initialize;
 if(!b->CreatePassthroughLayer(RealityLayer,XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB))return RealityFailure::Layer;
 auto fail=[&](RealityFailure why){b->EnablePassthroughLayer(RealityLayer,false);b->Pause();return why;};
 // No tint, edge effect or custom opacity is needed for full-scene MR.
 // A runtime's optional style handling must not gate its camera passthrough.
 if(!b->Start())return fail(RealityFailure::Start);
 if(!b->ResumePassthroughLayer(RealityLayer))return fail(RealityFailure::Resume);
 // The frame enables the real-world underlay after startup succeeds.
 if(!b->EnablePassthroughLayer(RealityLayer,false))return fail(RealityFailure::Enable);
 return RealityFailure::None;
}
inline const char* RealityReason(RealityFailure why){
 switch(why){case RealityFailure::Unavailable:return "设备未提供现实透视扩展";case RealityFailure::Initialize:return "系统现实透视尚未就绪";case RealityFailure::Layer:return "无法创建系统现实画面层";case RealityFailure::Style:return "系统现实画面配置失败";case RealityFailure::Start:return "系统现实透视启动失败";case RealityFailure::Resume:return "系统现实画面恢复失败";case RealityFailure::Enable:return "系统现实画面提交失败";default:return "现实画面已接入";}
}
}
