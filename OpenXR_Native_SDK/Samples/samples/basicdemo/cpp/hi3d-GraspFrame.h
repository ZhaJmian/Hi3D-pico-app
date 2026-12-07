#pragma once
#include "hi3d-UiProtection.h"
namespace Tabletop {
struct GraspFrame {
 XrQuaternionf wrist{},world{0,0,0,1},baseline{0,0,0,1},original{0,0,0,1};XrVector3f offset{};bool tracked=false;
 static XrQuaternionf Multiply(XrQuaternionf left,XrQuaternionf right){XrQuaternionf product;XrQuaternionf_Multiply(&product,&left,&right);return product;}
 static XrQuaternionf Invert(XrQuaternionf value){return {-value.x,-value.y,-value.z,value.w};}
 static bool Valid(XrQuaternionf value){float norm=value.x*value.x+value.y*value.y+value.z*value.z+value.w*value.w;return std::isfinite(norm)&&std::abs(norm-1)<.012f;}
 void Begin(XrVector3f delta,XrQuaternionf orientation,XrQuaternionf sample,bool valid){offset=delta;original=orientation;baseline=world={0,0,0,1};tracked=valid&&Valid(sample);wrist=sample;}
 XrPosef Sample(XrVector3f tip,XrQuaternionf sample,bool valid,XrQuaternionf model){
  if(valid&&Valid(sample)){if(!tracked){wrist=sample;baseline=world;}world=Multiply(Multiply(sample,Invert(wrist)),baseline);tracked=true;}else tracked=false;
  return {Multiply(Multiply(Multiply(Invert(model),world),model),original),UiSafe::Add(tip,UiSafe::Rotate(world,offset))};}
};
}
