#pragma once
#include "hi3d-TrackedInput.h"
namespace Tabletop {
struct DeskDrag {int owner=-1;bool mode=false,armed[4]{};XrVector3f origin{},start{},preview{};
 void Begin(XrVector3f p){*this=DeskDrag{};mode=true;origin=preview=p;}
 enum Result{None,Start,Move,Commit,Lost};
 Result Sample(int id,bool valid,bool held,bool ui,XrVector3f p,float eyes){if(!mode)return None;if(!valid||!Finite(p)){armed[id]=false;if(owner==id){preview=origin;owner=-1;return Lost;}return None;}if(!held){armed[id]=true;if(owner==id){owner=-1;mode=false;return Commit;}return None;}if(owner<0&&armed[id]){armed[id]=false;if(ui)return None;owner=id;start=p;return Start;}if(owner!=id)return None;
 XrVector3f d{p.x-start.x,p.y-start.y,p.z-start.z};float len=d.x*d.x+d.y*d.y+d.z*d.z;if(len>1.5f*1.5f){owner=-1;preview=origin;return Lost;}preview={origin.x+d.x,std::min(origin.y+d.y,eyes-.12f),origin.z+d.z};return Move;}
};}
