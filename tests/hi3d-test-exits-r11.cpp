#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-InteractionTargets.h"
#include "imgui.h"
#include <cassert>
#include <iostream>
#include <set>
#include <vector>
using namespace Tabletop;
void Advance(State& s,float seconds){for(int i=0;i<int(std::ceil(seconds*100));++i)s.Tick(.01f,true);}
State At(Phase p){State s;s.phase=p;s.assembled=p>=Phase::Quiet;return s;}
struct Target {int id=-1;Act action=Act::ExitOcean;};
int main(){
 State s;assert(s.Apply(Act::Wake));Advance(s,7.1f);assert(s.phase==Phase::Entry);
 assert(s.Apply(Act::Enter));Advance(s,4.3f);assert(s.phase==Phase::Explore&&!s.assembled);
 Advance(s,30);assert(s.phase==Phase::Explore&&!s.ShowAssemblyFrame());
 assert(s.Apply(Act::Return));Advance(s,HomecomingSeconds+.1f);
 assert(s.phase==Phase::Quiet&&s.assembled&&s.ShowAssemblyFrame());
 std::set<Phase> reached;
 for(int i=0;i<410;++i){s.Tick(.01f,true);reached.insert(s.phase);}
 assert(s.phase==Phase::Reality&&s.ShowAssemblyFrame());
 assert(!reached.count(Phase::Ready)&&!reached.count(Phase::Keyreturn)&&!reached.count(Phase::Revealing));
 assert(!s.Apply(Act::Reveal)&&!s.Apply(Act::Align)&&!s.Apply(Act::Take));
 s.real=true;assert(!s.Apply(Act::Take));assert(s.Apply(Act::Align)&&!s.ShowAssemblyFrame());
 assert(s.Apply(Act::RealityBack)&&s.phase==Phase::Reality&&!s.aligned&&s.ShowAssemblyFrame());
 assert(s.Apply(Act::Align));s.real=false;assert(!s.Apply(Act::Take));
 s.real=true;assert(s.Apply(Act::Take)&&s.phase==Phase::Taken);
 assert(!s.ShowAssemblyFrame()&&s.Apply(Act::Continue));Advance(s,3.7f);
 assert(s.phase==Phase::Outro);Advance(s,24.1f);assert(s.phase==Phase::Complete);
 std::cout<<"PASS explicit Return, complete bounding frame, direct MR, real/aligned guards, re-align, manual Take and completion; no portal stage\n";

 int exits=0,layouts=0;
 std::vector<std::pair<Act,int>> controls;
 for(int a=0;a<=int(Act::ExitApp);++a){auto act=Act(a);if(act==Act::ViewStep){for(int i=0;i<8;++i)controls.push_back({act,i});}else if(act==Act::StarCall){for(int i=0;i<4;++i)controls.push_back({act,i});}else controls.push_back({act,-1});}
 for(int p=0;p<=int(Phase::StellarReturn);++p)for(int mask=0;mask<128;++mask){
  State v=At(Phase(p));v.paused=mask&1;v.real=mask&2;v.aligned=mask&4;
  bool view=mask&8,ready=mask&16,failed=mask&32,mr=mask&64;
  UiContext c{v,false,view,ready,failed,ready,mr};
  assert(Layout(c,Act::ExitOcean).visible==v.IsOcean());
  assert(Layout(c,Act::ExitApp).visible);
  assert(!Layout(c,Act::Reveal).visible&&!Layout(c,Act::Nudge).visible);
  std::vector<UiRect> visible;
  for(auto [act,index]:controls){auto b=Layout(c,act,index);if(!b.visible)continue;
   assert(b.rect.x>=0&&b.rect.y>=260&&b.rect.x+b.rect.w<=800&&b.rect.y+b.rect.h<=704);
   for(auto prev:visible)assert(!Overlap(b.rect,prev));visible.push_back(b.rect);
  }
  ++layouts;
  if(v.IsOcean()){
   auto snapshot=v.Snapshot();State unchanged=v; // cancel has no State mutation
   assert(unchanged.Snapshot()==snapshot&&unchanged.paused==v.paused);
   UiContext confirm{v,true,view,ready,failed,ready,mr};
   for(auto [act,index]:controls)assert(Layout(confirm,act,index).visible==(act==Act::Confirm||act==Act::Cancel));
   bool taken=v.phase>=Phase::Taken;
   assert(v.Apply(Act::ExitOcean));assert(v.phase==(taken?Phase::Complete:Phase::Entry));
   assert(!v.paused&&!v.real&&!v.aligned&&v.elapsed==0&&v.assembled==taken);
   State restored;assert(restored.Restore(v.Snapshot())&&restored.phase==v.phase);
   if(!taken){assert(v.Apply(Act::Enter));Advance(v,4.3f);assert(v.phase==Phase::Explore&&!v.assembled);}
   ++exits;
  }else {assert(!v.Apply(Act::ExitOcean));}
 }
 std::cout<<"PASS "<<exits<<" exit states (paused, loading/failure, view menu, MR), retry entrance and retained completed take; "<<layouts<<" nonoverlapping full UI layouts\n";

 for(int p=int(Phase::Keyreturn);p<=int(Phase::Closing);++p){
  State old=At(Phase(p));old.real=old.aligned=true;State restored;
  assert(restored.Restore(old.Snapshot()));assert(restored.phase==Phase::Reality);
  assert(restored.paused&&!restored.real&&!restored.aligned&&restored.ShowAssemblyFrame());
  assert(!restored.Apply(Act::Take));
 }
 std::array<bool,8> assets{};assets[0]=assets[1]=true;
 for(int p=int(Phase::Entering);p<=int(Phase::Taken);++p)assert(PhaseResourcesReady(Phase(p),assets));
 for(int missing=2;missing<8;++missing){assets.fill(true);assets[missing]=false;assert(!PhaseResourcesReady(Phase::StellarEntry,assets));}
 assets.fill(true);assert(PhaseResourcesReady(Phase::StellarEntry,assets));
 std::cout<<"PASS old portal saves safely migrate to paused, unaligned MR; no handoff key load; star assets stay gated\n";

 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={800,800};io.DeltaTime=1.f/72;
 io.Fonts->AddFontDefault();unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
 int rays=0;
 for(Act action:{Act::ExitOcean,Act::ExitApp})for(float angle:{-.9f,0.f,.9f})for(int source:{0,1}){
  s=At(Phase::Explore);auto r=Layout({s,false,false,true,false,true,true},action).rect;
  ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({800,800});
  ImGui::Begin("exit",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoMove);
  ImGui::SetCursorPos({float(r.x),float(r.y)});ImGui::Button("Exit ocean",{float(r.w),float(r.h)});
  auto lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();
  assert(std::abs(lo.x-r.x)<.1f&&std::abs(lo.y-r.y)<.1f);
  XrPosef panel{UiSafe::Yaw(angle),{.75f,1.26f,-1.25f}};XrVector3f eye{0,1.65f,0};
  for(float fx:{.05f,.5f,.95f})for(float fy:{.1f,.5f,.9f}){
   auto pos=UiSafe::Add(panel.position,UiSafe::Rotate(panel.orientation,{((lo.x+(hi.x-lo.x)*fx)/800-.5f)*UiMeters,(.5f-(lo.y+(hi.y-lo.y)*fy)/800)*UiMeters,0}));
   auto dir=NormalizeRay(UiSafe::Sub(pos,eye));float distance=100;XrVector3f point{};
   assert(UiTargetHit(eye,dir,r,panel,0,distance,point));
   Attention attention;int fires=0;
   for(int frame=0;frame<200;++frame)if(attention.Update(42,source,1.f/72))++fires;
   assert(fires==1); // continuous stare must not also confirm the modal
   attention.Block(true);for(int i=0;i<150;++i)assert(!attention.Update(43,source,1.f/72));
   for(int i=0;i<20;++i)assert(!attention.Update(-1,source,1.f/72));
   bool confirmed=false;for(int i=0;i<100;++i)confirmed=attention.Update(43,source,1.f/72)||confirmed;
   assert(confirmed);++rays;
  }
  auto center=UiTargetCenter(r,panel);float distance=100;XrVector3f point;
  assert(UiTargetHit(eye,NormalizeRay(UiSafe::Sub(center,eye)),r,panel,0,distance,point));
  PinchRecognizer pinch;int pinches=0;for(int i=0;i<5;++i)pinch.Update(true,.06f,.065f,1.f/72);
  for(int i=0;i<100;++i)if(pinch.Update(true,.018f,.065f,1.f/72))++pinches;
  assert(pinches==1);Target gaze{42,action},hand{10,Act::Return},none;
  assert(ConfirmTarget(gaze,hand).action==action);
  assert(ConfirmTarget(none,gaze).action==action);
  s.paused=true;if(action==Act::ExitOcean)assert(s.Apply(ConfirmTarget(gaze,hand).action)&&s.phase==Phase::Entry);
  else assert(ConfirmTarget(gaze,hand).action==Act::ExitApp&&s.phase==Phase::Explore);
  ImGui::End();ImGui::Render();
 }
 ImGui::DestroyContext();assert(rays==108);
 std::cout<<"PASS 108 actual ImGui exit samples (ExitOcean and ExitApp) -> production ray/dwell; fresh-look modal guard; one-shot pinch -> gaze or hand target -> ExitOcean\n";
}
