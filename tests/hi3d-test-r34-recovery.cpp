#include "hi3d-AsyncJournal.h"
#include "hi3d-DualControls.h"
#include "hi3d-InteractionTargets.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace Tabletop;
static void MenuMatrix(){
 const std::pair<Act,int> buttons[]={{Act::Place,-1},{Act::Guide,-1},{Act::Tools,-1},{Act::VoiceGuide,-1},{Act::MusicLevel,-1},{Act::EffectsLevel,-1},{Act::GuidePage,-1},{Act::GuidePage,1},{Act::RetryLoad,-1},{Act::Wake,PanelWakeIndex},{Act::Enter,-1},{Act::Return,-1},{Act::ExitOcean,-1},{Act::ReenterOcean,-1},{Act::ExitApp,-1},{Act::RealityRetry,-1},{Act::WakeStars,-1},{Act::StarsEnter,-1},{Act::StarCall,0},{Act::StarCall,1},{Act::StarCall,2},{Act::StarCall,3},{Act::StarsReturn,-1},{Act::ViewMenu,-1},{Act::ViewStep,0},{Act::ViewStep,1},{Act::ViewStep,2},{Act::ViewStep,3},{Act::ViewStep,4},{Act::ViewStep,5},{Act::SceneSize,0},{Act::SceneSize,1},{Act::SceneSize,2},{Act::Recenter,-1},{Act::Pause,-1},{Act::Reset,-1},{Act::Confirm,-1},{Act::Cancel,-1}};
 // Reachable layout contexts: collapse/tools, placement, guide, confirmation and view menu.
 for(int q=0;q<=int(Phase::StellarReturn);++q)for(int mode=0;mode<6;++mode)for(int fault=0;fault<3;++fault)for(bool registered:{false,true})for(bool mr:{false,true}){
  const bool ready=fault==0,failed=fault==2;State st;st.Go(Phase(q));st.assembled=st.phase>=Phase::Quiet;
  st.paused=mode==5;const bool confirm=mode==3,view=mode==4,move=mode==1,expanded=mode>=1;
  if(view&&(!mr||!ready||st.IsHandoff()))continue;
  const int guide=mode==2?1:-1;
  UiContext ctx{st,confirm,view,ready,failed,ready,mr};std::vector<std::pair<Act,UiRect>> visible;
  for(auto [a,i]:buttons){auto item=DualLayout(ctx,a,i,guide,move,true,registered,expanded);if(!item.visible)continue;
   for(auto [existing,rect]:visible)if(Overlap(rect,item.rect)){
    std::cerr<<"Control overlap phase="<<q<<" mode="<<mode<<" fault="<<fault<<" acts="<<int(existing)<<","<<int(a)<<"\n";assert(false);
   }
   visible.push_back({a,item.rect});
  }
 }
 State port;port.assembled=true;port.Go(Phase::Complete);UiContext returning{port,false,false,true,false,true,true,true};
 for(bool expanded:{false,true})for(auto act:{Act::Enter,Act::ReenterOcean,Act::WakeStars})
  assert(!DualLayout(returning,act,-1,-1,false,true,false,expanded).visible);
 State loading;loading.Go(Phase::StellarLoading);for(bool expanded:{false,true}){
  UiContext failed{loading,false,false,false,true,true,true};
  assert(DualLayout(failed,Act::RetryLoad,-1,-1,false,true,false,expanded).visible);
  assert(DualLayout(failed,Act::StarsReturn,-1,-1,false,true,false,expanded).visible);
 }
}
int main(int argc,char** argv){
 assert(argc==2);MenuMatrix();
 std::array<bool,8> ready{},bad{};
 assert(NextSceneAsset(Phase::Town,false,false,-1,ready,bad)==0);
 assert(NextSceneAsset(Phase::Explore,false,false,-1,ready,bad)==1);
 ready[0]=true;bad[1]=true;
 assert(BlockingAsset(Phase::Town,false,bad)==-1&&PhaseResourcesReady(Phase::Town,ready));
 assert(BlockingAsset(Phase::Explore,false,bad)==1&&!PhaseResourcesReady(Phase::Explore,ready));
 assert(NextSceneAsset(Phase::StellarLoading,false,true,-1,ready,bad)==3);
 assert(NextSceneAsset(Phase::Complete,false,false,1,ready,bad)==1);
 bad[5]=true;assert(BlockingAsset(Phase::StellarLoading,false,bad)==5);
 assert(BlockingAsset(Phase::Complete,false,bad)==-1&&PhaseResourcesReady(Phase::Complete,ready));
 EntryIntent intent;assert(!intent.Select(Act::ReenterOcean,Phase::Complete,ready,10)&&intent.pending==int(Act::ReenterOcean));
 intent.OnTransition(Phase::Complete,Phase::StellarLoading);ready[1]=true;assert(!intent.Ready(Phase::StellarLoading,ready));
 assert(intent.Select(Act::ReenterOcean,Phase::Complete,ready,10));
 AssetReveal reveal;assert(reveal.Step(false,.6f)==0&&reveal.Step(true,0)==0);float previous=0;
 for(int i=0;i<72;++i){const float v=reveal.Step(true,1.f/72);assert(v>=previous&&v<=1);previous=v;}
 assert(previous==1&&reveal.Step(false,.05f)==0);
 const auto root=std::filesystem::path(argv[1]);std::filesystem::create_directories(root);
 Journal old;old.dir=root.string();ResumeData first;first.state.Go(Phase::Entry);assert(old.Save(first));
 {
  AsyncJournal writer;ResumeData saved;assert(writer.Load(root.string(),saved)&&saved.state.phase==Phase::Entry);
  ResumeData data;data.state.Go(Phase::Explore);
  for(int i=0;i<180;++i){data.state.elapsed=float(i);writer.Submit(data);}
  writer.Flush();assert(writer.Healthy());
  data.state.elapsed=179.5f;data.zoom=1.25f;data.pinned=true;data.userPaused=true;writer.Submit(data);
 }
 Journal read;read.dir=root.string();ResumeData current;assert(read.Load(current)&&current.state.phase==Phase::Explore&&current.state.elapsed==179.5f&&current.zoom==1.25f&&current.pinned&&current.userPaused);
 {std::ofstream invalid(read.Path(read.seq%2));invalid<<"interrupted";}
 assert(read.Load(current)&&current.state.phase==Phase::Explore&&current.state.elapsed==179);
 {AsyncJournal failure;ResumeData ignored;assert(!failure.Load((root/"missing").string(),ignored));failure.Submit(first);failure.Flush();assert(!failure.Healthy());}
 std::cout<<"PASS: scope and fallback of scene resources, deferred replay, action layout matrix, scenery reveal, background save and recovery\n";
}
