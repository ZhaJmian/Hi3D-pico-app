#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-Interaction.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
bool sample(Attention& a,int id,int n,int source=1,bool moving=false){bool hit=false;for(int i=0;i<n;++i)hit=a.Update(id,source,.02f,moving)||hit;return hit;}
int main(){
 Attention a;int fires=0;
 // Recorded symptom class: a single edge miss every 8 samples used to reset
 // the full countdown forever; now valid observation time reaches an action.
 for(int i=0;i<150;++i)if(a.Update(i%8==0?-1:4,1,.02f))++fires;
 assert(fires==1&&a.blocked);assert(!sample(a,4,250));
 // A distinct next control unlocks without searching for a blank wall.
 assert(!sample(a,9,12));assert(!a.blocked);assert(sample(a,9,65));
 a.Reset();assert(!sample(a,4,30));assert(!sample(a,-1,6));assert(sample(a,4,33));
 a.Reset();assert(!sample(a,4,35));assert(!sample(a,-1,12));assert(!sample(a,4,35));assert(sample(a,4,30));
 // Geometry relocation restarts dwell without permanently locking it.
 a.Reset();sample(a,4,40);a.Clear();assert(!sample(a,4,40));assert(sample(a,4,22));
 // Live manipulation pauses/cancels attention, then a deliberate stationary
 // look can activate without an unrelated look-away gesture.
 a.Reset();sample(a,4,40);assert(!sample(a,4,100,1,true));assert(sample(a,4,62));
 a.Reset();sample(a,4,40);assert(!sample(a,4,40,0));assert(sample(a,4,23,0));
 a.Reset();sample(a,4,10);a.Block(true);assert(!sample(a,8,200));sample(a,-1,12);assert(sample(a,8,62));
 a.Reset();assert(!a.Update(2,1,NAN));assert(!a.Update(2,1,-1));
 std::cout<<"PASS jitter/edge misses and blinks reach exactly one dwell activation; long loss/source switch/relocation/manipulation reset safely; modal look-away remains\n";
 StableRay ray;ray.Update(true,{0,1.6f,0},{0,0,-1},.014f);float rawEnergy=0,smoothEnergy=0;
 for(int i=0;i<100;++i){float dx=i%2?.012f:-.012f;ray.Update(true,{0,1.6f,0},{dx,0,-1},.014f);rawEnergy+=dx*dx;smoothEnergy+=ray.direction.x*ray.direction.x;}
 assert(smoothEnergy<rawEnergy*.15f);ray.Update(false,{},{},.08f);assert(ray.RetainSource());ray.Update(false,{},{},.08f);assert(ray.RetainSource());
 // No fabricated eye direction activates while eye input is unavailable.
 a.Reset();sample(a,4,58);assert(!a.Update(-1,1,.05f));assert(!a.Update(-1,1,.05f));assert(sample(a,4,5));
 for(int i=0;i<4;++i)ray.Update(false,{},{},.05f);assert(!ray.RetainSource());
 ray.Update(true,{0,1.6f,0},{.5f,0,-1},.014f);assert(ray.direction.x>.4f); // saccade is not dragged across intervening buttons
 assert(!ray.Update(true,{NAN,0,0},{0,0,-1},.014f));
 std::cout<<"PASS filtered angular tremor energy <15% of raw; eye blinks retain source but cannot execute stale targets; deliberate saccade follows immediately\n";
 PinchRecognizer pinch;int presses=0;
 for(int i=0;i<8;++i)assert(!pinch.Update(true,.015f,.065f,.014f)); // already closed on appearance is not a click
 for(int i=0;i<8;++i)assert(!pinch.Update(true,.052f,.065f,.014f));
 for(int i=0;i<12;++i)if(pinch.Update(true,.020f,.065f,.014f))++presses;
 assert(presses==1&&pinch.down);
 for(int i=0;i<6;++i)assert(!pinch.Update(false,0,0,.014f));
 for(int i=0;i<12;++i)assert(!pinch.Update(true,.020f,.065f,.014f));
 for(int i=0;i<8;++i)assert(!pinch.Update(true,.052f,.065f,.014f));
 for(int i=0;i<12;++i)if(pinch.Update(true,.020f,.065f,.014f))++presses;
 assert(presses==2);
 for(int i=0;i<20;++i)pinch.Update(false,0,0,.014f);
 for(int i=0;i<12;++i)assert(!pinch.Update(true,.020f,.065f,.014f));
 struct Hit{int id;Act act;};Hit eye{5,Act::Wake},hand{6,Act::Reset};auto selected=ConfirmTarget(eye,hand);assert(selected.id==5);
 State state;assert(state.Apply(selected.act));assert(state.phase!=Phase::Town); // the interaction actually runs a function
 eye.id=-1;assert(ConfirmTarget(eye,hand).id==6);hand.id=-1;assert(ConfirmTarget(eye,hand).id==-1);
 std::cout<<"PASS pinch debounce, size-aware thresholds, release-to-rearm, no double fire across short hand loss; gaze-priority confirmation executes scene action\n";
}
