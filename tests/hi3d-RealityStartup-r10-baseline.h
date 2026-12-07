#pragma once
#include <openxr/openxr.h>
#include <cmath>
namespace Tabletop {
inline constexpr int RealityLayer=69;
inline constexpr float PortalRadius=.35f;
// Place once at the real table; subsequent virtual yaw/zoom never moves it.
inline XrPosef PlaceHandoffWindow(XrVector3f table,XrVector3f eyes,float fallbackYaw){
 float dx=eyes.x-table.x,dz=eyes.z-table.z,l=std::hypot(dx,dz);
 if(l<.05f){dx=std::sin(fallbackYaw);dz=std::cos(fallbackYaw);}else{dx/=l;dz/=l;}
 float angle=std::atan2(dx,dz);
 return {{0,std::sin(angle*.5f),0,std::cos(angle*.5f)},{table.x+dx*.25f,table.y+.23f,table.z+dz*.25f}};
}
enum class RealityFailure {None,Unavailable,Initialize,Layer,Style,Start,Resume,Enable};
template<class Backend> RealityFailure BeginReality(Backend* b){
 if(!b)return RealityFailure::Unavailable;
 if(XR_FAILED(b->Initialize()))return RealityFailure::Initialize;
 if(!b->CreatePassthroughLayer(RealityLayer,XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB))return RealityFailure::Layer;
 XrPassthroughStyleFB style{XR_TYPE_PASSTHROUGH_STYLE_FB};style.textureOpacityFactor=1;style.edgeColor={0,0,0,0};
 auto fail=[&](RealityFailure why){b->EnablePassthroughLayer(RealityLayer,false);b->Pause();return why;};
 if(XR_FAILED(b->SetPassthroughLayerFBStyle(RealityLayer,style)))return fail(RealityFailure::Style);
 if(!b->Start())return fail(RealityFailure::Start);
 if(!b->ResumePassthroughLayer(RealityLayer))return fail(RealityFailure::Resume);
 // The frame enables the underlay and the alpha aperture together, after init.
 if(!b->EnablePassthroughLayer(RealityLayer,false))return fail(RealityFailure::Enable);
 return RealityFailure::None;
}
inline const char* RealityReason(RealityFailure why){
 switch(why){case RealityFailure::Unavailable:return "设备未提供现实透视扩展";case RealityFailure::Initialize:return "系统现实透视尚未就绪";case RealityFailure::Layer:return "无法创建系统现实画面层";case RealityFailure::Style:return "系统现实画面配置失败";case RealityFailure::Start:return "系统现实透视启动失败";case RealityFailure::Resume:return "系统现实画面恢复失败";case RealityFailure::Enable:return "系统现实画面提交失败";default:return "现实画面已接入";}
}
}
