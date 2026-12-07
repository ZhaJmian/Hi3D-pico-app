#pragma once
#include <cstdint>
#include <cmath>
#include <openxr/openxr.h>
namespace Tabletop {
struct InteractionOwnership {
 uint8_t retired=0;
 static constexpr uint8_t Bit(int source){return source>=0&&source<4?uint8_t(1u<<source):0;}
 void Transfer(uint8_t owners,int incoming){retired|=owners&~Bit(incoming);}
 bool Accept(int source,bool tracked,bool held){
  const auto bit=Bit(source);
  if((retired&bit)==0)return tracked;
  if(tracked&&!held)retired&=~bit;
  return false;
 }
};
struct TakeoverDrag {
 bool candidate=false;XrVector3f start{};
 bool Step(bool valid,bool fresh,bool held,bool empty,XrVector3f now,XrVector3f right){
  if(!valid||!held||!empty){candidate=false;return false;}
  if(fresh){candidate=true;start=now;}
  auto x=now.x-start.x,y=now.y-start.y,z=now.z-start.z;
  const float lateral=std::abs(x*right.x+z*right.z);
  if(!candidate||lateral<.035f||lateral<.6f*std::sqrt(x*x+y*y+z*z))return false;
  candidate=false;return true;
 }
};
}
