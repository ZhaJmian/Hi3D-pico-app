#include "hi3d-Marine.h"
#include "hi3d-GroupRecall.h"
#include "hi3d-StarContact.h"
#include "hi3d-ViewerContact.h"
#include "hi3d-TrackedInput.h"
#include "hi3d-Interaction.h"
#include "hi3d-GraspFrame.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace Tabletop;using namespace Tabletop::Contact;
static void ownership(){
 auto key=[](bool a,bool b,bool h,float x,float y,float z,bool gaze){return PickIntent(a,b,h,x,y,z,gaze).kind;};
 assert(key(true,false,false,INFINITY,.3f,.22f,true)==Pick::Animal);
 assert(key(false,false,false,.3f,.9f,.48f,true)==Pick::Animal);
 assert(key(false,false,false,.3f,.09f,.48f,true)==Pick::Button);
 assert(key(false,false,false,.3f,.9f,.12f,false)==Pick::Handle);
 assert(key(true,true,false,INFINITY,.01f,INFINITY,false)==Pick::Button);
 assert(key(true,false,true,INFINITY,INFINITY,.01f,false)==Pick::Handle);
 assert(key(false,false,false,INFINITY,INFINITY,INFINITY,true)==Pick::Handle);
 assert(PickIntent(true,false,false,0,INFINITY,INFINITY,false).priority>PickIntent(false,false,false,INFINITY,.7f,INFINITY,false).priority);
 for(int id:{0,9,13,14}){ReleasedLook gate;gate.Place(id);Attention dwell;int fired=0;
 auto tick=[&](int target,bool valid){bool block=gate.Suppress(target,valid,1.f/72);if(dwell.Update(block?-1:target,1,1.f/72,false,Attention::Seconds,valid))++fired;};
 for(int i=0;i<120;++i)tick(id+250,true);for(int i=0;i<90;++i)tick(-1,false);dwell.Reset();for(int i=0;i<120;++i)tick(id+250,true);assert(!fired);
 for(int i=0;i<18;++i)tick(33,true);for(int i=0;i<100;++i)tick(id+250,true);assert(fired==1);}
}
static void nearHead(){int cases=0;for(int actor=0;actor<16;++actor)for(float zoom:{.6f,1.f,1.5f}){
  auto box=actor<12?Shape(Marine::Envelope(actor)):Shape(StarHome(actor-12));const float s=zoom*(actor<12?1.f:.0315f);XrPosef pose{UiSafe::Yaw(.86f),{.28f,.77f,-.61f}};XrVector3f scale{s,s,s};
  XrVector3f head=UiSafe::Add(pose.position,UiSafe::Rotate(pose.orientation,{box.center[0]*s,box.center[1]*s,box.center[2]*s}));auto shield=ViewerBox(head,pose,scale,true);assert(shield&&Length(Add(shield->center,box.center,-1))<.00005f);
  float from=(.6f/s)+box.half[0];Motion start{{-from,0,0}},across{{from,0,0}};bool limited=false;auto at=Resolve(box,start,across,[&](auto emit){emit(*shield);},limited);assert(limited&&!Overlap(At(box,at),*shield));float gap=(-at.offset[0]-box.half[0])*s;assert(gap>=.1149f&&gap<.116f);
  for(int t=0;t<=24;++t){Motion inter{Add(start.offset,Add(at.offset,start.offset,-1),t/24.f)};assert(!Overlap(At(box,inter),*shield));}
  auto back=Resolve(box,at,start,[&](auto emit){emit(*shield);},limited);assert(!limited&&Length(Add(back.offset,start.offset,-1))<.0001f);++cases;
 }
 auto whale=Shape(Marine::Envelope(9));Box face{{whale.center[0],whale.center[1],whale.center[2]+whale.half[2]+.115f+.007f},{.115f,.115f,.115f}};Motion turn{{},{0,.70710678f,0,.70710678f}};bool limit=false;auto stop=Resolve(whale,{},turn,[&](auto emit){emit(face);},limit);assert(limit&&Arc(stop.turn,turn.turn)>.2f);for(int t=0;t<=60;++t)assert(!Overlap(At(whale,{{},Interpolate(Marine::Identity,stop.turn,t/60.f,true)}),face));assert(!ViewerBox({NAN,0,0},{{0,0,0,1},{}},{1,1,1},true));std::cout<<"PASS "<<cases<<" head crossings, physical edge clearance and whale wrist turn\n";
}
static void interrupted(Marine& m){using S=CarrySample;XrVector3f p{.2f,1,-.48f},fresh{.22f,1,-.48f};CarryStream stream;stream.Begin(p);
 assert(stream.Update(false,false,{},.05f)==S::Freeze);assert(stream.Update(true,true,fresh,.014f)==S::Rebase);GraspFrame frame;XrVector3f center{.27f,1.03f,-.5f};auto orientation=UiSafe::Yaw(.52f),wrist=UiSafe::Yaw(-.75f);frame.Begin(UiSafe::Sub(center,fresh),orientation,wrist,true);auto first=frame.Sample(fresh,wrist,true,UiSafe::Yaw(.9f));assert(std::abs(first.position.x-center.x)<1e-6f&&std::abs(first.orientation.y-orientation.y)<1e-5f);
 assert(stream.Update(false,false,{},.04f)==S::Freeze);assert(stream.Update(true,true,{.52f,1,-.48f},.014f)==S::Interrupted);
 for(int hz:{36,72,90}){stream.Begin(p);for(int n=1;n<=int(std::ceil(.16f*hz));++n){auto k=stream.Update(false,false,{},1.f/hz);assert(k==(n>=.16f*hz?S::Interrupted:S::Freeze));}PinchRecognizer hand;GripClutch grip;for(int n=0;n<hz;++n){assert(!hand.Update(true,.018f,.065f,1.f/hz)&&!hand.down);assert(!grip.Update(true,.95f));}for(int n=0;n<5;++n){hand.Update(true,.06f,.065f,1.f/hz);grip.Update(true,.05f);}int freshCount=0;for(int n=0;n<8;++n){freshCount+=hand.Update(true,.018f,.065f,1.f/hz);assert(grip.Update(true,.95f));}assert(freshCount==1);}
 for(int actor:{0,1,9}){m.ResetInteraction();assert(m.Grab(actor));m.Carry({0,.1f,.12f,0});for(int n=0;n<36;++n)m.StepInteraction(1.f/72,true);auto before=m.Current(actor);m.Release(true);m.StepInteraction(0,true);for(int n=0;n<150;++n)m.StepInteraction(1.f/72,true);assert(m.IsPlaced(actor)&&m.Current(actor).offset==before.offset&&!m.returnStage[actor]);}std::cout<<"PASS tracking dropout/rebase, large jump and timeout, closed-hand rearm, pause/placed pose\n";}
