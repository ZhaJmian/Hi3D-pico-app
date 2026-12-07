#pragma once
#include "hi3d-Contact.h"
#include "hi3d-UiProtection.h"
#include "hi3d-V069Metadata.h"
namespace Tabletop::Contact {
inline OceanMeta::Bounds StarHome(int actor){static constexpr OceanMeta::Bounds homes[]={{1.80f,.90f,.50f,1.261f,1.8f,.912f},{.65f,3.39f,.65f,.876f,.532f,.768f},{1.70f,.475f,1.f,.482f,1.f,1.180f},{1.20f,3.925f,.45f,1.106f,1.05f,1.362f}};return homes[actor];}
inline float StarAngle(int actor){constexpr float quarter=.7853981634f;return actor==0?-quarter:actor==1?quarter:actor==2?-3*quarter:3*quarter;}
template<class Current,class Emit>void VisitStars(int actor,Current current,Emit emit){auto seatShape=Shape(StarHome(actor));auto solids=[&](const auto& list){for(auto box:list){if(!Overlap(seatShape,box)){emit(box);continue;}auto opening=seatShape;for(int axis:{0,1}){float distance=std::max(0.f,(box.center[axis]+box.half[axis])-(seatShape.center[axis]+seatShape.half[axis]));opening.center[axis]+=distance*.5f;opening.half[axis]+=distance*.5f;}RestPocket(opening,box,emit);}};switch(actor){case 0:solids(StarSolids0);break;case 1:solids(StarSolids1);break;case 2:solids(StarSolids2);break;default:solids(StarSolids3);}
 float floor=std::min(0.f,seatShape.center[1]-seatShape.half[1])-.0001f;emit(Box{{0,floor-10.f,0},{80,10,80}});
 auto local=UiSafe::Yaw(StarAngle(actor));auto seat=V069::Seats[actor];for(int other=0;other<4;++other)if(other!=actor){auto motion=current(other);auto otherBox=Shape(StarHome(other));auto center=Add(otherBox.center,motion.offset);auto orientation=UiSafe::Yaw(-StarAngle(other));auto position=UiSafe::Rotate(orientation,{center[0],center[1],center[2]});auto otherSeat=V069::Seats[other];position=UiSafe::Rotate(local,UiSafe::Add(position,{otherSeat[0]-seat[0],otherSeat[1]-seat[1],otherSeat[2]-seat[2]}));otherBox.center={position.x,position.y,position.z};
 XrQuaternionf composite{},first{},animal{motion.turn[0],motion.turn[1],motion.turn[2],motion.turn[3]};XrQuaternionf_Multiply(&first,&orientation,&animal);XrQuaternionf_Multiply(&composite,&local,&first);emit(At(otherBox,{{},{composite.x,composite.y,composite.z,composite.w}}));}}
}
