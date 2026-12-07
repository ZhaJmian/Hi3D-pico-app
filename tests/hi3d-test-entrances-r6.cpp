#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-InteractionTargets.h"
#include "imgui.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Tabletop;
XrVector3f Aim(XrVector3f o,XrVector3f p){return NormalizeRay(UiSafe::Sub(p,o));}
int main(){
 State s;std::array<bool,8> assets{};EntryIntent intent;
 assert(LighthouseActive(Phase::Town)&&LighthouseAction(Phase::Town)==Act::Wake);
 assert(LighthouseActive(Phase::Entry)&&LighthouseAction(Phase::Entry)==Act::Enter);
 assert(!LighthouseActive(Phase::Awakening));
 assert(Layout({s,false,false,false,false,false},Act::Wake).visible);
 assert(!intent.Select(Act::Wake,s.phase,assets));assert(!intent.Ready(s.phase,assets));
 assets[0]=true;assert(intent.Ready(s.phase,assets));intent.Cancel();
 assert(PhaseResourcesReady(s.phase,assets));assert(s.Apply(Act::Wake));
 for(int i=0;i<510;++i)s.Tick(1.f/72,true);
 assert(s.phase==Phase::Entry);
 assert(Layout({s,false,false,true,false,false},Act::Enter).visible);
 assert(!intent.Select(Act::Enter,s.phase,assets));
 assert(s.phase==Phase::Entry); // never enter an unloaded/empty ocean
 assets[2]=true;assert(!intent.Ready(s.phase,assets));
 assets[1]=true;assert(intent.Ready(s.phase,assets));intent.Cancel();
 assets[2]=false; // the unused handoff key must not block these entrances
 assert(PhaseResourcesReady(s.phase,assets));assert(s.Apply(Act::Enter));
 const int middle=int(OceanEntrySeconds*72*.5f), end=int(std::ceil(OceanEntrySeconds*72))+2;
 for(int i=0;i<middle;++i)s.Tick(1.f/72,true);
 assert(s.phase==Phase::Entering);
 for(int i=middle;i<end;++i)s.Tick(1.f/72,true);
 assert(s.phase==Phase::Explore&&PhaseResourcesReady(s.phase,assets));
 assert(!s.assembled);assert(s.Apply(Act::Return));
 for(int i=0;i<1450;++i)s.Tick(1.f/72,true);
 assert(s.phase==Phase::Quiet&&s.ShowAssemblyFrame());
 s={};assets={};intent.Select(Act::Wake,s.phase,assets);intent.Cancel();assets[0]=true;
 assert(!intent.Ready(s.phase,assets));
 s.phase=Phase::Entry;assets[1]=false;intent.Select(Act::Enter,s.phase,assets);s.phase=Phase::Town;
 assert(!intent.Ready(s.phase,assets)&&intent.pending<0);
 std::cout<<"PASS real phase flow: visible Wake/Enter, explicit queued selection, asset-specific readiness, cancellation; unloaded ocean cannot enter; Return yields assembled frame\n";

 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={800,800};io.DeltaTime=1.f/72;
 io.Fonts->AddFontDefault();unsigned char* tex;int w,h;io.Fonts->GetTexDataAsRGBA32(&tex,&w,&h);
 ImGui::GetStyle().ScaleAllSizes(3);
 int samples=0;
 for(float angle:{-.98f,0.f,.98f})for(int phase:{0,2}){
  s={};s.phase=Phase(phase);auto action=phase==0?Act::Wake:Act::Enter;
  auto c=Layout({s,false,false,true,false,false},action);assert(c.visible);
  ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({800,800});
  ImGui::Begin("Hi3D",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove);
  ImGui::SetCursorPos({float(c.rect.x),float(c.rect.y)});ImGui::Button("entrance",{float(c.rect.w),float(c.rect.h)});
  auto min=ImGui::GetItemRectMin(),max=ImGui::GetItemRectMax();
  assert(std::abs(min.x-c.rect.x)<.1f&&std::abs(min.y-c.rect.y)<.1f);
  XrPosef panel{UiSafe::Yaw(angle),{.85f,1.28f,-1.2f}};XrVector3f eye{0,1.6f,0};
  for(float fx:{.05f,.5f,.95f})for(float fy:{.1f,.5f,.9f}){
   float px=min.x+(max.x-min.x)*fx,py=min.y+(max.y-min.y)*fy;
   auto displayed=UiSafe::Add(panel.position,UiSafe::Rotate(panel.orientation,{(px/800-.5f)*UiMeters,(.5f-py/800)*UiMeters,0}));
   auto d=Aim(eye,displayed);float distance=100;XrVector3f point{};
   assert(UiTargetHit(eye,d,c.rect,panel,0,distance,point));
   Attention attention;DragIntent drag;bool fired=false;
   for(int frame=0;frame<100;++frame){
    // A still closed hand, present before tracking, is not a manipulation.
    bool moving=drag.Update(true,false,true,true,{.15f,1.1f,-.4f});assert(!moving);
    if(attention.Update(phase,1,1.f/72,moving)){assert(s.Apply(action));fired=true;break;}
   }
   assert(fired);s.phase=Phase(phase);++samples;
  }
  auto center=UiTargetCenter(c.rect,panel);float distance=100;XrVector3f point;
  assert(UiTargetHit(eye,Aim(eye,center),c.rect,panel,0,distance,point));
  auto miss=UiSafe::Add(center,UiSafe::Rotate(panel.orientation,{0,.10f,0}));distance=100;
  assert(!UiTargetHit(eye,Aim(eye,miss),c.rect,panel,0,distance,point));
  ImGui::End();ImGui::Render();
 }
 ImGui::DestroyContext();assert(samples==54);
 std::cout<<"PASS 54 actual ImGui button positions -> displayed plane -> production ray hit -> dwell -> Wake/Enter State.Apply; closed resting hand does not reset gaze\n";
 DragIntent drag;assert(!drag.Update(true,true,true,false,{0,0,0}));
 assert(!drag.Update(true,false,true,false,{.005f,0,0}));
 assert(drag.Update(true,false,true,false,{.025f,0,0}));
 assert(!drag.Update(true,false,false,false,{.025f,0,0}));
 assert(!drag.Update(true,true,true,true,{}));assert(!drag.Update(true,false,true,true,{.1f,0,0}));
 PinchRecognizer pinch;bool press=false;for(int i=0;i<5;++i)pinch.Update(true,.06f,.065f,1.f/72);
 for(int i=0;i<5;++i)press=pinch.Update(true,.018f,.065f,1.f/72)||press;
 assert(press);s={};assert(s.Apply(Act::Wake));
 std::cout<<"PASS fresh pinch confirmation and intentional 18mm empty-space drag; pinching a control never becomes a scene drag\n";
}