static void sharedRoute(Marine& m,int hz,int mode){m.ResetInteraction();const int whale=Marine::PrimaryWhale,crab=0;auto w=m.Body(whale),c=m.Body(crab);int tick=0;
 auto advance=[&](float sec){for(int f=0;f<std::lround(hz*sec);++f){m.StepInteraction(1.f/hz,true);auto one=At(w,m.Current(whale)),two=At(c,m.Current(crab));if(Overlap(one,two)){float depth=10;for(int i=0;i<3;++i)depth=std::min(depth,one.half[i]+two.half[i]-std::abs(one.center[i]-two.center[i]));assert(depth<1e-6f);}++tick;}};
 assert(m.Grab(whale));m.Carry({0,.77f,0,0});advance(1);assert(m.limited[whale]&&m.Current(whale).offset[1]<.06f);m.Carry({0,.015f,.65f,0});advance(2);m.Carry({0,.77f,.65f,0});advance(2);m.Release(true);auto parked=m.Current(whale);assert(parked.offset[1]>.70f);
 assert(m.Grab(crab));m.Carry({0,0,.65f,0});advance(2);m.Carry({0,.51f,.65f,0});advance(1.6f);m.Carry({w.center[0]-c.center[0],.51f,w.center[2]-c.center[2]+.65f,0});advance(2);m.Release(true);assert(m.IsPlaced(crab)&&m.Current(whale).offset==parked.offset);
 if(mode==2){
  // The newest parked animal is the whale, whose route is blocked by the crab.
  // After the blocked event the same group request must finish without another click.
  m.touched[whale]=m.sequence+1;
  GroupRecall group;group.Begin();auto status=group.Advance(m);bool sawBlocked=false;
  for(int f=0;f<hz*18&&status==RecallStatus::Returning;++f){advance(1.f/hz);if(m.blockedActor>=0){assert(m.blockedActor==whale);sawBlocked=true;group.Blocked(m.blockedActor);m.blockedActor=-1;}status=group.Advance(m);}
  assert(sawBlocked&&status==RecallStatus::Done&&m.LastAway()<0);
  std::cout<<"PASS one group recall skips obstructed whale, returns crab, then retries whale at "<<hz<<" Hz\n";return;
 }
 m.Recall(whale);if(mode==1){m.Recall(crab);advance(10);assert(m.LastAway()<0);std::cout<<"PASS simultaneous crab/whale returns at "<<hz<<" Hz\n";return;}advance(5);auto stop=At(w,m.Current(whale)),barrier=At(c,m.Current(crab));float clearance=stop.center[1]-stop.half[1]-barrier.center[1]-barrier.half[1];assert(m.blockedActor==whale&&m.IsPlaced(whale)&&m.returnStage[whale]==0&&clearance>=-1e-6f&&clearance<.0001f);auto hold=m.Current(whale);m.Recall(crab);advance(6);assert(Length(m.Current(crab).offset)<.0002f&&m.Current(whale).offset==hold.offset);m.Recall(whale);advance(6);assert(Length(m.Current(whale).offset)<.0002f&&m.LastAway()<0);m.blockedActor=-1;
 std::cout<<"PASS crab blocking actual whale recall, stopped, relocated and retried at "<<hz<<" Hz ("<<tick<<" frames)\n";
}
static void settleAtHome(Marine& m){
 m.ResetInteraction();m.displacement[0]={0,.002f,0,0};m.returnStage[0]=3;
 for(int i=0;i<120&&m.LastAway()>=0;++i)m.StepInteraction(1.f/72,true);
 assert(m.LastAway()<0&&m.returnStage[0]==0&&m.Current(0).offset==Vec{});
 std::cout<<"PASS final descent finishes inside the same tolerance used by group completion\n";
}
static Vec starLocal(int i,XrVector3f world){auto s=V069::Seats[i];auto r=UiSafe::Rotate(UiSafe::Yaw(StarAngle(i)),UiSafe::Sub(world,{s[0],s[1],s[2]}));return {r.x,r.y,r.z};}
static void starPair(){for(auto pair:{std::array<int,2>{1,2},std::array<int,2>{2,1}}){int a=pair[0],b=pair[1];std::array<Motion,4> motion{};auto animal=Shape(StarHome(a)),other=Shape(StarHome(b));auto cross=starLocal(a,{0,19,0});motion[b].offset=Add(starLocal(b,{0,19,0}),other.center,-1);motion[b].turn={0,.38268343f,0,.92387953f};Motion first{Add(cross,animal.center,-1)},last=first;first.offset[0]-=5;last.offset[0]+=5;auto visit=[&](auto emit){VisitStars(a,[&](int i){return motion[i];},emit);};bool limited=false;auto stop=Resolve(animal,first,last,visit,limited);assert(limited&&stop.offset[0]<cross[0]-animal.center[0]);motion[b]={};auto done=Resolve(animal,stop,last,visit,limited);assert(!limited&&Length(Add(last.offset,done.offset,-1))<.0001f);}}
int main(int n,char** v){assert(n==2);std::ifstream f(std::string(v[1])+"/hi3d-marine-v069.bin",std::ios::binary);Marine m(std::vector<uint8_t>{std::istreambuf_iterator<char>(f),{}});ownership();nearHead();starPair();interrupted(m);settleAtHome(m);for(int hz:{36,72,90})for(int mode:{0,1,2})sharedRoute(m,hz,mode);std::cout<<"PASS hand/panel ordering, release gaze rearm, dog/mouse cross-seat blocking in both directions\n";}
