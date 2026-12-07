#pragma once
#include <cstdint>
namespace Tabletop {
enum class RecallStatus {Returning,Done,Obstructed};
struct GroupRecall {
 bool active=false,retried=false;uint16_t skipped=0;
 void Begin(){active=true;retried=false;skipped=0;}
 void Clear(){*this={};}
 void Blocked(int actor){if(active&&actor>=0&&actor<12)skipped|=uint16_t(1u<<actor);}
 template<class Marine> RecallStatus Advance(Marine& marine){
  const int last=marine.LastAway();if(last<0){Clear();return RecallStatus::Done;}
  int actor=marine.LastAway(skipped);
  if(actor<0&&!retried&&skipped){retried=true;skipped=0;actor=last;}
  if(actor<0){Clear();return RecallStatus::Obstructed;}
  if(!marine.returnStage[actor])marine.Recall(actor);
  return RecallStatus::Returning;
 }
};
}
