#include "hi3d-AsyncJournal.h"
#include "hi3d-PanelCatalog.h"
#include "hi3d-SceneInstrument.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace Tabletop;
using D=Destination;
static void route(const std::filesystem::path& dir){
 std::filesystem::create_directories(dir);State s;SceneTrail trail;EntryIntent entry;std::array<bool,8> ready{};ready[0]=true;trail.Begin(D::Town,D::Ocean);assert(s.Apply(Act::Wake));s.Tick(.05f,true);float savedTime=s.elapsed;
 ResumeData snap;snap.state=s;snap.visits={true,false,false,{},{}};snap.navigation=NavigationSave::Capture(trail,entry); AsyncJournal w;ResumeData read;w.Load(dir.string(),read);w.Submit(snap);w.Flush();assert(w.Healthy());
 Journal reader;reader.dir=dir.string();assert(reader.Load(read));int pending=-1;read.navigation.Restore(read.state,trail,pending,entry);s=read.state;assert(pending==1&&s.phase==Phase::Awakening&&s.elapsed==savedTime);
 for(int i=0;i<160;++i)s.Tick(SceneClockStep(s.phase,.05f,false,false,true,true,false),false);assert(s.elapsed==savedTime);
 while(s.phase==Phase::Awakening)s.Tick(.05f,true);assert(NextTravelAction(s,D(pending),false,false)==Act::Enter&&!entry.Select(Act::Enter,s.phase,ready));
 snap.state=s;snap.visits.townLit=true;snap.userPaused=true;snap.navigation=NavigationSave::Capture(trail,entry);w.Submit(snap);w.Flush();assert(reader.Load(read));read.navigation.Restore(read.state,trail,pending,entry);assert(pending==1&&!entry.Ready(s.phase,ready)&&read.userPaused);
 ready[1]=true;assert(entry.Ready(s.phase,ready)&&entry.pending==int(Act::Enter));assert(s.Apply(Act(entry.pending)));trail.Observe(D::Town,CurrentDestination(s));entry.OnTransition(Phase::Entry,s.phase);assert(trail.Previous(D::Ocean)==D::Town&&!trail.target&&entry.pending<0);
 // Interrupted commit falls back to the last usable generation (including its route).
 {std::ofstream f(reader.Path(reader.seq%2));f<<"torn";}assert(reader.Load(read)&&read.state.phase==Phase::Awakening&&!read.userPaused);
 // The previous generation of the app did not append navigation fields.
 ResumeData old;assert(Journal::DecodeState(State{}.Snapshot()+"|00|-|-",old));old.navigation.Restore(old.state,trail,pending,entry);assert(pending<0&&!trail.previous);
 // On a two-leg trip preserve the original origin, even though the harbour is visited in between.
 trail.Begin(D::Stars,D::Ocean);s.Go(Phase::Town);auto nav=NavigationSave::Capture(trail,{});nav.Restore(s,trail,pending,entry);assert(pending==1);trail.Observe(D::Town,D::Ocean);assert(trail.Previous(D::Ocean)==D::Stars);
 assert(!Journal::DecodeState(State{}.Snapshot()+"|00|-|-|-1 0 9 -1 -1",old));
}
static void controls(){int contexts=0,visible=0;std::vector<std::pair<Act,int>> buttons;RegisterPanel([&](const char*,Act a,int i=-1){buttons.emplace_back(a,i);});
 for(int phase=0;phase<=int(Phase::StellarReturn);++phase)for(int ui=0;ui<7;++ui)for(bool mr:{false,true})for(int fault=0;fault<3;++fault)for(bool paused:{false,true})for(bool pinned:{false,true})for(bool queued:{false,true}){
  State s;s.Go(Phase(phase));s.paused=paused;s.assembled=(s.phase>=Phase::Quiet);bool ready=fault==0;bool full=ui!=0,expanded=ui==1;int page=ui==3?1:-1;bool moving=ui==2;
  UiContext ctx{s,ui==4,ui==5,ready,fault==2,ready,mr,false,ui==6,queued,true};if(ctx.view&&(!mr||paused||!ready||s.IsHandoff()))continue;
  std::vector<std::pair<Act,UiRect>> shown;bool back=false,tools=false;
  for(auto [a,i]:buttons){auto ctrl=full?DualLayout(ctx,a,i,page,moving,true,pinned,expanded):Instrument::Layout(ctx,a,i);if(!ctrl.visible)continue;
   auto r=ctrl.rect;assert(r.x>=0&&r.y>=0&&r.x+r.w<=800&&r.y+r.h<=800);for(auto [other,pr]:shown)if(Overlap(pr,r)){std::cerr<<"OVERLAP: phase="<<phase<<" ui="<<ui<<" mr="<<mr<<" fault="<<fault<<" paused="<<paused<<" acts="<<int(other)<<","<<int(a)<<"\n";std::abort();}shown.push_back({a,r});++visible;back|=a==Act::Cancel;tools|=a==Act::Tools;
  }assert(ui<2?tools:back);++contexts;
 }std::cout<<buttons.size()<<" registered controls, "<<contexts<<" UI configurations, "<<visible<<" visible hit rectangles\n";
}
static void resources(){
 std::array<bool,8> r{};for(int i=3;i<8;++i)r[i]=true;
 for(bool ocean:{false,true}){assert(!PhaseResourcesReady(Phase::StellarEntering,r,ocean));auto missing=r;missing.fill(false);missing[ocean?1:0]=true;assert(BlockingAsset(Phase::StellarEntering,ocean,missing)==int(ocean));assert(NextSceneAsset(Phase::StellarEntering,ocean,true,-1,r,{})==int(ocean));auto available=r;available[ocean?1:0]=true;assert(PhaseResourcesReady(Phase::StellarEntering,available,ocean));}
 assert(PhaseResourcesReady(Phase::StellarEntering,r,false,true));
 State old;old.Go(Phase::StellarKey);old.assembled=true;old.starsTriggered=old.starsFinished=15;std::copy_n(StarSeconds,4,old.starTime.begin());State migrated;assert(migrated.Restore(old.Snapshot(),true)&&migrated.CanCallStar(3));
}
static void layers(){XrVector3f eye{},dir{0,0,-1},hit{};XrPosef pose{{0,0,0,1},{}};float depth=4;
 assert(AnimalBoundsRay(eye,dir,pose,{1,1,1},{0,0,-.84f,.12f,.12f,.12f},pose.orientation,0,depth));assert(ModelBoundsTargetHit(eye,dir,pose,{1,1,1},{0,0,-.61f,.1f,.1f,.1f},0,depth,hit));assert(SphereSurfaceHit(eye,dir,{0,0,-.59f},.09f,depth,hit));assert(std::abs(depth-.50f)<.0001f&&std::abs(hit.z+depth)<.0001f);assert(Instrument::PreferScene(false,false,depth,.69f));assert(!Instrument::PreferScene(false,false,depth,.48f));assert(!AnimalBoundsRay(eye,dir,pose,{1,1,1},{0,0,-.84f,.12f,.12f,.12f},pose.orientation,0,depth));
}
int main(int argc,char** argv){assert(argc==2);route(argv[1]);resources();layers();controls();std::cout<<"PASS itinerary checkpoints, torn journal, pause, one-shot entry, target depth and menu reachability\n";}
