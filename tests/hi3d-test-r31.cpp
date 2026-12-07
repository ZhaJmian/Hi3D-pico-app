#include <cassert>
#include <cmath>
#include <iostream>
#include "hi3d-SceneGestures.h"
#include "hi3d-RoomScenery.h"
#include "hi3d-VoiceGuide.h"
using namespace Tabletop;
using G=GuideScene;
static void close(float a,float b){assert(std::abs(a-b)<.0001f);}
int main(){
 RoomScenery s;s.Place({.3f,.9f,-1.2f},.9f);
 const auto before=s.Pose({-.38f,-.08f,-2.12f},.09f);
 const XrPosef shift{{.24740396f,0,0,.96891242f},{.3f,-.2f,.1f}};
 s.Rebase(shift);auto after=s.Pose({-.38f,-.08f,-2.12f},.09f);XrPosef recovered{};XrPosef_Multiply(&recovered,&shift,&after);
 close(before.position.x,recovered.position.x);close(before.position.y,recovered.position.y);close(before.position.z,recovered.position.z);
 close(before.orientation.x,recovered.orientation.x);close(before.orientation.y,recovered.orientation.y);close(before.orientation.z,recovered.orientation.z);close(before.orientation.w,recovered.orientation.w);
 State scene;auto tick=[&](Phase to){for(int i=0;i<410&&scene.phase!=to;++i)scene.Tick(.05f,true);assert(scene.phase==to);};
 assert(scene.Apply(Act::Wake));tick(Phase::Entry);assert(scene.Apply(Act::Enter));tick(Phase::Explore);
 assert(scene.Apply(Act::Return));tick(Phase::Quiet);
 assert(SceneForward(scene,false,false,false,true)==int(Act::WakeStars));assert(scene.Apply(Act::WakeStars));
 assert(scene.phase==Phase::StellarLoading&&VisibleScene(scene,true).ocean==1);
 State restored;assert(restored.Restore(scene.Snapshot())&&restored.starsFromOcean);scene.Go(Phase::StellarEntering);
 scene.elapsed=2.f;auto transfer=VisibleScene(scene,true);assert(transfer.town==0&&transfer.ocean>0&&transfer.stars>0);tick(Phase::StellarExplore);
 assert(scene.Apply(Act::StarCall,2));assert(scene.starsTriggered==4);assert(SceneBack(scene,false,false)==Act::StarsReturn);
 assert(scene.Apply(Act::StarsReturn));tick(Phase::Complete);assert(scene.Apply(Act::ReenterOcean));tick(Phase::Explore);
 VoiceGuide v;auto next=[&](G current,bool busy){int result=VoiceGuide::NoChange;for(int i=0;i<8;++i){auto cue=v.Update(current,true,.05f,busy);if(cue>=0)result=cue;}return result;};
 assert(next(G::StellarSky,true)==VoiceGuide::NoChange);assert(next(G::StellarExplore,false)==int(G::StellarSky));
 assert(v.Request(G::StellarExplore,G::StoryXu));assert(v.Request(G::StellarExplore,G::StoryLou));
 assert(next(G::StellarExplore,true)==VoiceGuide::NoChange);assert(next(G::StellarExplore,false)==int(G::StoryLou));
 assert(next(G::StellarReturn,true)==VoiceGuide::NoChange);assert(next(G::Complete,false)==int(G::StellarReturn));
 v.enabled=false;assert(!v.Request(G::StellarExplore,G::StoryShi));assert(next(G::StellarExplore,false)==VoiceGuide::NoChange);
 std::cout<<"PASS R31: room-space rebase, replayable journey, optional role, voice priority and mute\n";
}
