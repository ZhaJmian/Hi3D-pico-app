#pragma once
#include "hi3d-Animation.h"
namespace Tabletop {
// Dragon, mouse, dog and pig share semantic joint roles but differ in cadence.
inline void StellarCompanionJoint(Pose& joint,const std::string& name,int actor,float life,float response,float hand,float responseClock){
 struct Style {float speed,neck,tail,stride;};
 constexpr Style styles[]={{3.0f,.18f,.21f,0.f},{6.1f,.13f,.16f,.15f},{4.7f,.11f,.25f,.22f},{3.5f,.09f,.29f,.15f}};
 auto cfg=styles[actor];const float t=life*cfg.speed;
 if(actor==0&&(name=="Companion_Spine_1"||name=="Companion_Spine_2"||name=="Companion_Tail_1"||name=="Companion_Tail_2")){
  const bool tail=name[10]=='T';const float phase=name.back()=='2'?.95f:.34f;
  const float wave=t*(tail?.92f:.65f)-phase;
  const float amp=(tail?.051f:.029f)+hand*(tail?.10f:.065f)+response*(tail?.046f:.073f);
  BendJoint(joint,amp*std::sin(wave),amp*.68f*std::sin(wave*.86f+.83f));
 }else if(name=="Companion_Head"||name=="Companion_Neck"){
  const bool neck=name=="Companion_Neck";const float wave=t-(neck?.5f:0.f);
  BendJoint(joint,(.032f+hand*cfg.neck)*std::sin(wave)+.075f*response,neck?.015f*std::cos(wave):.026f*std::sin(wave*.55f));
 }else if(name=="Companion_Tail"){
  BendJoint(joint,(.026f+hand*.10f)*std::sin(t-.65f),(.068f+response*.14f+hand*cfg.tail)*std::sin(t*1.09f-1.f));
 }else if(name.find("Companion_Leg_")==0){
  const float side=(name=="Companion_Leg_1_1"||name=="Companion_Leg_-1_-1")?0.f:3.14159265f;
  BendJoint(joint,response*.135f*std::sin(responseClock*7.5f+side)+hand*cfg.stride*std::sin(t+side),hand*.018f*std::cos(t+side));
 }else if(name=="Companion_Root"&&(actor==0||actor==1)){
  joint.p[1]+=(.011f+.017f*hand)*std::sin(t*.53f)+.048f*response;
 }
}
}
