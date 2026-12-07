#include "hi3d-TrackedInput.h"
#include "hi3d-Interaction.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
int main(){
 GazeTap tap;XrVector3f hand{.2f,.9f,-.4f};
 auto hold=[&](int frames,int id=100,int source=1,bool valid=true,XrVector3f p={.2f,.9f,-.4f}){while(frames--)assert(!tap.Step(true,valid,id,source,p,.02f));};
 tap.Begin(100,1,hand);hold(7);assert(tap.Step(false,true,100,1,hand,.02f));assert(!tap.Active());
 tap.Begin(100,1,hand);hold(25);assert(!tap.Step(false,true,100,1,hand,.02f));
 tap.Begin(100,1,hand);hold(4);hold(1,120);hold(3);assert(!tap.Step(false,true,100,1,hand,.02f));
 tap.Begin(100,1,hand);hold(4);hold(1,100,0,false);assert(!tap.Step(false,true,100,1,hand,.02f));
 tap.Begin(100,1,hand);hold(1,100,1,true,{.25f,.9f,-.4f});hold(8);assert(!tap.Step(false,true,100,1,hand,.02f));
 Attention a;int hits=0;for(int i=0;i<35;i++)hits+=a.Update(100,1,.02f);
 assert(hits==0);float progress=a.Progress();for(int i=0;i<4;i++)assert(!a.Update(-1,1,.02f,false,Attention::Seconds,false));assert(a.Progress()==progress);
 for(int i=0;i<70;i++)assert(!a.Update(100,1,.02f,true));assert(a.Progress()==0);
 for(int i=0;i<75;i++)hits+=a.Update(100,1,.02f);assert(hits==1&&a.blocked);
 for(int i=0;i<20;i++)assert(!a.Update(-1,1,.02f,false,Attention::Seconds,false));assert(a.blocked);
 for(int i=0;i<12;i++)assert(!a.Update(-1,1,.02f));assert(!a.blocked);
 std::cout<<"PASS: short gaze confirm on release, hold/motion/target/source cancellation, blink and manipulation arbitration\n";
}
