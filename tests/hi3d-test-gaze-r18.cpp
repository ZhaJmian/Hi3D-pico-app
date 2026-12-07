#include "hi3d-InteractionTargets.h"
#include "hi3d-SceneGestures.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
int main(){
 State s;EntryIntent entry;Attention gaze;std::array<bool,8> r{};r[0]=true;
 auto watch=[&](int id,int n){int hits=0;while(n--)hits+=gaze.Update(id,1,.01f);return hits;};
 auto tick=[&](int n){while(n--){auto old=s.phase;s.Tick(.01f,true);if(s.phase!=old)entry.OnTransition(old,s.phase);}};
 assert(watch(100,30)==0&&watch(100,120)==1&&s.Apply(Act::Wake));tick(225);assert(s.phase==Phase::Entry&&!entry.Ready(s.phase,r));r[1]=true;assert(entry.Ready(s.phase,r)&&s.Apply(Act::Enter));tick(430);assert(s.phase==Phase::Explore);
 assert(watch(1090,150)==1&&s.Apply(Act::Return));tick(1980);assert(!s.assembled);tick(25);assert(s.ShowAssemblyFrame());tick(410);assert(s.phase==Phase::Reality&&s.ShowAssemblyFrame()&&!s.Apply(Act::Align));s.real=true;
 assert(watch(150,175)==1&&s.Apply(Act::Align)&&!s.ShowAssemblyFrame());assert(!CanPickUp(s,false,true)&&!CanPickUp(s,true,false)&&CanPickUp(s,true,true));s.paused=true;assert(!CanPickUp(s,true,true));s.paused=false;
 PickupTap t;for(int i=0;i<12;i++)assert(!t.Step(true,!i,true,.01f));assert(t.Step(true,false,false,.01f)&&!t.Step(true,false,false,.01f));for(int i=0;i<60;i++)assert(!t.Step(true,!i,true,.01f));assert(!t.Step(true,false,false,.01f));for(int i=0;i<10;i++)assert(!t.Step(i!=6,!i,true,.01f));assert(!t.Step(true,false,false,.01f));
 assert(watch(-1,28)==0&&watch(151,125)==1&&s.Apply(Act::Take)&&!s.Apply(Act::Take));tick(410);assert(s.phase==Phase::Closing);
 s=State{};s.Go(Phase::Explore);auto old=s.phase;assert(s.Apply(Act::ExitOcean));entry.OnTransition(old,s.phase);assert(s.phase==Phase::Entry&&!entry.Ready(s.phase,r));
 std::cout<<"PASS: one gaze per object; delayed ocean load; manual return; 20-second assembly; real-only handoff; short pinch on release; reacquire and duplicate rejection.\n";
}
