#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-Interaction.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace Tabletop;
bool look(Attention& a,int target,int frames,int source=1,bool manipulating=false){bool fired=false;for(int i=0;i<frames;++i)fired=a.Update(target,source,.02f,manipulating)||fired;return fired;}
int main(){
 Attention a;
 assert(!look(a,4,30));assert(!look(a,5,40));assert(!look(a,-1,1));assert(!look(a,5,50));
 assert(look(a,5,32));assert(a.blocked);assert(!look(a,5,400));
 assert(!look(a,8,200)); // Replacing a button under the eyes must not chain-trigger it.
 assert(!look(a,-1,12));assert(!a.blocked);assert(look(a,8,81));
 look(a,-1,12);assert(!look(a,2,50));assert(!look(a,2,50,0)); // eye -> head clears partial dwell
 assert(look(a,2,35,0));
 look(a,-1,12,0);look(a,2,60,0);assert(!look(a,2,200,0,true));assert(a.blocked);
 look(a,-1,12,0);assert(look(a,2,81,0)); // manipulation release then a deliberate new look
 a.Block();look(a,-1,12);assert(!look(a,10,50));a.Block(); // focus loss cancels a partial dwell
 assert(!look(a,10,200));look(a,-1,12);assert(look(a,10,81));
 PinchGate p;assert(!p.Update(true,.020f));assert(!p.Update(true,.05f));assert(p.Update(true,.02f));assert(!p.Update(true,.02f));assert(!p.Update(false,0));assert(!p.Update(true,.02f));
 assert(Elevation(2)==.4f&&Elevation(-2)==-.22f&&Elevation(NAN)==0);
 for(float eyes:{.5f,1.1f,1.7f})for(float table:{.2f,.7f,1.4f,2.f})assert(TableHeight(table,eyes)<=eyes-.1799f);
 std::cout<<"PASS gaze target changes, source changes, deliberate look-away, no chained activation, manipulation/focus cancellation, pinch hysteresis and view limits\n";
 std::vector<std::pair<Act,int>> actions;
 for(int act=0;act<=int(Act::Cancel);++act){Act x=Act(act);int n=x==Act::Nudge?6:x==Act::ViewStep?8:x==Act::StarCall?4:1;for(int i=0;i<n;++i)actions.push_back({x,n>1?i:-1});}
 int contexts=0;
 for(int phase=0;phase<=int(Phase::StellarReturn);++phase)for(int bits=0;bits<128;++bits){
  State s;s.phase=Phase(phase);s.assembled=phase>=int(Phase::Quiet);s.paused=bits&1;s.real=bits&2;s.aligned=bits&4;
  bool confirm=bits&8,view=bits&16,ready=bits&32,failed=bits&64;
  if(view&&(s.IsPortal()||s.paused||confirm||!ready||failed))continue;
  std::vector<UiRect> shown;for(auto [act,index]:actions){auto b=Layout({s,confirm,view,ready,failed,ready},act,index);if(!b.visible)continue;
   assert(b.rect.x>=24&&b.rect.y>=250&&b.rect.x+b.rect.w<=776&&b.rect.y+b.rect.h<650);
   for(auto old:shown){if(Overlap(old,b.rect))std::cerr<<"overlap phase="<<phase<<" bits="<<bits<<" act="<<int(act)<<" index="<<index<<" y="<<b.rect.y<<" oldY="<<old.y<<"\n";assert(!Overlap(old,b.rect));}shown.push_back(b.rect);
   if(confirm)assert(act==Act::Confirm||act==Act::Cancel);
   if(view)assert(act==Act::ViewStep||act==Act::Recenter||act==Act::ViewMenu||act==Act::Pause);
  }++contexts;
 }
 State s;s.phase=Phase::Explore;assert(Layout({s,false,false,true,false,true},Act::Return).visible);
 assert(!Layout({s,false,true,true,false,true},Act::Return).visible);
 s.phase=Phase::Homecoming;assert(!Layout({s,false,false,true,false,true},Act::Return).visible);
 s.phase=Phase::Reality;s.real=true;assert(Layout({s,false,false,true,false,true},Act::Align).visible);assert(!Layout({s,false,false,true,false,true},Act::Take).visible);
 s.aligned=true;assert(Layout({s,false,false,true,false,true},Act::Take).visible);
 s.phase=Phase::Entry;assert(!Layout({s,false,false,true,false,false},Act::Enter).visible);
 std::cout<<"PASS "<<contexts<<" reachable/safe UI contexts: non-overlapping on-panel buttons, modal exclusivity, readiness and phase gating\n";
}
