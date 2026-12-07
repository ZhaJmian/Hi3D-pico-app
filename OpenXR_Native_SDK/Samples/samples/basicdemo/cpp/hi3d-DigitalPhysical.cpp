#include "AndroidOpenXrProgram.h"
#include "GltfModel.h"
#include "Mesh.h"
#include "Cube.h"
#include "GuiWindow.h"
#include "GuiPlane.h"
#include "ImGuiRenderer.h"
#include "Passthrough.h"
#include "hi3d-TabletopState.h"
#include "hi3d-Animation.h"
#include "hi3d-Audio.h"
#include "hi3d-VoiceGuide.h"
#include "hi3d-AndroidNarration.h"
#include "hi3d-OceanMetadata.h"
#include "hi3d-Marine.h"
#include "hi3d-GraspFrame.h"
#include "hi3d-ViewerContact.h"
#include "hi3d-ArtDirection.h"
#include "hi3d-StarContact.h"
#include "hi3d-StellarLife.h"
#include "hi3d-StellarTargets.h"
#include "hi3d-StellarClouds.h"
#include "hi3d-V069Metadata.h"
#include "hi3d-AssemblyFrame.h"
#include "hi3d-Interaction.h"
#include "hi3d-TrackedInput.h"
#include "hi3d-PanelIntent.h"
#include "hi3d-GroupRecall.h"
#include "hi3d-InteractionOwnership.h"
#include "hi3d-InteractionTargets.h"
#include "hi3d-OceanPlay.h"
#include "hi3d-OceanBackdrop.h"
#include "hi3d-RoomScenery.h"
#include "hi3d-ImmersiveRoom.h"
#include "hi3d-SceneGestures.h"
#include "hi3d-RealityPortal.h"
#include "hi3d-BrandTheme.h"
#include "hi3d-UiProtectionData.h"
#include "hi3d-NativeProfile.h"
#include "hi3d-AsyncJournal.h"
#include "hi3d-DeskDrag.h"
#include "hi3d-DualControls.h"
#include "hi3d-SceneInstrument.h"
#include "hi3d-PanelCatalog.h"
#include "hi3d-Anchor.h"
#include "hi3d-StarFacing.h"
#include <sys/stat.h>
#include <chrono>
#include <fstream>
#include <mutex>
#include <stdexcept>
using namespace PVRSampleFW;
using Tabletop::Act;using Tabletop::Phase;using Tabletop::Ease;
namespace {
constexpr float Pi=3.14159265358979323846f;
float Mix(float a,float b,float t){return a+(b-a)*t;}
XrQuaternionf Yaw(float a){return {0,std::sin(a*.5f),0,std::cos(a*.5f)};}
XrVector3f Add(XrVector3f a,XrVector3f b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
XrVector3f Sub(XrVector3f a,XrVector3f b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
XrVector3f Mul(XrVector3f a,float t){return {a.x*t,a.y*t,a.z*t};}
float Dot(XrVector3f a,XrVector3f b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float Length(XrVector3f a){return std::sqrt(Dot(a,a));}
XrVector3f Rotate(XrQuaternionf q,XrVector3f p){XrVector3f u{q.x,q.y,q.z};XrVector3f c{u.y*p.z-u.z*p.y,u.z*p.x-u.x*p.z,u.x*p.y-u.y*p.x};XrVector3f d{u.y*c.z-u.z*c.y,u.z*c.x-u.x*c.z,u.x*c.y-u.y*c.x};return Add(p,Add(Mul(c,2*q.w),Mul(d,2)));}
XrQuaternionf Inverse(XrQuaternionf q){return {-q.x,-q.y,-q.z,q.w};}
struct Event {Act act;int index=-1;};
struct Button {int component=-1;std::string label;Event e;bool visible=false;int x=25,y=260,w=750,h=58;};
struct Hit {int id=-1;float distance=100;XrVector3f point{};Event event{Act::Wake};};
}

class TabletopWorld final:public AndroidOpenXrProgram {
public:
 explicit TabletopWorld(const std::shared_ptr<Configurations>& c):AndroidOpenXrProgram(c){}
 ~TabletopWorld()override{for(auto& m:models_)if(m)m->WaitForBuildWorker();for(auto& a:scenery_models_)for(auto& m:a)if(m)m->WaitForBuildWorker();for(auto h:hand_trackers_)if(h&&destroy_hand_)destroy_hand_(h);}
 std::string GetApplicationName()override{return "Hi3D One Light Homecoming Native 069 R50";}
 void CustomizedExtensionAndFeaturesInit()override{
  AndroidOpenXrProgram::CustomizedExtensionAndFeaturesInit();
  if(IsExtensionSupported("XR_BD_spatial_anchor")&&IsExtensionSupported("XR_BD_spatial_sensing")&&IsExtensionSupported("XR_EXT_future")){for(auto n:{"XR_EXT_future","XR_BD_spatial_sensing","XR_BD_spatial_anchor"})non_plugin_extensions_.push_back(n);}
  if(IsExtensionSupported(XR_FB_PASSTHROUGH_EXTENSION_NAME))extension_features_manager_->RegisterExtensionFeatures({XR_FB_PASSTHROUGH_EXTENSION_NAME},this);
  if(IsExtensionSupported(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME))non_plugin_extensions_.push_back(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);
  if(IsExtensionSupported(XR_EXT_HAND_TRACKING_EXTENSION_NAME))non_plugin_extensions_.push_back(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
 }
 bool CustomizedSessionStateChange(XrSessionState st)override{if(save_ready_&&st==XR_SESSION_STATE_STOPPING){SuspendInteraction();if(mr_live_&&passthrough_)passthrough_->ResetForRetry();mr_attempted_=mr_live_=false;state_.aligned=state_.real=false;was_focused_=false;OnSaveCheckpoint();}return BasicOpenXrWrapper::CustomizedSessionStateChange(st);}
 void CustomizedSessionDestroy()override{OnSaveCheckpoint();anchor_.Close(); for(auto& h:hand_trackers_)if(h&&destroy_hand_){destroy_hand_(h);h=XR_NULL_HANDLE;}narration_.SetPaused(true);audio_.Pause(true);placed_=false;room_scenery_.Reset();placement_tracking_seconds_=0;mr_attempted_=mr_live_=false;if(passthrough_)passthrough_->ResetForRetry();state_.real=state_.aligned=false;}

 bool CustomizedAppPostInit()override{
  if(!AndroidOpenXrProgram::CustomizedAppPostInit())return false;storage_=GetInternalDataPath();mkdir(storage_.c_str(),0700);sound_mix_=Tabletop::SoundMix::Load(SoundMixPath());audio_.MixSettings(sound_mix_);voice_choice_=Tabletop::VoiceGuideSelection(VoiceGuidePath());voice_guide_.enabled=voice_choice_!=0;audio_.SetGuideVoice(voice_choice_==2?1:0);
  {XrSystemProperties system{XR_TYPE_SYSTEM_PROPERTIES};XrInstanceProperties runtime{XR_TYPE_INSTANCE_PROPERTIES};
   xrGetSystemProperties(GetXrInstance(),GetXrSystemId(),&system);xrGetInstanceProperties(GetXrInstance(),&runtime);
   profiler_.Open(storage_+"/hi3d-performance-r8.jsonl",system.systemName,runtime.runtimeName,swapchains_.empty()?0:swapchains_[0].width,swapchains_.empty()?0:swapchains_[0].height);}
  auto font=LoadFileFromAsset("hi3d-NotoSansCJKsc-Regular.otf");
  ImGuiRenderer::GetInstance()->SetFontData(std::move(font));
  {std::ifstream f(storage_+"/hi3d-v069-r3-progress.txt");std::string s;std::getline(f,s);Tabletop::ResumeData data;if(journal_.Load(storage_,data)){state_=data.state;user_paused_=data.userPaused;state_.paused=user_paused_;yaw_=data.yaw;scene_size_.Restore(data.zoom);pinned_=data.pinned;resume_fallback_=pinned_;anchor_key_=data.uuid;}else state_.Restore(s);
   if(data.visits.known){town_lit_=data.visits.townLit;physical_visit_done_=data.visits.physicalDone;ocean_visit_=data.visits.ocean;star_visit_=data.visits.stars;}
   else{town_lit_=state_.phase>=Phase::Entry&&state_.phase<=Phase::Complete;physical_visit_done_=state_.phase==Phase::Complete;}
   if(data.visits.known&&state_.phase==Phase::Complete&&!physical_visit_done_)AdoptHarbour();
   data.navigation.Restore(state_,scene_trail_,destination_pending_,entry_intent_);
   if(state_.phase>=Phase::StellarLoading&&state_.phase<=Phase::StellarEntering&&star_visit_)restoring_star_=true;
    stars_requested_=state_.phase>=Phase::StellarLoading; homecoming_audio_step_=int(state_.elapsed>=4)+int(state_.elapsed>=9)+int(state_.elapsed>=14)+int(state_.elapsed>=17); save_ready_=true;
    if(IsExtensionEnabled("XR_BD_spatial_anchor"))anchor_.Init(GetXrInstance(),GetXrSession(),GetXrSystemId(),anchor_key_);}
  {auto frame=Tabletop::CreateAssemblyFrame(OceanMeta::Ocean);std::vector<XrVector3f> vertices;for(auto p:frame.vertices)vertices.push_back({p[0],p[1],p[2]});assembly_frame_=MeshObject(vertices,frame.indices,{.10f,.62f,.70f,1});assembly_frame_->SetSolid(false);assembly_frame_->SetClickable(false);assembly_frame_->SetVisible(false);}
  cursor_=Sphere({Hi3dBrand::Accent.r,Hi3dBrand::Accent.g,Hi3dBrand::Accent.b,1});
  return_marker_=Ring({Hi3dBrand::Accent.r,Hi3dBrand::Accent.g,Hi3dBrand::Accent.b,1},0,2*Pi,.10f);
  return_marker_->SetVisible(false);return_marker_->SetClickable(false);return_marker_->SetSolid(false);
  for(int i=0;i<24;++i){gaze_progress_[i]=Ring({Hi3dBrand::Accent.r,Hi3dBrand::Accent.g,Hi3dBrand::Accent.b,1},i*2*Pi/24,(i+1)*2*Pi/24-.025f,.055f);gaze_progress_[i]->SetVisible(false);}cursor_->SetScale({.009f,.009f,.009f});cursor_->SetVisible(false);
  for(int i=0;i<2;++i){hand_mark_[i]=Box({Hi3dBrand::Accent.r,Hi3dBrand::Accent.g,Hi3dBrand::Accent.b,1});hand_mark_[i]->SetScale({.014f,.014f,.014f});}
  {std::ifstream theme(storage_+"/hi3d-environment.txt");int mode=1;if(theme>>mode)wide_environment_=mode!=0;}
  InitStellarSky();InitImmersiveRoom();
  for(int i=0;i<28;++i)stars_[i]=Sphere(i%4?XrColor4f{.38f,.6f,.78f,1}:XrColor4f{.75f,.57f,.25f,1});
  for(int i=0;i<16;++i){ocean_motes_[i]=Sphere(i%5?XrColor4f{.10f,.62f,.78f,1}:XrColor4f{.95f,.55f,.14f,1});ocean_motes_[i]->SetVisible(false);ocean_motes_[i]->SetClickable(false);}
  for(int i=0;i<4;++i)proxies_[i]=Sphere({.25f,.6f,.65f,1});
  for(auto& m:desk_marks_){m=Box({Hi3dBrand::Accent.r,Hi3dBrand::Accent.g,Hi3dBrand::Accent.b,1});m->SetVisible(false);m->SetClickable(false);}
  InitOceanExhibit();InitOceanPlay();InitPanel();InitHands();RequestTrackingPermissions();
  passthrough_=std::dynamic_pointer_cast<Passthrough>(extension_features_manager_->GetRegisterExtension(XR_FB_PASSTHROUGH_EXTENSION_NAME));
  try{audio_ok_=audio_.Init([this](const std::string& n){return LoadFileFromAsset(n);});}catch(const std::exception& e){PLOGE("WAV: %s",e.what());}
  if(narration_.Init(android_app_->activity)){
   if(voice_choice_>0){const int restored=narration_.Restore();if(restored>=0){narrating_=true;voice_guide_.Resume(CurrentGuideScene(),restored);}}
   else narration_.Stop();
   PLOGI("Voice guide ready: Android media playback (%d pairs)",Tabletop::GuideClipCount);
  }
  else if(audio_.InitGuide([this](const std::string& n){return LoadFileFromAsset(n);}))PLOGI("Voice guide ready: native audio fallback");
  else PLOGW("Voice guide fallback clips unavailable");
  marine_=std::make_unique<Tabletop::Marine>(LoadFileFromAsset("ocean/hi3d-marine-v069.bin"));FinishLoading();last_=std::chrono::steady_clock::now();UpdateUI();return true;
 }
 bool CustomizedPreRenderFrame()override{
  auto now=std::chrono::steady_clock::now();float dt=std::clamp(std::chrono::duration<float>(now-last_).count(),0.f,.05f);last_=now;input_time_+=dt;bool focus=IsSessionFocused();
  if(focus!=was_focused_){ConfigureAudioFocus(focus);if(state_.phase==Phase::Homecoming)PLOGI("Homecoming focus=%d elapsed=%.2fs",focus,state_.elapsed);}
  if(focus&&!was_focused_){hint_until_=input_time_+8;state_.paused=user_paused_;ResetPointers();last_buttons_=current_frame_in_.all_buttons_bitmask;if(placed_&&!panel_manual_)DockInFront();UpdateUI();}
  if(focus&&!mr_attempted_)StartMR(false);
  if(mr_live_&&passthrough_&&passthrough_->HasFault()){mr_live_=state_.real=false;state_.MovedWindow();mr_failure_text_="系统现实透视发生中断";WriteMRDiagnostics("runtime-state-event");UpdateUI();}
  if(focus)UpdateReference();
  if(!placed_){
   const auto flags=current_frame_in_.head_location_flags;
   const bool valid=focus&&(flags&XR_SPACE_LOCATION_POSITION_VALID_BIT)&&(flags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)&&Tabletop::Finite(current_frame_in_.head_pose.position);
   placement_tracking_seconds_=valid?placement_tracking_seconds_+dt:0;
   if(placement_tracking_seconds_>=.20f)PlaceTable();
  }if(was_focused_&&!focus){SuspendInteraction();Persist();}was_focused_=focus;FinishLoading();if(focus)ServiceSceneryLoading();
  if(focus&&input_time_-last_hand_retry_>2.f&&(!hand_trackers_[0]||!hand_trackers_[1])){last_hand_retry_=input_time_;InitHands();}
  std::vector<Event> events;{std::lock_guard<std::mutex> l(event_mutex_);events.swap(events_);}if(focus)for(auto e:events)Handle(e);
  if(exit_requested_)return true;
  if(focus&&placed_)ServiceNavigation();
  if(focus&&placed_&&!state_.paused&&!SceneModal()&&state_.phase==Phase::StellarLoading&&ReadyForPhase()&&StarsReady()){auto old=state_.phase;state_.Go(Phase::StellarEntering);PhaseChanged(old);}
  if(focus&&placed_&&!state_.paused&&!SceneModal()&&entry_intent_.Ready(state_.phase,ready_)){Event selected{Act(entry_intent_.pending),entry_intent_.pendingIndex};entry_intent_.Cancel();Handle(selected);}
  auto old=state_.phase;float step=Tabletop::SceneClockStep(old,dt,focus,state_.paused,ReadyForPhase(),placed_,SceneModal());
  if(retreat_.Active())retreat_.Advance(step);
  if(story_seat_>=0&&step>0&&(story_remaining_-=step)<=0){story_seat_=-1;UpdateUI();}
  if(step>0 && (state_.phase==Phase::Homecoming||state_.phase==Phase::StellarExplore||state_.phase==Phase::Outro||state_.phase==Phase::StellarConverge||state_.phase==Phase::StellarKeepsake)&& (checkpoint_clock_+=step)>=2){checkpoint_clock_=0;Persist();}
  const float previousElapsed=state_.elapsed;if(state_.Tick(step,focus)){if(state_.phase!=old){AdoptArrival(old);PhaseChanged(old);}else{Persist();UpdateUI();}}
  if(step>0&&state_.phase==old){switch(Tabletop::Art::AccentAt(state_,previousElapsed)){
   case Tabletop::Art::Accent::Tide:audio_.Accent(Tabletop::ScoreCue::Dive,.54f);break;
   case Tabletop::Art::Accent::Stars:audio_.Accent(Tabletop::ScoreCue::Align,.46f);break;
   case Tabletop::Art::Accent::Homecoming:audio_.Accent(Tabletop::ScoreCue::Return,.42f);break;
   case Tabletop::Art::Accent::ReturnToHarbour:audio_.Accent(Tabletop::ScoreCue::Return,.55f);break;
   case Tabletop::Art::Accent::None:break;
  }}
  if(!(focus&&placed_)){attention_.Reset();eye_ray_.Reset();head_ray_.Reset();cursor_->SetVisible(false);for(auto& g:gaze_progress_)g->SetVisible(false);for(auto& h:hand_mark_)h->SetVisible(false);ReleaseGrabs();}
  marine_->quietFrame=state_.phase==Phase::Quiet;
  if(marine_->quietFrame&&animations_[1])for(int actor=0;actor<12;++actor)for(int axis=0;axis<3;++axis)marine_->restShift[actor][axis]=animations_[1]->bind[Tabletop::Marine::PickNodes[actor]].p[axis]-marine_->reference[actor][axis];
  auto viewer=ViewerFor(1);marine_->StepInteraction(viewer?step:0,state_.phase==Phase::Explore||state_.phase==Phase::Quiet,viewer?&*viewer:nullptr);if(step>0&&viewer&&marine_->held>=0&&marine_->limited[marine_->held])++carry_limited_;
  if(marine_->blockedActor>=0){const int actor=marine_->blockedActor;marine_->blockedActor=-1;PLOGI("Return blocked actor=%d",actor);
   if(group_recall_.active)group_recall_.Blocked(actor);else{message_="归位路线被挡住了 · 请挪开手或物体后再试";UpdateUI();}}
  if(group_recall_.active&&step>0&&state_.phase==Phase::Explore){
   switch(group_recall_.Advance(*marine_)){
   case Tabletop::RecallStatus::Done:Handle({Act::Return});break;
   case Tabletop::RecallStatus::Obstructed:message_="还有伙伴的归路被挡住 · 请挪开手或物体，再选游回归位";UpdateUI();break;
   case Tabletop::RecallStatus::Returning:break;}
  }
  // Keep the rendered pose, including user-placed animals, during departure.
  if(ready_[1]&&animations_[1]&&state_.IsOcean()&&!retreat_.Active())marine_->Update(state_,*animations_[1],*models_[1]);
  if(state_.IsHandoff()){if(state_.real&&!mr_live_)state_.MovedWindow();state_.real=mr_live_;}else state_.real=false;
  bool sound=audio_.Service(focus);if(sound!=audio_ok_){audio_ok_=sound;PLOGI("Audio ready=%d error=%d",sound,audio_.LastError());}
  narration_.SetPaused(!focus||state_.paused||!placed_||!ReadyForPhase());
  audio_.Pause(!focus||state_.paused||!audio_ok_);audio_.Stellar(state_.IsStars());if(focus&&input_time_>=next_voice_status_){next_voice_status_=input_time_+.12f;narrating_=narration_.Available()?narration_.Busy():audio_.GuideBusy();}
  const auto score=Presentation();
  audio_.SceneScore(score.town,score.ocean,score.stars);
  audio_.Level(SceneModal()?.28f:IsHandoff()?.34f:state_.phase==Phase::Homecoming?.90f:.72f);
  if(audio_ok_&&focus&&!state_.paused&&!confirmation_open_&&!audio_started_cue_){audio_started_cue_=true;audio_.Play(5,.42f);}
  if(focus&&!state_.paused&&!confirmation_open_&&state_.phase==Phase::Homecoming){static const float times[]={4,9,14,17};static const int cues[]={2,3,4,19};while(homecoming_audio_step_<4&&state_.elapsed>=times[homecoming_audio_step_])audio_.Play(cues[homecoming_audio_step_++],.48f);}
  using Guide=Tabletop::GuideScene;
  if(panel_drag_hand_<0)voice_guide_.Drop(Guide::PanelDrag);
  if(marine_owner_<0){voice_guide_.Drop(Guide::AnimalGrab);voice_guide_.Drop(Guide::StarGrab);}
  const int guideCue=voice_guide_.Update(CurrentGuideScene(),focus&&(narration_.Available()||audio_ok_)&&placed_&&ReadyForPhase()&&!state_.paused&&!SceneModal(),dt,narrating_,!InteractionOwners());
  PlayVoice(guideCue);audio_.Speaking(narrating_);
  // World placement is fixed. Head motion changes the view only; no inertial spin.
  if(focus&&placed_){if(!desk_.mode){anchor_.Tick(app_space_,current_frame_in_.predicted_display_time);if(anchor_.newKey){anchor_key_=anchor_.key;anchor_.newKey=false;Persist();} if(anchor_.newPose&&pinned_&&Tabletop::Finite(anchor_.located.position)){auto a=anchor_.located;auto ang=Heading(a.orientation);if(!localized_||Length(Sub(a.position,center_))>.004f)center_=origin_=a.position;if(!localized_||std::abs(std::remainder(ang-base_yaw_,2*Pi))>.006f)base_yaw_=ang;localized_=true;}}}
  RenderWorld(step);UpdateSafePanel(dt);
  if(focus&&placed_){auto c=center_;float y=yaw_,z=scene_size_.Scale();Input(dt);
   if(Length(Sub(c,center_))>.00001f||y!=yaw_||z!=scene_size_.Scale()){RenderWorld(0);UpdateSafePanel(0);}}
  ui_clock_+=dt;if(ui_clock_>.25f){ui_clock_=0;UpdateUI();}
  profiler_.Frame(now,Hi3dPerf::Ms(Hi3dPerf::Clock::now()-now),int(state_.phase),focus&&!state_.paused,current_frame_in_.predicted_display_period/1000000.0);return true;
 }
private:
 Tabletop::ScenePresence Presentation()const{
  if(state_.phase==Phase::StellarReturn&&star_departure_)return Tabletop::HarbourTransfer(star_return_from_,state_.elapsed,Tabletop::StellarReturnSeconds);
  return retreat_.Apply(Tabletop::VisibleScene(state_,ready_[1]));
 }
 bool IsHandoff()const{return state_.IsHandoff();}
 bool StarsReady()const{for(int i=3;i<8;++i)if(!ready_[i])return false;return true;}
 unsigned QueuedSceneAssets()const{return Tabletop::QueuedAssets(destination_pending_,entry_intent_.pending);}
 int RecoverySlot()const{return Tabletop::RecoveryAsset(state_,failed_,QueuedSceneAssets());}
 bool ReadyForPhase()const{return Tabletop::PhaseResourcesReady(state_.phase,ready_,state_.starsFromOcean,state_.starsReplay)&&(state_.phase!=Phase::StellarLoading||Tabletop::BlockingAsset(state_.phase,state_.starsFromOcean,failed_,state_.starsReplay)<0);}
 void RetryAsset(int slot){if(slot<0||!failed_[slot])return;failed_[slot]=false;retry_slot_=slot;message_.clear();}
 void MarkLoadFailed(int slot,const char* reason){
  if(slot>=0){failed_[slot]=true;if(models_[slot]){models_[slot]->WaitForBuildWorker();scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).RemoveObject(models_[slot]);models_[slot].reset();}animations_[slot].reset();}
  pending_=nullptr;pending_slot_=-1;
  PLOGE("Asset slot=%d: %s",slot,reason);UpdateUI();
 }
 Tabletop::GuideScene CurrentGuideScene()const{
  using G=Tabletop::GuideScene;
  if(retreat_.Active())return G::None;
  switch(state_.phase){
   case Phase::Town:return G::Town;
   case Phase::Entry:return ready_[1]?(returned_from_ocean_?G::ReturningTown:G::TownReady):G::None;
   case Phase::Explore:return G::Ocean;
   case Phase::Homecoming:return G::Homecoming;
   case Phase::Quiet:case Phase::Keyreturn:case Phase::Ready:case Phase::Revealing:return G::Assembled;
   case Phase::Reality:return !mr_live_?G::RealityUnavailable:state_.aligned?G::RealityTake:G::RealityAlign;
   case Phase::Taken:return G::Taken;
   case Phase::Closing:case Phase::Outro:return G::Outro;
   case Phase::Complete:return returned_from_ocean_?G::ReturningTown:G::Complete;
   case Phase::StellarSafe:return G::StellarSafe;
   case Phase::StellarEntry:return G::StellarEntry;
   case Phase::StellarEntering:return G::StellarSky;
   case Phase::StellarExplore:return G::StellarExplore;
   case Phase::StellarConverge:return G::StellarConverge;
   case Phase::StellarKey:return G::StellarKey;
   case Phase::StellarKeepsake:return G::StellarKeepsake;
   case Phase::StellarFinale:return G::StellarFinale;
   case Phase::StellarReturn:return G::StellarReturn;
   default:return G::None;
  }
 }
 void PresentStory(int seat){story_seat_=seat;story_remaining_=12.6f;UpdateUI();}
 void PlayVoice(int cue){if(cue<0)return;if(narration_.Available())narration_.Play(cue,voice_choice_==2);else audio_.Guide(cue);narrating_=true;next_voice_status_=input_time_+.22f;
  using Guide=Tabletop::GuideScene;
  if(cue==int(Guide::PanelDrag))spoken_panel_=true;
  if(cue==int(Guide::AnimalGrab)||cue==int(Guide::StarGrab))spoken_grab_[cue==int(Guide::StarGrab)]=true;
  const int seat=cue-int(Tabletop::GuideScene::StoryKang);if(state_.phase==Phase::StellarExplore&&seat>=0&&seat<4)PresentStory(seat);
  PLOGI("Voice guide cue=%d phase=%d",cue,int(state_.phase));}
 bool RequestVoice(Tabletop::GuideScene cue,bool incidental=false){return voice_guide_.Request(CurrentGuideScene(),cue,incidental);}
 float InteractionPan(XrVector3f point)const{
  const auto head=current_frame_in_.head_pose;
  const auto delta=Sub(point,head.position);
  return .75f*std::clamp(Dot(delta,Rotate(head.orientation,{1,0,0}))/std::max(.28f,Length(delta)),-1.f,1.f);
 }
 void UiAnswer(){audio_.Play(6,.20f,InteractionPan(panel_pose_.position));Feedback();}
 void LoadSlot(int slot){
  static const char* names[]={"hi3d-town-high.glb","hi3d-ocean-animated-high.glb","hi3d-tidal-key-runtime.glb","hi3d-court-runtime.glb","hi3d-kang-runtime.glb","hi3d-xu-runtime.glb","hi3d-lou-runtime.glb","hi3d-shi-runtime.glb"};
  names_[slot].clear();children_[slot].clear();protected_cache_[slot].valid=false;load_cpu_ms_[slot]=0;load_bytes_[slot]=0;load_gpu_ms_[slot]=load_gpu_peak_ms_[slot]=0;auto m=std::make_shared<GltfModel>();std::string path=std::string("ocean/")+names[slot];
  m->SetBuilderFunction([this,path,slot](){auto began=Hi3dPerf::Clock::now();auto bytes=LoadFileFromAsset(path);load_bytes_[slot]=bytes.size();auto g=LoadGLTF(bytes);bytes.clear();bytes.shrink_to_fit();if(slot==1||slot>=4)animations_[slot]=std::make_unique<Tabletop::Animation>(*g);for(auto& n:g->nodes){names_[slot].push_back(n.name);children_[slot].push_back(n.children);}Gltf::ModelBuilder builder(g);load_cpu_ms_[slot]=Hi3dPerf::Ms(Hi3dPerf::Clock::now()-began);return builder;},true);
  models_[slot]=m;pending_slot_=slot;pending_=m->BuildObject(graphics_plugin_->GetPbrResources());m->SetVisible(false);m->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(m);
 }
 void FinishLoading(){
  if(pending_){const int slot=pending_slot_;
   try{auto start=Hi3dPerf::Clock::now();pending_();const double ms=Hi3dPerf::Ms(Hi3dPerf::Clock::now()-start);
    load_gpu_ms_[slot]+=ms;load_gpu_peak_ms_[slot]=std::max(load_gpu_peak_ms_[slot],ms);
    if(!models_[slot]->IsValid())return;
    if(slot==1&&!marine_->BindPlankton(names_[1]))PLOGW("Plankton rig bindings incomplete");
    profiler_.Load(slot,load_cpu_ms_[slot].load(),load_gpu_ms_[slot],load_gpu_peak_ms_[slot],load_bytes_[slot].load());
    ready_[slot]=true;pending_=nullptr;pending_slot_=-1;UpdateUI();
   }catch(const std::exception& e){MarkLoadFailed(slot,e.what());}
  }
  // Use a ready foreground first; give its small backdrop a chance before the heavy speculative ocean load.
  const auto queued=QueuedSceneAssets();
  const int slot=Tabletop::NextSceneAsset(state_.phase,state_.starsFromOcean,stars_requested_,retry_slot_,ready_,failed_,state_.starsReplay,queued);
  const bool idleTown=slot==1&&retry_slot_!=1&&ready_[0]&&state_.phase<=Phase::Awakening&&queued==0;
  if(idleTown&&(!scenery_models_[3][0]||scenery_loading_==3)&&!scenery_failed_[3])return;
  if(slot<0)return;
  if(retry_slot_==slot)retry_slot_=-1;
  try{LoadSlot(slot);}catch(const std::exception& e){MarkLoadFailed(slot,e.what());}
 }
 void PlaceTable(){if(!(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_POSITION_VALID_BIT)||!(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))return;placement_tracking_seconds_=0;auto h=current_frame_in_.head_pose;XrVector3f f=Rotate(h.orientation,{0,0,-1});f.y=0;float l=Length(f);f=l<.01f?XrVector3f{0,0,-1}:Mul(f,1/l);base_yaw_=std::atan2(-f.x,-f.z);center_=Add(h.position,Mul(f,1.12f));center_.y=h.position.y-.52f;origin_=center_;room_scenery_.EnsurePlacement(center_,base_yaw_);view_elevation_=0;placed_=true;eye_ray_.Reset();head_ray_.Reset();attention_.Reset();DockInFront();}
 Tabletop::UiContext UIContext()const{const bool failure=RecoverySlot()>=0;return {state_,confirmation_open_,view_menu_,ReadyForPhase()&&!failure,failure,ready_[1],mr_live_,retreat_.Active(),scene_menu_,destination_pending_>=0||entry_intent_.pending>=0,bool(scene_trail_.Previous(Tabletop::CurrentDestination(state_)))};}
 UiSafe::Footprint VisiblePanelFootprint()const{return FullTools()?Tabletop::PanelFootprint(true):Tabletop::Instrument::Footprint();}
 bool ClearPanel(XrPosef pose,UiSafe::Footprint footprint,const std::vector<UiSafe::Box>& scene,const std::array<XrVector3f,2>& eyes)const{
  return FullTools()?UiSafe::Clear(pose,footprint,scene,eyes):Tabletop::Instrument::Clear(pose,footprint,scene,eyes);
 }
 bool FindPanel(XrPosef& pose,UiSafe::Footprint footprint,const std::vector<UiSafe::Box>& scene,const std::array<XrVector3f,2>& eyes,XrPosef head,XrVector3f table)const{
  return FullTools()?UiSafe::ChooseNear(pose,footprint,scene,eyes,head,table):Tabletop::Instrument::Choose(pose,footprint,scene,eyes,head,table,base_yaw_);
 }
 void ShowInstrument(){for(int i=0;i<3;++i)if(instrument_shell_[i]){instrument_shell_[i]->SetPose(panel_pose_);instrument_shell_[i]->SetVisible(placed_&&panel_visible_&&!FullTools()&&i==instrument_theme_);}}
 void UpdateSafePanel(float dt){
  if(!panel_plane_)return;
  if(!placed_){panel_visible_=false;panel_plane_->SetVisible(false);ShowInstrument();return;}
  std::vector<UiSafe::Box> protectedScene;
  for(size_t slot=0;slot<models_.size();++slot){auto m=models_[slot];if(!m||!ready_[slot]||!m->IsVisible())continue;
   auto* animation=animations_[slot].get();const auto& boxes=protected_cache_[slot].Read(animation?animation->hi3dPoseRevision:0,m->GetPose(),m->GetScale(),[&](){std::vector<XrMatrix4x4f> locals;
   if(animation){locals.resize(animation->current.size());for(size_t n=0;n<locals.size();++n){locals[n]=animation->original[n];if(!animation->matrix[n]){const auto& p=animation->current[n];XrVector3f pos{p.p[0],p.p[1],p.p[2]},scale{p.s[0],p.s[1],p.s[2]};XrQuaternionf q{p.q[0],p.q[1],p.q[2],p.q[3]};XrMatrix4x4f_CreateTranslationRotationScale(&locals[n],&pos,&q,&scale);}}}
   return UiSafe::ProtectedBoxes(UiSafeData::Models[slot],animation?&locals:nullptr,m->GetPose(),m->GetScale(),slot==0);});protectedScene.insert(protectedScene.end(),boxes.begin(),boxes.end());
  }
  if(PlayActive())for(int slot=0;slot<Tabletop::PlaySlots;++slot)if(play_.Visible(slot)){
   auto at=PlayWorld(play_.Local(slot));float r=.075f*PlayScale();protectedScene.push_back(UiSafe::FromMinMax(Sub(at,{r,r,r}),Add(at,{r,r,r})));}
  if(state_.IsHandoff()&&state_.aligned){float r=.45f*scene_size_.Scale();protectedScene.push_back(UiSafe::FromMinMax(Sub(center_,{r,.02f,r}),Add(center_,{r,.40f*scene_size_.Scale(),r})));}
  // Protect visible models; direct MR handoff has no circular window.
  std::array<XrVector3f,2> eyes{current_frame_in_.views[0].pose.position,current_frame_in_.views[1].pose.position};
  const bool full=FullTools();panel_footprint_=VisiblePanelFootprint();
  panel_protected_scene_=std::move(protectedScene);panel_eyes_=eyes;
  const bool layoutChanged=panel_full_!=full;
  if(layoutChanged){
   if(full){compact_dock_=panel_pose_;compact_manual_=panel_manual_;panel_manual_=false;
    auto facing=Rotate(panel_pose_.orientation,{0,0,1});panel_pose_.orientation=Yaw(std::atan2(facing.x,facing.z));}
   else if(compact_dock_){panel_pose_=*compact_dock_;panel_manual_=compact_manual_;}
   else {panel_manual_=false;panel_pose_=Tabletop::Instrument::Incline(panel_pose_);}
   if(!full){compact_dock_.reset();instrument_anchor_=center_;}
   panel_full_=full;panel_layout_.placed=false;panel_layout_.cooldown=0;
  }
  if(!full&&!panel_manual_&&!layoutChanged&&Length(Sub(center_,instrument_anchor_))>.012f){panel_pose_.position=Add(panel_pose_.position,Sub(center_,instrument_anchor_));instrument_anchor_=center_;}
  if(panel_drag_hand_>=0){panel_layout_.placed=true;panel_layout_.cooldown=.85f;}
  if(panel_layout_.UpdateNearWith(panel_pose_,panel_footprint_,panel_protected_scene_,eyes,center_,dt,panel_manual_||panel_drag_hand_>=0,
    [this](XrPosef p,auto f,const auto& s,const auto& e){return ClearPanel(p,f,s,e);},
    [this](XrPosef& p,auto f,const auto& s,const auto& e,XrPosef h,XrVector3f t){return FindPanel(p,f,s,e,h,t);})||layoutChanged){
   panel_gaze_.ClearAim();locked_id_=hover_id_=-1;cursor_->SetVisible(false);for(auto& g:gaze_progress_)g->SetVisible(false);
  }
  panel_visible_=panel_layout_.visible;panel_plane_->SetPose(panel_pose_);panel_plane_->SetVisible(panel_visible_);ShowInstrument();
 }
 bool Primary(Act a)const{switch(a){case Act::Wake:case Act::Enter:case Act::Return:case Act::Align:case Act::Take:case Act::Continue:case Act::WakeStars:case Act::StarsLoad:case Act::StarsEnter:case Act::StarCall:case Act::StarKey:case Act::Confirm:return true;default:return false;}}
 
 void StyleButton(Button& b,bool hot,bool charging=false){auto style=Hi3dBrand::Style(Primary(b.e.act)||(b.e.act==Act::SceneSize&&b.e.index==scene_size_.Index()),hot,hot&&charging);auto bg=style.background,fg=style.text;
  panel_->SetComponentBgColor(b.component,bg.r,bg.g,bg.b,1);panel_->SetComponentTextColor(b.component,fg.r,fg.g,fg.b,1);
  auto hover=Hi3dBrand::Style(Primary(b.e.act),true).background,active=Hi3dBrand::Style(Primary(b.e.act),true,true).background;
  panel_->SetComponentInteractionColors(b.component,hover.r,hover.g,hover.b,active.r,active.g,active.b);
 }
 void SetElevation(float x){if(pinned_)return;float next=Tabletop::Elevation(x);float y=Tabletop::TableHeight(origin_.y+view_elevation_-next,current_frame_in_.head_pose.position.y);center_.y+=y-origin_.y;origin_.y=y;view_elevation_=next;}
 void ApplyView(int i){ReleaseGrabs();spin_=0;switch(i){case 0:yaw_-=Pi/6;break;case 1:yaw_+=Pi/6;break;case 2:SetElevation(view_elevation_+.08f);break;case 3:SetElevation(view_elevation_-.08f);break;case 4:SetElevation(0);break;case 5:SetElevation(.36f);break;}}
 void Queue(Act a,int i=-1){std::lock_guard<std::mutex> l(event_mutex_);events_.push_back({a,i});}
 Phase HarbourPhase()const{return physical_visit_done_?Phase::Complete:town_lit_?Phase::Entry:Phase::Town;}
 void AdoptHarbour(){state_.Go(HarbourPhase());state_.assembled=physical_visit_done_;state_.starsFromOcean=state_.starsReplay=false;}
 void SaveOceanVisit(){
  if(state_.phase==Phase::Entering)return;
  ReleaseGrabs();ocean_visit_=Tabletop::OceanVisit(state_);
  ocean_placement_.reset();if(state_.phase==Phase::Explore||state_.phase==Phase::Quiet)ocean_placement_=marine_->SavePlacement();
  ocean_exhibit_=exhibit_;ocean_play_=play_;ocean_play_.CancelGrab();ocean_recall_=group_recall_;
 }
 void SaveStarVisit(){
  if(state_.phase<Phase::StellarExplore)return;
  ReleaseGrabs();star_visit_=Tabletop::StarsVisit(state_);stellar_visit_placement_=stellar_inspect_;
 }
 void AdoptArrival(Phase old){
  if(old==Phase::Awakening)town_lit_=true;
  if(old==Phase::Outro)physical_visit_done_=true;
  if(old==Phase::StellarReturn){AdoptHarbour();return;}
  if(old==Phase::Entering&&ocean_visit_){state_=*ocean_visit_;restoring_ocean_=true;}
  if(old==Phase::StellarEntering&&star_visit_&&restoring_star_){state_=*star_visit_;state_.assembled=true;}
 }
 void CancelTravel(){destination_pending_=-1;entry_intent_.Cancel();scene_trail_.Cancel(Tabletop::CurrentDestination(state_));Persist();}
 void ServiceNavigation(){
  using D=Tabletop::Destination;
  if(destination_pending_<0||SceneModal())return;
  const auto next=D(destination_pending_);
  if(Tabletop::CurrentDestination(state_)==next){destination_pending_=-1;return;}
  const auto act=Tabletop::NextTravelAction(state_,next,retreat_.Active(),entry_intent_.pending>=0);if(!act)return;
  if(*act==Act::WakeStars||*act==Act::Enter||*act==Act::ReenterOcean)destination_pending_=-1;
  Handle({*act,*act==Act::Wake?Tabletop::PanelWakeIndex:-1});
 }
 Act BackAction()const{
  if(SceneModal())return Act::Cancel;
  if(panel_controls_)return Act::Tools;
  if(destination_pending_>=0||entry_intent_.pending>=0||retreat_.Active()||state_.phase==Phase::StellarReturn)return Act::Cancel;
  if(state_.phase==Phase::Reality&&state_.aligned)return Act::RealityBack;
  if(scene_trail_.Previous(Tabletop::CurrentDestination(state_)))return Act::PreviousScene;
  return Tabletop::CurrentDestination(state_)!=Tabletop::Destination::Town?Act::TownBack:Act::ExitApp;
 }
 void Handle(Event e){if(exit_requested_)return;for(auto& tap:gaze_tap_)tap.Clear();for(auto& h:scene_hold_)h.Clear();auto old=state_.phase;bool confirmed=false;
  if(e.act==Act::OceanRecall){
   if(e.index>=12&&e.index<16&&state_.phase==Phase::StellarExplore&&stellar_inspect_[e.index-12].placed){auto& a=stellar_inspect_[e.index-12];const auto model=models_[e.index-8];
    audio_.Play(8,.28f,InteractionPan(Tabletop::ModelBoundsCenter(model->GetPose(),model->GetScale(),StellarAnimalBounds(e.index-12))));a.placed=false;a.target={};a.targetTurn={0,0,0,1};Feedback();}
   else if(MarineAvailable()&&marine_->IsPlaced(e.index)){const auto model=models_[1];
    audio_.Play(8,.28f,InteractionPan(Tabletop::ModelBoundsCenter(model->GetPose(),model->GetScale(),MarineBounds(e.index))));marine_->Recall(e.index);Feedback();}return;}
  if(e.act==Act::OceanGlow){if(state_.phase==Phase::Explore&&e.index>=0&&e.index<3){glow_target_=e.index;glow_until_=input_time_+2.8f;audio_.Play(4,.23f);Feedback();}return;}
  if(e.act==Act::OceanDiscover){
   if(Tabletop::ExhibitIndex(e.index)&&IsSessionFocused()&&Tabletop::ExhibitAvailable(old,ReadyForPhase(),placed_,state_.paused,SceneModal())&&
      (!play_.Running()||play_.won||play_.mode!=int(Tabletop::ExhibitTargets[e.index].area))&&exhibit_.Trigger(e.index)){
    play_.Start(exhibit_.area);const int cues[]={2,3,5};audio_.Play(cues[int(exhibit_.area)],.47f);
    using G=Tabletop::GuideScene;constexpr G tips[]={G::OceanJelly,G::OceanSonar,G::OceanCrab};RequestVoice(tips[int(exhibit_.area)]);
    Feedback();attention_.Block();UpdateUI();
   }return;
  }
  if(e.act==Act::OceanPlay){
   if(PlayActive()&&play_.Apply(e.index)){
    const int cues[]={9,6,7},win[]={16,18,4};
    const float pan=PlayPlacesX(e.index);audio_.Play(play_.won?(play_.Sum()==3?16:win[play_.mode]):cues[play_.mode],play_.won?.54f:.36f,pan);
    if(play_.won)RequestVoice(play_.Sum()==3?Tabletop::GuideScene::OceanAll:Tabletop::GuideScene::OceanWin);
    Feedback();attention_.Block();UpdateUI();
   }return;
  }
  if(e.act==Act::ExitOcean)entry_intent_.Cancel();
  if(e.act==Act::SceneMenu){if(SceneModal()||Tabletop::SceneTravelBlocked(state_,retreat_.Active()))return;scene_menu_=true;UiAnswer();attention_.Block(true);UpdateUI();return;}
  if(e.act==Act::SceneDestination||e.act==Act::TownBack||e.act==Act::PreviousScene){
   using D=Tabletop::Destination;const auto here=Tabletop::CurrentDestination(state_);
   if(Tabletop::SceneTravelBlocked(state_,retreat_.Active()))return;
   if(e.act==Act::SceneDestination&&!scene_menu_&&(FullTools()||!Tabletop::Instrument::RouteAvailable(UIContext(),e.index)))return;
   const auto previous=scene_trail_.Previous(here);
   const int target=e.act==Act::TownBack?int(D::Town):e.act==Act::PreviousScene?(previous?int(*previous):-1):e.index;
   if(target<0||target>2||target==int(here))return;
   if(here==D::Town)UiAnswer();
   scene_trail_.Begin(here,D(target));
   scene_menu_=panel_controls_=false;state_.paused=user_paused_=false;entry_intent_.Cancel();message_.clear();
   destination_pending_=target==int(D::Town)?-1:target;
   if(here!=D::Town)Handle({here==D::Ocean?Act::ExitOcean:Act::StarsReturn});else ServiceNavigation();
   Persist();attention_.Block(true);UpdateUI();return;
  }
  if(e.act==Act::Tools){if(SceneModal())return;EndTool();view_menu_=false;panel_controls_=!panel_controls_;hint_until_=input_time_+4;UiAnswer();attention_.Block();UpdateUI();return;}
  if(e.act==Act::Environment){
   if(!panel_controls_||SceneModal())return;
   const bool next=!wide_environment_;
   if(Atomic(storage_+"/hi3d-environment.txt",next?"1\n":"0\n")){wide_environment_=next;UiAnswer();}
   else message_="未能保存环境设置。";
   attention_.Block();UpdateUI();return;
  }
  if(e.act==Act::MusicLevel||e.act==Act::EffectsLevel){
   if(!panel_controls_||SceneModal())return;
   auto next=sound_mix_;auto& level=e.act==Act::MusicLevel?next.music:next.effects;level=(level+2)%3;
   if(Atomic(SoundMixPath(),std::to_string(next.music)+" "+std::to_string(next.effects)+"\n")){sound_mix_=next;audio_.MixSettings(sound_mix_);Feedback();}
   else message_="未能保存声音设置。";
   attention_.Block();UpdateUI();return;
  }
  if(e.act==Act::VoiceGuide){
   if(!panel_controls_||SceneModal())return;
   const int next=voice_choice_==1?2:voice_choice_==2?0:1;
   if(Atomic(VoiceGuidePath(),next==0?"off\n":next==2?"female\n":"male\n")){CancelVoiceGuide();voice_choice_=next;voice_guide_.enabled=next!=0;audio_.SetGuideVoice(next==2?1:0);voice_guide_.Restart();UiAnswer();}
   else message_="未能保存语音设置，请检查设备存储空间。";
   attention_.Block();UpdateUI();return;
  }
  if(e.act==Act::Guide){panel_controls_=true;EndTool();guide_=0;view_menu_=false;UiAnswer();attention_.Block();UpdateUI();return;}
  if(e.act==Act::GuidePage){guide_=std::clamp(guide_+e.index,0,3);UiAnswer();attention_.Block();UpdateUI();return;}
  if(e.act==Act::RetryLoad){RetryAsset(RecoverySlot());UpdateUI();return;}
  if(e.act==Act::Place){if(!placed_||state_.aligned||state_.phase==Phase::Taken)return;CancelTravel();EndTool();desk_backup_=center_;desk_.Begin(center_);message_.clear();view_menu_=false;attention_.Block(true);ReleaseGrabs();UpdateUI();return;}
  if(e.act==Act::Recenter&&desk_.mode){auto h=current_frame_in_.head_pose;auto f=Rotate(Yaw(Heading(h.orientation)),{0,0,-.9f});center_=Add(h.position,f);center_.y=h.position.y-.50f;desk_.Begin(center_);attention_.Block(true);UpdateUI();return;}
  if(e.act==Act::Cancel){
   if(confirmation_open_)confirmation_open_=false;
   else if(scene_menu_)scene_menu_=false;
   else if(view_menu_)view_menu_=false;
   else if(desk_.mode||guide_>=0)EndTool();
   else {CancelTravel();message_.clear();}
   UiAnswer();attention_.Block(true);UpdateUI();return;
  }
  if(e.act==Act::Confirm){if(!confirmation_open_)return;e=confirmation_event_;confirmation_open_=false;confirmed=true;}
  if((guide_>=0||desk_.mode)&&e.act!=Act::ExitApp){return;}
  if(e.act==Act::ExitOcean&&!state_.IsOcean())return;
  if(e.act==Act::ViewMenu){if(!state_.paused&&!IsHandoff()&&ReadyForPhase()){view_menu_=!view_menu_;attention_.Block();UpdateUI();}return;}
  if(e.act==Act::ViewStep){if(!state_.paused&&!IsHandoff()&&view_menu_&&ReadyForPhase()){ApplyView(e.index);Persist();attention_.Block();Feedback();UpdateUI();}return;}
  if(e.act==Act::SceneSize){
   if(view_menu_&&IsSessionFocused()&&placed_&&mr_live_&&!state_.paused&&!IsHandoff()&&ReadyForPhase()&&!confirmation_open_&&guide_<0&&!desk_.mode&&marine_owner_<0&&play_.grab<0&&panel_drag_hand_<0&&scene_size_.Select(e.index)){
    Persist();attention_.Block();Feedback();UpdateUI();
   }return;
  }
  if(e.index!=SceneDirect&&(e.act==Act::Align||e.act==Act::Take||e.act==Act::Continue||e.act==Act::StarKey))return;
  if(e.act==Act::RealityBack&&(!state_.IsHandoff()||!state_.aligned||SceneModal()))return;
  if(e.index==SceneDirect){
   if(!IsSessionFocused()||!placed_||SceneModal()||state_.paused||state_.phase!=Phase::Reality||!state_.assembled||!ReadyForPhase())return;
   if(e.act==Act::Align){if(!mr_live_||!state_.real||state_.aligned)return;confirmed=true;}
   else if(e.act==Act::Take){if(!PickupAllowed())return;confirmed=true;}
   else if(e.act!=Act::RealityRetry)return;
  }
  if(!confirmed&&(e.act==Act::Reset||e.act==Act::ExitApp)){
   confirmation_event_=e;confirmation_open_=true;view_menu_=false;attention_.Block(true);ReleaseGrabs();UpdateUI();return;
  }
  if(e.act==Act::ExitApp){ExitApplication();return;}
  if(e.act==Act::ExitOcean){
   const auto before=Presentation();const bool frame=state_.ShowAssemblyFrame();
   if(Tabletop::SceneTravelBlocked(state_,retreat_.Active()))return;
   SaveOceanVisit();if(state_.Apply(e.act)){AdoptHarbour();retreat_.Begin(before,frame);ClearHandoff();ReleaseGrabs();spin_=0;audio_.StopEffects();audio_.Accent(Tabletop::ScoreCue::Return,.49f);PhaseChanged(old);message_.clear();Persist();Feedback();attention_.Block();UpdateUI();}return;
  }
  if(e.act==Act::Recenter){if(IsHandoff()||state_.paused)return;ReleaseGrabs();if(!pinned_)placed_=false;DockInFront();attention_.Block();UpdateUI();return;}
  if(e.act==Act::RealityRetry){if(!state_.paused){StartMR(true);if(IsHandoff()){state_.MovedWindow();state_.real=mr_live_;}Feedback();attention_.Block();UpdateUI();}return;}
  if(retreat_.Active()&&(e.act==Act::Enter||e.act==Act::ReenterOcean||e.act==Act::WakeStars))return;
  if(!state_.paused&&Tabletop::EntryIntent::Matches(e.act,old)){
   if(!entry_intent_.Select(e.act,old,ready_,e.index)){message_=e.act==Act::Wake?"已收到点灯操作，正在载入小镇。":"已收到进入操作，水世界就绪后进入。";ReleaseGrabs();Feedback();attention_.Block();Persist();UpdateUI();return;}
   entry_intent_.Cancel();
  }
  if(e.act!=Act::Pause&&e.act!=Act::Reset&&e.act!=Act::StarsReturn&&!ReadyForPhase()){message_=RecoverySlot()>=0?"当前场景未载入，可就地重试。":"高清资源载入中，请稍候。";UpdateUI();return;}
  if(e.act==Act::Return&&old==Phase::Explore&&!state_.paused&&marine_->LastAway()>=0){
   if(!group_recall_.active){group_recall_.Begin();marine_->Recall(marine_->LastAway());message_="已召回全体 · 伙伴正在沿安全路线游回";audio_.Play(8,.32f);Feedback();UpdateUI();}return;}
  const auto before=Presentation(); const auto prior=state_;
  if(e.act==Act::StarsReturn&&Tabletop::CurrentDestination(state_)==Tabletop::Destination::Stars)SaveStarVisit();
  if(e.act==Act::WakeStars&&state_.phase==Phase::Quiet)SaveOceanVisit();
  if(e.act==Act::WakeStars)restoring_star_=bool(star_visit_);
  if(e.act==Act::StarsReplay){restoring_star_=false;star_visit_.reset();}
  if(state_.Apply(e.act,e.index)){
   if(e.act==Act::StarsReturn){
    if(state_.phase==Phase::StellarReturn){star_departure_=prior;star_return_from_=before;}
    else if(state_.phase==Phase::Complete){AdoptHarbour();if(before.ocean>.01f){retreat_.Begin(before,prior.starsFromOcean);audio_.Accent(Tabletop::ScoreCue::Return,.49f);}}
   }
   if(e.act==Act::Reset){town_lit_=physical_visit_done_=restoring_ocean_=restoring_star_=false;destination_pending_=-1;scene_trail_={};entry_intent_.Cancel();ocean_visit_.reset();star_visit_.reset();ocean_placement_.reset();stellar_visit_placement_={};stellar_inspect_={};exhibit_={};play_={};retreat_={};CancelVoiceGuide();voice_guide_.Restart();ClearHandoff();for(int i=0;i<8;++i)if(ready_[i]&&animations_[i])animations_[i]->Reset();user_paused_=false;spin_=claw_=0;confirmation_open_=view_menu_=false;ReleaseGrabs();failed_.fill(false);retry_slot_=-1;stars_requested_=false;}
   if(e.act==Act::WakeStars)audio_.Play(5,.26f);
   if(e.act==Act::Align){pickup_after_=input_time_+1.f;for(auto& t:pickup_taps_)t.Clear();hint_until_=input_time_+8;audio_.Play(9,.4f);}if(e.act==Act::Take){physical_visit_done_=true;audio_.Play(8,.48f);SaveResult();}
   if(e.act==Act::WakeStars||e.act==Act::StarsLoad)stars_requested_=true;
   if(e.act==Act::StarCall&&e.index>=0&&e.index<4){
    using G=Tabletop::GuideScene;
    static constexpr G stories[]={G::StoryKang,G::StoryXu,G::StoryLou,G::StoryShi};
    audio_.Play(12+e.index,.42f,InteractionPan(models_[4+e.index]->GetPose().position));
    PresentStory(e.index);if(narration_.Available()||audio_ok_)RequestVoice(stories[e.index]);
   }
   if(e.act==Act::StarCall&&e.index>=0&&e.index<4&&Tabletop::Finite(current_frame_in_.head_pose.position)){
    response_viewer_[e.index]=current_frame_in_.head_pose.position;response_viewer_valid_[e.index]=true;
   }
   if(e.act==Act::StarKey)audio_.Play(16,.6f);
   if(e.act==Act::Pause){user_paused_=state_.paused;narration_.SetPaused(user_paused_);confirmation_open_=view_menu_=false;ReleaseGrabs();spin_=0;}
   if(state_.phase!=old)PhaseChanged(old);if(e.act==Act::Reset)scene_trail_={};message_.clear();Persist();Feedback();attention_.Block();UpdateUI();
  }
 }
 void PhaseChanged(Phase old){scene_trail_.Observe(Tabletop::CurrentDestination(old),Tabletop::CurrentDestination(state_));ClearPanelIntent();story_seat_=-1;hint_until_=input_time_+7.f;for(auto& h:scene_hold_)h.Clear();entry_intent_.OnTransition(old,state_.phase);ReleaseGrabs();spin_=0;attention_.Block(old==Phase::Awakening&&state_.phase==Phase::Entry);view_menu_=confirmation_open_=false;PLOGI("v069 phase %d -> %d",int(old),int(state_.phase));
  group_recall_.Clear();if(state_.phase!=Phase::StellarReturn)star_departure_.reset();
  returned_from_ocean_=(state_.phase==Phase::Entry||state_.phase==Phase::Complete)&&((old>=Phase::Entering&&old<=Phase::Outro)||old==Phase::StellarReturn);
  released_look_={};
  if(state_.phase!=Phase::Explore){marine_->ResetInteraction();glow_target_=-1;glow_focus_=0;}
  if(!state_.IsOcean())ocean_focus_light_.Reset();
  if(state_.phase==Phase::Entering||(!state_.IsOcean()&&!retreat_.Active()&&Presentation().ocean<=.002f)){exhibit_={};play_={};}
  if(state_.phase!=Phase::Explore){exhibit_.active=-1;play_.Hide();}
  using Cue=Tabletop::ScoreCue;
  for(auto& t:pickup_taps_)t.Clear();
  if(state_.phase==Phase::Awakening)audio_.Accent(Cue::Light,.58f);
  if(old==Phase::Awakening&&state_.phase==Phase::Entry)audio_.Play(9,.24f);
  if(state_.phase==Phase::Entering){marine_->lastPose=-1;audio_.Play(17,.31f);}
  if(state_.phase==Phase::Homecoming&&!restoring_ocean_){if(animations_[1])marine_->BeginHomecoming(*animations_[1]);homecoming_audio_step_=0;audio_.StopEffects();audio_.Play(1,.48f);}
  if(state_.phase==Phase::Quiet){audio_.Play(9,.38f);audio_.Accent(Cue::Align,.67f);}
  if(state_.phase==Phase::Reality){state_.real=mr_live_;state_.aligned=false;if(mr_live_)audio_.Play(10,.4f);}
  if(state_.phase==Phase::Outro||state_.phase==Phase::Complete)ClearHandoff();
  if(restoring_ocean_){
   if(ocean_placement_)marine_->RestorePlacement(*ocean_placement_);
   if(state_.phase==Phase::Explore){exhibit_=ocean_exhibit_;play_=ocean_play_;group_recall_=ocean_recall_;}
   restoring_ocean_=false;
  }
  if(state_.phase==Phase::StellarEntering){stellar_inspect_=restoring_star_?stellar_visit_placement_:decltype(stellar_inspect_){};for(int i=4;i<8;++i)if(animations_[i])animations_[i]->Reset();response_viewer_valid_.fill(false);}
  else if(state_.IsStars()&&state_.phase!=Phase::StellarReturn)restoring_star_=false;
  if(state_.phase==Phase::StellarConverge)audio_.Play(16,.65f);
  Persist();UpdateUI();
 }
 float TownScale()const{auto b=OceanMeta::Town;return 1.08f/std::max({b.sx,b.sz,b.sy*1.7f});}
 void PutModel(const std::shared_ptr<GltfModel>& m,const OceanMeta::Bounds& b,float baseScale,float presence,float angle){
  if(!m||!m->IsValid())return;float scale=baseScale*(.9f+.1f*presence),sink=(1-presence)*(b.sy*baseScale*1.08f+.03f*scene_size_.Scale());auto off=Rotate(Yaw(angle),Mul({b.cx,b.cy-b.sy*.5f,b.cz},scale));m->SetScale({scale,scale,scale});m->SetPose({Yaw(angle),Sub(Add(center_,{0,-sink,0}),off)});auto& inst=m->GetModelInstance(m->GetDefaultGLTFModelInstanceHandle());inst.Hi3dGrow={center_.y-.0035f*scene_size_.Scale(),center_.y+3,2,0};inst.Hi3dDigital={0,1,-1,0};inst.Hi3dFx={clock_,0,0,0};
 }
 static float SeatAngle(int i){return Tabletop::Contact::StarAngle(i);}
 XrVector3f StarKeyPosition()const{float u=state_.phase==Phase::StellarFinale?1:state_.phase==Phase::StellarKeepsake?Ease(state_.elapsed/7):0;return Add(center_,Rotate(Yaw(base_yaw_+yaw_),Mul({0,3.4f+u*3.4f+.12f*std::sin(clock_),-2.4f*(1-u)},.0315f*scene_size_.Scale())));}
 XrVector3f PickupKeyPosition()const{return Add(center_,Rotate(Yaw(base_yaw_),{.50f*scene_size_.Scale()+.08f,.115f*scene_size_.Scale(),.06f*scene_size_.Scale()}));}
 bool SceneModal()const{return scene_menu_||Tabletop::SceneModal(confirmation_open_,view_menu_,desk_.mode,guide_);}
 bool FullTools()const{return panel_controls_||SceneModal();}
 bool PickupAllowed()const{return (current_frame_in_.head_location_flags&XR_SPACE_LOCATION_POSITION_VALID_BIT)&&(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)&&Tabletop::CanPickUp(state_,mr_live_,IsSessionFocused()&&placed_&&!SceneModal()&&input_time_>=pickup_after_&&ReadyForPhase());}
 void PlaceKey(XrVector3f pos,float size,float angle,bool show){if(!models_[2])return;auto m=models_[2];m->SetVisible(ready_[2]&&show);if(!show||!ready_[2])return;auto b=V069::Key;float scale=size/std::max({b.sx,b.sy,b.sz});auto q=Yaw(angle);m->SetScale({scale,scale,scale});m->SetPose({q,Sub(pos,Rotate(q,Mul({b.cx,b.cy,b.cz},scale)))});auto& inst=m->GetModelInstance(m->GetDefaultGLTFModelInstanceHandle());inst.Hi3dGrow={-1000,1000,2,0};inst.Hi3dFx={clock_,0,0,0};}
 bool PlayActive()const{return play_.Running()&&IsSessionFocused()&&Tabletop::ExhibitAvailable(state_.phase,ready_[1],placed_,state_.paused,SceneModal());}
 float PlayScale()const{return scene_size_.Scale();}
 float PlayYaw()const{return base_yaw_+yaw_;}
 float PlayPlacesX(int slot)const{return Tabletop::PlayPlaces[play_.mode][slot].x;}
 XrVector3f PlayWorld(XrVector3f p)const{return Add(center_,Rotate(Yaw(PlayYaw()),Mul(p,PlayScale())));}
 XrVector3f PlayLocal(XrVector3f p)const{return Mul(Rotate(Inverse(Yaw(PlayYaw())),Sub(p,center_)),1.f/PlayScale());}
 void InitOceanPlay(){
  const XrColor4f base[]={{.76f,.35f,.92f,1},{.14f,.81f,.94f,1},{1,.62f,.21f,1}};
  auto setup=[](const std::shared_ptr<Mesh>& model){model->SetVisible(false);model->SetClickable(false);model->SetMovable(false);model->SetGeometryStatic(true);};
  auto crystal=[&](XrColor4f color){ // Grazing facets keep the pickup recognizable on bright passthrough.
   std::vector<MeshVertex> v;std::vector<uint32_t> ix;
   auto face=[&](XrVector3f a,XrVector3f b,XrVector3f c,float k){for(auto p:{a,b,c}){ix.push_back(uint32_t(v.size()));v.push_back({p,{color.r*k,color.g*k,color.b*k,1}});}};
   for(int i=0;i<6;++i){const float a=i*Pi/3,b=(i+1)*Pi/3;XrVector3f x{.78f*std::cos(a),0,.78f*std::sin(a)},y{.78f*std::cos(b),0,.78f*std::sin(b)};
    face({0,1,0},x,y,i%2?.85f:1.f);face({0,-1,0},y,x,i%2?.53f:.67f);}
   auto model=std::make_shared<Mesh>();model->BuildObject(v,ix);model->EnableWireframe(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(model);setup(model);return model;
  };
  for(int mode=0;mode<3;++mode){for(int slot=0;slot<Tabletop::PlaySlots;++slot){
   auto& marker=play_meshes_[mode][slot];marker.crystal=crystal(base[mode]);
   marker.ring=Ring(base[mode],0,2*Pi,.057f);setup(marker.ring);
   marker.complete=Ring({.87f,1,.33f,1},.2f,2*Pi-.2f,.048f);setup(marker.complete);
  }
   auto& wave=play_wave_[mode];wave=Ring(base[mode],0,2*Pi,.025f);setup(wave);
  }
  for(size_t i=0;i<play_sparks_.size();++i){auto& spark=play_sparks_[i];spark=crystal(i%2?XrColor4f{.71f,.39f,.98f,1}:XrColor4f{1,.67f,.23f,1});}
 }
 void RenderOceanPlay(float dt){
  const bool active=PlayActive();if(!active)play_.CancelGrab();else play_.Step(dt);
  auto yaw=Yaw(PlayYaw());XrQuaternionf angle{},tilt{.49f,0,0,.871722f};XrQuaternionf_Multiply(&angle,&yaw,&tilt);
  for(int mode=0;mode<3;++mode){const bool show=active&&mode==play_.mode;
   for(int slot=0;slot<Tabletop::PlaySlots;++slot){
    auto& m=play_meshes_[mode][slot];const bool on=show&&play_.Visible(slot),done=on&&play_.Marked(slot);
    const bool socket=mode==2&&slot==1;
    m.ring->SetVisible(on);m.crystal->SetVisible(false);m.complete->SetVisible(done||(on&&socket&&play_.NearSocket()));if(!on)continue;
    const bool hot=play_.Hit(slot),hover=hover_id_==Tabletop::PlayTargetId+slot&&hot;
    const auto at=PlayWorld(play_.Local(slot));const float w=PlayScale()*play_.Radius(slot);
    const float t=play_.clock;const float orbit=1.0f+(hot?.064f*std::sin(t*5.f+slot):0.f);
    auto apply=[&](const std::shared_ptr<Mesh>& object,float scale,XrQuaternionf q,float alpha){object->SetPose({q,at});object->SetScale({scale,scale,scale});object->SetOpacity(alpha);};
    const float rim=done?.82f:hot?(hover?1.f:.87f):socket&&play_.grab>=0?.87f:.31f;
    apply(m.ring,w*orbit,angle,rim);apply(m.complete,w*1.24f,angle,1.f);
    const float core=w*(done?(mode==0?.77f:.52f):(mode==2?.71f:.58f));
    apply(m.crystal,core,Yaw(PlayYaw()+t*(mode==2?1.3f:.85f)+slot),done||hot||play_.grab>=0?.96f:.48f);
   }
   auto& wave=play_wave_[mode];const bool pulse=show&&play_.flash>0&&play_.last>=0&&play_.Visible(play_.last);wave->SetVisible(pulse);if(!pulse)continue;
   const float u=1.f-play_.flash;float r=PlayScale()*Mix(.039f,play_.won?.31f:mode==1?.26f:.13f,Ease(u));
   wave->SetPose({angle,PlayWorld(play_.Local(play_.last))});wave->SetScale({r,r,r});wave->SetOpacity(.74f*play_.flash);
  }
  // Each captured spore throws a small burst; a complete round blooms from all three points.
  const bool bloom=active&&play_.mode==0&&play_.last>=0&&play_.flash>0;
  for(size_t i=0;i<play_sparks_.size();++i){auto& obj=play_sparks_[i];obj->SetVisible(bloom);if(!bloom)continue;
   const int slot=play_.won?int(i)%3:play_.last;const float t=1.f-play_.flash;
   const float turn=float(i)*2.39996f;const float radius=(play_.won?.16f:.11f)*Ease(t);
   auto pos=Add(play_.Local(slot),{radius*std::sin(turn),(.035f+float(i%4)*.018f)*std::sin(t*Pi)+.025f*t,radius*.64f*std::cos(turn)});
   obj->SetPose({Yaw(PlayYaw()+turn+t*3),PlayWorld(pos)});float r=.012f*PlayScale()*(1.f-.69f*t);
   obj->SetScale({r,r*1.7f,r});obj->SetOpacity(.91f*play_.flash);
  }
 }
 void InitOceanExhibit(){
  auto areas=Tabletop::Backdrop::Build();
  auto mesh=[&](const Tabletop::Backdrop::Model& model){
   std::vector<MeshVertex> vertices;vertices.reserve(model.vertices.size());for(const auto& v:model.vertices)vertices.push_back({v.position,v.color});
   auto result=std::make_shared<Mesh>();result->BuildObject(vertices,model.indices);result->SetGeometryStatic(true);result->EnableWireframe(false);
   result->SetVisible(false);result->SetClickable(false);result->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(result);return result;
  };
  // Real textured scenery supplies the structures; keep the small animated accents.
  for(size_t area=0;area<areas.size();++area)exhibit_life_[area]=mesh(areas[area].life);
  const XrColor4f color[]={{.54f,.22f,.69f,1},{.10f,.66f,.80f,1},{.84f,.48f,.16f,1}};
  for(int area=0;area<3;++area)for(auto& ring:exhibit_rings_[area]){
   ring=Ring(color[area],0,2*Pi,.008f);ring->SetGeometryStatic(true);ring->SetVisible(false);ring->SetClickable(false);ring->SetRenderDepthable(false);
  }
 }
 void ServiceSceneryLoading(){
  // Main scene assets are always serviced first. Failed decorations do not block interaction.
  if(pending_||!placed_)return;
  if(scenery_pending_){
   const int slot=scenery_loading_;auto& models=scenery_models_[slot];
   try{scenery_pending_();if(!models[0]->IsValid())return;
    for(int i=1;i<Tabletop::Horizon::Copies[slot];++i){
     auto copy=std::make_shared<GltfModel>();copy->ShareGeometryFrom(*models[0],graphics_plugin_->GetPbrResources());
     copy->SetVisible(false);copy->SetClickable(false);copy->SetMovable(false);copy->SetBackdropOrder(-2);
     scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(copy);models[i]=copy;
    }
    PLOGI("Background ready: slot=%d",slot);
   }catch(const std::exception& e){scenery_failed_[slot]=true;PLOGE("Background slot=%d: %s",slot,e.what());}
   scenery_pending_=nullptr;scenery_loading_=-1;return;
  }
  int slot=-1;
  const int area=int(exhibit_.area);
  const std::array<int,5> priority=state_.IsStars()?std::array<int,5>{4,3,area,1,2}:
   state_.IsOcean()?std::array<int,5>{area,1,2,0,3}:std::array<int,5>{3,0,1,2,4};
  // Warm one place at a time after the main scene is ready. Never starve its upload.
  if(!ReadyForPhase())return;
  for(int candidate:priority){
   if(candidate<3&&!state_.IsOcean()&&state_.phase!=Phase::Entry)continue;
   if(candidate==4&&!state_.IsStars())continue;
   if(!scenery_models_[candidate][0]&&!scenery_failed_[candidate]){slot=candidate;break;}
  }
  if(slot<0)return;
  static constexpr const char* paths[]={"ocean/backdrops/hi3d-coral-reef-runtime.glb","ocean/backdrops/hi3d-trench-ridge-runtime.glb","ocean/backdrops/hi3d-sunken-beacon-runtime.glb","ocean/backdrops/hi3d-tidal-town-runtime.glb","ocean/backdrops/hi3d-stellar-court-runtime.glb"};
  auto model=std::make_shared<GltfModel>();auto path=paths[slot];
  model->SetBuilderFunction([this,path](){return Gltf::ModelBuilder(LoadGLTF(LoadFileFromAsset(path)));},true);
  model->SetVisible(false);model->SetClickable(false);model->SetMovable(false);model->SetBackdropOrder(-2);
  scenery_models_[slot][0]=model;scenery_loading_=slot;
  scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(model);
  try{scenery_pending_=model->BuildObject(graphics_plugin_->GetPbrResources());}
  catch(const std::exception& e){scenery_failed_[slot]=true;scenery_loading_=-1;PLOGE("Background slot=%d: %s",slot,e.what());}
 }
 void RenderScenery(const std::shared_ptr<GltfModel>& model,float fade,XrVector3f local,float width,float angle,XrVector4f fx){
  if(!model)return;
  model->SetVisible(placed_&&fade>.016f&&model->IsValid());if(!model->IsVisible())return;
  model->SetPose(room_scenery_.Pose(local,angle));
  model->SetScale({width,width,width});
  auto& inst=model->GetModelInstance(model->GetDefaultGLTFModelInstanceHandle());
  if(inst.Hi3dOpacity.empty()||inst.Hi3dOpacity.front()!=fade)inst.Hi3dOpacity.assign(model->GetPbrModel(model->GetDefaultGLTFModelHandle())->GetNodeCount(),fade);
  inst.Hi3dGrow={-1000,1000,2,0};inst.Hi3dFx=fx;
 }
 void RenderOceanExhibit(float dt,float ocean){
  const float presence=placed_&&ready_[1]?(retreat_.Active()?retreat_exhibit_*retreat_.Remaining():Tabletop::ExhibitPresence(state_.phase,state_.elapsed,ocean)):0;
  if(!retreat_.Active())retreat_exhibit_=presence;
  exhibit_.Step(presence>.001f?dt:0);
  const auto orientation=Yaw(PlayYaw());
  const float motion=exhibit_.clock;
  const XrVector3f life_offset[]={{.014f*std::sin(motion*.52f),.026f*std::sin(motion*.72f),0},
   {.139f*std::sin(motion*.61f)+(play_.mode==1?(.09f*play_.Count()+.18f*std::sin(motion*1.35f))*play_.flash:0.f),.027f*std::sin(motion*.88f)+(play_.mode==1&&play_.won?.11f*play_.flash:0.f),.041f*std::cos(motion*.61f)},
   {0,.013f*std::sin(motion*1.45f),0}};
  const float life_opacity[]={.71f+.23f*std::sin(motion*1.10f),.92f,.79f+.17f*std::sin(motion*2.23f)};
  for(int area=0;area<3;++area){float opacity=presence*exhibit_.weight[area];
   auto& accent=exhibit_life_[area];accent->SetVisible(opacity>.016f&&area!=2);
   if(accent->IsVisible()){
    accent->SetPose(room_scenery_.Pose(life_offset[area]));
    accent->SetScale({1,1,1});accent->SetOpacity(opacity*life_opacity[area]);
   }
  }
  bool pulse=presence>.016f&&state_.phase==Phase::Explore&&Tabletop::ExhibitIndex(exhibit_.active);
  XrVector3f source{};
  if(pulse){const int actor=Tabletop::ExhibitActor(exhibit_.active);const auto bounds=MarineBounds(actor);auto pose=models_[1]->GetPose();auto scale=models_[1]->GetScale();
   source=Add(pose.position,Rotate(pose.orientation,{bounds.cx*scale.x,bounds.cy*scale.y,bounds.cz*scale.z}));}
  const float radius[]={.18f,.43f,.23f};
  for(int area=0;area<3;++area)for(int index=0;index<2;++index){
   float wave=pulse&&area==int(exhibit_.area)?exhibit_.Pulse(index):-1;auto& ring=exhibit_rings_[area][index];
   ring->SetVisible(wave>=0);if(wave<0)continue;
   float extent=scene_size_.Scale()*Mix(.035f,radius[area],Ease(wave));
   ring->SetPose({orientation,Add(source,{0,.009f+index*.008f,0})});ring->SetScale({extent,extent,extent});
   ring->SetOpacity(.72f*Ease(wave/.12f)*(1-Ease(wave)));
  }
 }
 void RenderOceanAtmosphere(float presence,float dt,float tide){
  const bool visible=placed_&&ready_[1]&&presence>.01f;
  auto pose=models_[1]?models_[1]->GetPose():XrPosef{{0,0,0,1},{0,0,0}};
  auto scale=models_[1]?models_[1]->GetScale():XrVector3f{1,1,1};
  for(int i=0;i<16;++i){auto& mote=ocean_motes_[i];mote->SetVisible(visible);if(!visible)continue;
   float a=i*2.39996f,r=.27f+.12f*std::sin(i*1.73f),t=clock_*(.26f+.03f*(i%4));
   XrVector3f local{r*std::cos(a)+.007f*std::sin(t+i),.10f+.025f*(i%5)+.014f*std::sin(t*2+i),r*std::sin(a)};
   auto at=Add(pose.position,Rotate(pose.orientation,{local.x*scale.x,local.y*scale.y,local.z*scale.z}));
   mote->SetPose({{0,0,0,1},at});float size=scene_size_.Scale()*(i%5?.0016f:.0024f);mote->SetScale({size,size,size});mote->SetOpacity(presence*(.17f+.21f*(.5f+.5f*std::sin(t*2+i))+.12f*tide));
  }
  if(!visible)return;
  auto& inst=models_[1]->GetModelInstance(models_[1]->GetDefaultGLTFModelInstanceHandle());
  inst.Hi3dFx.z=tide;
  int target=-1;float strength=0;
  if(marine_->held>=0){target=marine_->held;strength=1.f;}
  else if(whale_aim_||(hover_id_>=250&&hover_id_<262)){target=whale_aim_?Tabletop::Marine::PrimaryWhale:hover_id_-250;strength=.58f;}
  else if(glow_target_>=0&&glow_target_<3){target=12+glow_target_;strength=std::min(1.f,std::max(glow_focus_,std::max(0.f,glow_until_-input_time_)*.55f))*.8f;}
  ocean_focus_light_.Step(target,strength,dt);
  const int shown=ocean_focus_light_.shown;inst.Hi3dLampCenter={0,0,0,0};
  if(shown>=0&&ocean_focus_light_.level>.009f){const int groups[]={1,5,6};const auto bounds=shown<12?MarineBounds(shown):OceanMeta::Groups[groups[shown-12]];
   auto at=Add(pose.position,Rotate(pose.orientation,{bounds.cx*scale.x,bounds.cy*scale.y,bounds.cz*scale.z}));
   inst.Hi3dLampCenter={at.x,at.y,at.z,ocean_focus_light_.level};inst.Hi3dLampShape={std::max(.065f,bounds.sx*scale.x*.82f),std::max(.055f,bounds.sy*scale.y*.82f),std::max(.055f,bounds.sz*scale.z*.82f),0};}
 }
 void InitStellarSky(){
  using namespace Tabletop::StellarSky;
  for(size_t i=0;i<stellar_clouds_.size();++i){
   auto mesh=Cloud(int(i));std::vector<MeshVertex> vertices;vertices.reserve(mesh.vertices.size());
   for(const auto& v:mesh.vertices)vertices.push_back({v.position,v.color});
   auto& cloud=stellar_clouds_[i];cloud=std::make_shared<Mesh>();cloud->BuildObject(vertices,mesh.indices);
   cloud->SetGeometryStatic(true);cloud->EnableWireframe(false);cloud->SetMovable(false);
   cloud->SetClickable(false);cloud->SetRenderDepthable(false);cloud->SetVisible(false);
   scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(cloud);
  }
  const std::vector<XrVector3f> jewel{{0,1,0},{.56f,0,0},{0,0,.56f},{-.56f,0,0},{0,0,-.56f},{0,-1,0}};
  const std::vector<uint32_t> facets{0,2,1,0,3,2,0,4,3,0,1,4,5,1,2,5,2,3,5,3,4,5,4,1};
  for(auto& light:stellar_lanterns_){light=MeshObject(jewel,facets,{1.f,.78f,.42f,1});light->SetClickable(false);light->SetVisible(false);}
 }
 void RenderStellarSky(float presence){
  using namespace Tabletop::StellarSky;
  const bool show=placed_&&room_scenery_.placed&&presence>.02f;
  const float fade=Ease((presence-.02f)/.98f);
  for(size_t i=0;i<stellar_clouds_.size();++i){
   auto& cloud=stellar_clouds_[i];cloud->SetVisible(show);if(!show)continue;
   const auto& bank=Banks[i];float t=clock_*(.085f+.006f*i)+i*1.49f;
   cloud->SetPose(room_scenery_.Pose(Add(bank.pos,{.107f*std::sin(t),.031f*std::sin(.86f*t),0}),bank.yaw));
   cloud->SetOpacity(fade*bank.opacity);
  }
  for(size_t i=0;i<stellar_lanterns_.size();++i){
   auto& light=stellar_lanterns_[i];light->SetVisible(show);if(!show)continue;
   float t=.36f*clock_+i*2.2f;auto pos=Add(Lanterns[i],{.028f*std::cos(t),.045f*std::sin(t),0});
   light->SetPose(room_scenery_.Pose(pos,t));float s=.014f+.003f*std::cos(t);light->SetScale({s,s,s});
   light->SetOpacity(fade*(.81f+.16f*std::sin(t)));
  }
 }
 void InitImmersiveRoom(){
  for(int world=0;world<3;++world){
   auto art=Tabletop::Horizon::Build(world);
   const Tabletop::Backdrop::Model* parts[]={&art.volume,&art.detail};
   for(int i=0;i<2;++i){const auto& part=*parts[i];std::vector<MeshVertex> geometry;geometry.reserve(part.vertices.size());
    for(const auto& item:part.vertices)geometry.push_back({item.position,item.color});
    auto& mesh=immersive_layers_[world][i];mesh=std::make_shared<Mesh>();mesh->BuildObject(geometry,part.indices);mesh->SetGeometryStatic(true);
    mesh->EnableWireframe(false);mesh->SetVisible(false);mesh->SetClickable(false);mesh->SetSolid(false);mesh->SetMovable(false);
    mesh->SetRenderDepthable(false);mesh->SetBackdropOrder(i==0?-3:-1);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(mesh);
   }
  }
 }
 void RenderImmersiveRoom(Tabletop::ScenePresence presence,Tabletop::Art::Cues cues,float dt){
  using namespace Tabletop::Horizon;using Tabletop::Art::Surface;using Tabletop::Art::Mode;
  const bool show=placed_&&room_scenery_.placed;
  const auto& head=current_frame_in_.head_pose;
  ViewCull view;
  for(int i=0;i<2;++i){const auto& eye=current_frame_in_.views[i];view.eyes[i]=ViewCull::BuildEye(eye.pose,eye.fov);}
  const auto up=Rotate(room_scenery_.room.orientation,{0,1,0});
  const bool working=desk_.mode||marine_owner_>=0||play_.grab>=0||panel_drag_hand_>=0||confirmation_open_||state_.aligned;
  const float light=state_.phase==Phase::Awakening?Tabletop::LighthouseBeam(state_.elapsed):0.f;
  auto tower=center_;XrVector3f beaconRay{};
  if(light>0&&models_[0]&&ready_[0]){
   const auto pose=models_[0]->GetPose();const auto scale=models_[0]->GetScale();const auto lamp=V069::Lighthouse;
   tower=Add(pose.position,Rotate(pose.orientation,{lamp.cx*scale.x,.165f*scale.y,lamp.cz*scale.z}));
   const float sweep=2.20f+Tau*Tabletop::LighthouseProgress(state_.elapsed);
   beaconRay=Rotate(pose.orientation,{std::cos(sweep),0,std::sin(sweep)});
  }
  horizon_grade_.Step(presence,cues,light,wide_environment_,working,dt,std::max(attention_.Progress(),panel_gaze_.Progress()));
  const float inside=1-Smooth(6.f,9.f,Horizontal(Minus(head.position,room_scenery_.room.position)));
  for(int world=0;world<3;++world){
   const float w=horizon_grade_.depth[world]*horizon_grade_.level,c=horizon_grade_.accent[world];
   for(int j=0;j<2;++j){auto& obj=immersive_layers_[world][j];
    const float b=show?inside*w*(j==0?.74f+.16f*c:.67f+.09f*std::sin(clock_*.28f+world)+.23f*c):0.f;
    obj->SetVisible(b>.016f);if(b<=.016f)continue;
    const float drift=j==0?.014f*std::sin(clock_*.085f+world):.022f*std::sin(clock_*.11f+world);
    obj->SetPose(room_scenery_.Pose({0,j==0?0.f:.085f*std::sin(clock_*.16f+world),0},drift));obj->SetOpacity(b);
   }
  }
  for(const auto& landmark:Landmarks){
   const int k=landmark.asset,world=World(k);
   auto& model=scenery_models_[k][landmark.instance];if(!model)continue;
   const auto local=Position(landmark),at=room_scenery_.Pose(local).position,d=Minus(at,head.position);
   const float bound=landmark.width*AssetRadius[k];
   const float clear=NearClearance(Horizontal(d),Horizontal(Minus(at,center_)),bound);
   const bool inView=show&&view.Keep(at,up,bound,landmark.width*AssetHeight[k]);
   const float fade=inView?landmark.alpha*horizon_grade_.depth[world]*horizon_grade_.level*scenery_fade_[k]*clear:0.f;
   const auto surface=k==3?Surface::DistantTown:k==4?Surface::DistantStars:k==2?Surface::Beacon:Surface::DistantOcean;
   const float signal=(k==2&&play_.mode==2&&play_.won)?.27f+.26f*play_.flash:0.f;
   const float roomLight=HorizonLight(world,local,clock_,horizon_grade_.accent[world]);
   const float glow=k==2?.37f+.10f*std::sin(clock_*.52f+landmark.turn)+roomLight:horizon_grade_.accent[world]+roomLight;
   const auto bearing=Minus(at,tower);
   const float townGlow=k==3?.30f*light*Smooth(.82f,.99f,DotXZ(beaconRay,bearing)/std::max(.10f,Horizontal(bearing))):0.f;
   RenderScenery(model,fade,local,landmark.width,Rad(landmark.turn),{clock_,signal+townGlow+(k==2?0.f:roomLight),glow,Mode(surface)});
  }
 }
 void RenderWorld(float dt){using Tabletop::Art::Surface;using Tabletop::Art::Mode;clock_+=dt;auto p=state_.phase;float e=state_.elapsed;auto presence=Presentation();float tp=presence.town,op=presence.ocean,sp=presence.stars;if(state_.IsStars()&&!StarsReady()){tp=1;sp=0;}const auto light=Tabletop::Art::LightPhrase(state_);
  for(int i=0;i<8;i++){auto m=desk_marks_[i];m->SetVisible(placed_&&desk_.mode);if(desk_.mode){float x=(i&2)?1:-1,z=(i&4)?1:-1;bool along=i&1;float half=.49f*scene_size_.Scale();m->SetPose({Yaw(base_yaw_+yaw_),Add(center_,Rotate(Yaw(base_yaw_+yaw_),{x*(half-(along?.047f:0)),.002f,z*(half-(along?0:.047f))}))});m->SetScale(along?XrVector3f{.094f,.003f,.006f}:XrVector3f{.006f,.003f,.094f});}}
  if(models_[0]){models_[0]->SetVisible(placed_&&ready_[0]&&tp>.002f);PutModel(models_[0],OceanMeta::Town,TownScale()*scene_size_.Scale(),tp,base_yaw_+yaw_);}
  if(models_[1]){models_[1]->SetVisible(placed_&&ready_[1]&&op>.002f);PutModel(models_[1],OceanMeta::Ocean,1.06f*scene_size_.Scale(),op,base_yaw_+yaw_-.72f);}
  // Nearby props still use the miniature scale. The panoramic room never does.
  for(size_t i=0;i<scenery_models_.size();++i){const auto& group=scenery_models_[i];
   scenery_fade_[i]=scenery_reveal_[i].Step(group[0]&&group[0]->IsValid(),dt);
  }
  RenderImmersiveRoom({tp,op,sp},light,dt);RenderStellarSky(sp*(.62f+.38f*horizon_grade_.level));RenderOceanPlay(dt);RenderOceanExhibit(dt,op);RenderOceanAtmosphere(op,dt,light.tide);
  const bool leavingOcean=state_.starsFromOcean&&p>=Phase::StellarLoading&&p<=Phase::StellarEntering;
  const float frameTarget=state_.ShowAssemblyFrame()||leavingOcean||(star_departure_&&star_departure_->starsFromOcean)||(retreat_.Active()&&retreat_.frame)?op:0;
  frame_alpha_+=(frameTarget-frame_alpha_)*(1-std::exp(-dt*6.f));
  const float frameOpacity=std::min(op,frame_alpha_);
  assembly_frame_->SetVisible(placed_&&ready_[1]&&frameOpacity>.024f);
  if(assembly_frame_->IsVisible()){assembly_frame_->SetPose(models_[1]->GetPose());assembly_frame_->SetScale(models_[1]->GetScale());assembly_frame_->SetOpacity(frameOpacity);}

  if(ready_[0]&&models_[0]){
   auto& town=*models_[0];auto& instance=town.GetModelInstance(town.GetDefaultGLTFModelInstanceHandle());
   auto scale=town.GetScale();auto pose=town.GetPose();const auto& lighthouse=V069::Lighthouse;
   auto center=Add(pose.position,Rotate(pose.orientation,{lighthouse.cx*scale.x,.165f*scale.y,lighthouse.cz*scale.z}));
   const float intensity=Tabletop::Art::LampIntensity(state_,town_lit_);
   instance.Hi3dLampCenter={center.x,center.y,center.z,intensity};
   const float sweep=Tabletop::LighthouseProgress(e);
   const bool sweeping=p==Phase::Awakening;
   instance.Hi3dLampShape={.115f*scale.x,.125f*scale.y,.115f*scale.z,sweeping?1.01f+sweep:1.f};
   instance.Hi3dFx.y=sweeping?Tabletop::LighthouseBeam(e):0;
  }
  RenderStars(sp,dt);
  for(size_t slot=0;slot<models_.size();++slot)if(ready_[slot]&&models_[slot]->IsVisible()){auto& fx=models_[slot]->GetModelInstance(models_[slot]->GetDefaultGLTFModelInstanceHandle()).Hi3dFx;fx.x=clock_;fx.w=Mode(slot>=3?Surface::Stars:slot==1?Surface::Ocean:Surface::Town);if(slot>=3)fx.z=light.starlight;}
  if(mr_live_&&!passthrough_->EnablePassthroughLayer(Tabletop::RealityLayer,true)){mr_live_=false;ClearHandoff();state_.MovedWindow();mr_failure_text_="系统现实画面提交失败";WriteMRDiagnostics("frame-enable");UpdateUI();}
  auto* res=dynamic_cast<Pbr::GLResources*>(graphics_plugin_->GetPbrResources());const auto key=Tabletop::Art::KeyColor({tp,op,sp});if(res)res->SetLight(Rotate(Yaw(base_yaw_),{-.48f,.78f,.40f}),{key[0],key[1],key[2]});graphics_plugin_->SetBackgroundColor(mr_live_?std::array<float,4>{0,0,0,0}:std::array<float,4>{.008f,.012f,.019f,1});
 }
 void OpacitySubtree(int slot,int node,float alpha){if(node<0)return;auto m=models_[slot]->GetPbrModel(models_[slot]->GetDefaultGLTFModelHandle());auto& inst=models_[slot]->GetModelInstance(models_[slot]->GetDefaultGLTFModelInstanceHandle());auto id=m->GltfNodes.at(node);if(id!=std::numeric_limits<uint16_t>::max())inst.Hi3dOpacity[id]=alpha;for(int c:children_[slot][node])OpacitySubtree(slot,c,alpha);}
 void RenderStars(float presence,float dt){const bool departing=state_.phase==Phase::StellarReturn&&star_departure_.has_value();
  const auto& visual=departing?*star_departure_:state_;auto p=visual.phase;float e=visual.elapsed,scale=.0315f*scene_size_.Scale()*(.9f+.1f*presence),sink=(1-presence)*(.31f*1.08f+.03f)*scene_size_.Scale();auto q=Yaw(base_yaw_+yaw_);auto root=Add(center_,{0,-sink,0});bool active=placed_&&StarsReady()&&presence>.002f;
  if(!active){
   for(int slot=3;slot<8;++slot)if(models_[slot])models_[slot]->SetVisible(false);
   for(auto& proxy:proxies_)proxy->SetVisible(false);
   for(auto& star:stars_)star->SetVisible(false);
   return;
  }
  if(models_[3]){models_[3]->SetVisible(active);if(ready_[3]){float k=p==Phase::StellarFinale?1:p==Phase::StellarKeepsake?Ease(e/7):0;models_[3]->SetPose({q,Add(root,{0,.9f*k*scale,0})});float s=scale*(1-.5f*k);models_[3]->SetScale({s,s,s});auto& inst=models_[3]->GetModelInstance(models_[3]->GetDefaultGLTFModelInstanceHandle());inst.Hi3dGrow={center_.y-.0035f*scene_size_.Scale(),center_.y+3,2,0};}}
  for(int i=0;i<4;++i){auto m=models_[4+i];float angle=SeatAngle(i);auto seat=Add(root,Rotate(q,Mul({V069::Seats[i][0],V069::Seats[i][1],V069::Seats[i][2]},scale)));
   proxies_[i]->SetVisible(false);proxies_[i]->SetPose({q,Add(root,Rotate(q,Mul({std::sin(angle)*4.7f,1.35f,-std::cos(angle)*4.7f},scale)))});proxies_[i]->SetScale({.01953f*scene_size_.Scale(),.01953f*scene_size_.Scale(),.01953f*scene_size_.Scale()});
   if(!m)continue;m->SetVisible(active);if(!ready_[4+i])continue;
   m->SetScale({scale,scale,scale});
   if(departing){m->SetPose({Yaw(base_yaw_+yaw_-angle),seat});continue;}
   float t=state_.starTime[i];bool triggered=state_.starsTriggered&(1u<<i);
   if(triggered&&!response_viewer_valid_[i]&&Tabletop::Finite(current_frame_in_.head_pose.position)){
    response_viewer_[i]=current_frame_in_.head_pose.position;response_viewer_valid_[i]=true;
   }
   const float restingYaw=base_yaw_+yaw_-angle;
   const auto viewer=response_viewer_[i];
   const float facingYaw=triggered&&response_viewer_valid_[i]
    ?Tabletop::StarFacingYaw(restingYaw,viewer.x-seat.x,viewer.z-seat.z,Ease(t/1.15f)*(1-Ease((t-(Tabletop::StarSeconds[i]-1.6f))/1.6f))):restingYaw;
   m->SetPose({Yaw(restingYaw),seat});auto& a=*animations_[4+i];a.current=a.bind;
   const bool responding=triggered&&!(state_.starsFinished&(1u<<i));
   const float duration=Tabletop::StarSeconds[i], u=std::clamp(t/duration,0.f,1.f);
   const float blend=responding?Ease(t/.5f)*(1-Ease((t-(duration-1.4f))/1.4f)):0;
   if(blend>0)for(const auto& clip:a.clips)if(clip.name=="Response")a.Apply(clip,std::min(t,clip.duration),blend);
   const float life=clock_+i*1.93f, wave=std::sin(life*1.7f), gesture=blend*std::sin(u*Pi);
   auto& inspect=stellar_inspect_[i];const float k=1-std::exp(-dt*(stellar_held_==i?9.f:4.f));
   inspect.motion+=((stellar_held_==i?1.f:0.f)-inspect.motion)*(1-std::exp(-dt*7.f));
   const float handMotion=inspect.motion;
   for(size_t n=0;n<names_[4+i].size();++n){const auto& name=names_[4+i][n];if(a.matrix[n])continue;auto& joint=a.current[n];
    if(name=="Deity"){auto turn=Yaw(facingYaw-restingYaw);XrQuaternionf base{joint.q[0],joint.q[1],joint.q[2],joint.q[3]},out{};XrQuaternionf_Multiply(&out,&turn,&base);joint.q={out.x,out.y,out.z,out.w};}
    else if(name=="Deity_Root")Tabletop::BendJoint(joint,.012f*wave+.038f*gesture,.013f*std::sin(life*1.03f));
    else if(name=="Deity_Head")Tabletop::BendJoint(joint,.036f*wave+.092f*gesture,.039f*std::sin(life*.9f));
    else if(name=="Deity_Sleeve_L"||name=="Deity_Sleeve_R"){float side=name.back()=='L'?-1.f:1.f;Tabletop::BendJoint(joint,.028f*std::sin(life*2+side),side*(.042f*std::sin(life*1.7f-.65f)+.14f*gesture));}
    else Tabletop::StellarCompanionJoint(joint,name,i,life,gesture,handMotion,t);
   }
   auto headBox=ViewerFor(4+i);if(dt>0&&headBox&&(stellar_held_==i||(!inspect.placed&&!inspect.trail.points.empty()))){
    using namespace Tabletop::Contact;Motion oldMotion{{inspect.offset.x,inspect.offset.y,inspect.offset.z},inspect.turn};
    auto position=Add(inspect.offset,Mul(Sub(inspect.target,inspect.offset),k));
    if(i==3)position.y=std::max(position.y,Tabletop::PigBeamFloor(position.x,position.z)-StellarAnimalHome(i).cy);
    Motion next=stellar_held_==i?Motion{{position.x,position.y,position.z},Tabletop::Interpolate(inspect.turn,inspect.targetTurn,k,true)}:inspect.trail.Next(oldMotion,dt,12.f);
    bool blocked=false;auto accepted=Resolve(Shape(StellarAnimalHome(i)),oldMotion,next,[&](auto emit){StarObstacles(i,emit);emit(*headBox);},blocked,[&](Motion mark){if(stellar_held_==i)inspect.trail.Record(oldMotion,mark,.07f);});
    if(stellar_held_==i&&blocked)++carry_limited_;
    if(stellar_held_!=i&&Tabletop::Contact::Length(accepted.offset)<.00011f&&Arc(accepted.turn,{0,0,0,1})<.002f){accepted={};inspect.trail.points.clear();}
    inspect.offset={accepted.offset[0],accepted.offset[1],accepted.offset[2]};inspect.turn=accepted.turn;
    if(inspect.stalled.Step(stellar_held_!=i&&blocked,oldMotion,accepted,dt,.001f)){inspect.placed=true;inspect.target=inspect.offset;inspect.targetTurn=inspect.turn;PLOGI("Star return blocked actor=%d",i);message_="归位路线有物体，请移开后再试。";UpdateUI();}
   }
   for(size_t n=0;n<names_[4+i].size();++n)if(names_[4+i][n]=="Companion"&&!a.matrix[n]){
    auto& node=a.current[n];const auto b=StellarAnimalHome(i);const auto w=inspect.turn;
    XrQuaternionf q{w[0],w[1],w[2],w[3]},old{node.q[0],node.q[1],node.q[2],node.q[3]},out{};
    XrVector3f pivot{b.cx-a.bind[n].p[0],b.cy-a.bind[n].p[1],b.cz-a.bind[n].p[2]};
    auto offset=Add(inspect.offset,Sub(pivot,Rotate(q,pivot)));node.p[0]+=offset.x;node.p[1]+=offset.y;node.p[2]+=offset.z;
    XrQuaternionf_Multiply(&out,&q,&old);node.q={out.x,out.y,out.z,out.w};break;
   }
   a.Flush(*m);auto& inst=m->GetModelInstance(m->GetDefaultGLTFModelInstanceHandle());inst.Hi3dGrow={center_.y-.0035f*scene_size_.Scale(),center_.y+3,2,0};
   const auto companion=Tabletop::ModelBoundsCenter(m->GetPose(),m->GetScale(),StellarAnimalBounds(i));
   inst.Hi3dLampCenter={companion.x,companion.y,companion.z,std::max(.60f*inspect.motion,.27f*blend)};
   inst.Hi3dLampShape={.093f*scene_size_.Scale(),.086f*scene_size_.Scale(),.093f*scene_size_.Scale(),0};
  }
  bool converge=p>=Phase::StellarConverge&&p<=Phase::StellarFinale;
  for(int i=0;i<28;++i){float a=i/28.f*2*Pi,u=converge?(p==Phase::StellarConverge?Ease((e-i*.035f)/5):1):0;XrVector3f home{std::sin(a)*6,5.8f+std::sin(a*3)*.4f,std::cos(a)*6},target{std::sin(float(i))*1.3f,3.6f+std::cos(float(i))*.9f,-2.4f};auto point=Add(Mul(home,1-u),Mul(target,u));stars_[i]->SetVisible(active);stars_[i]->SetPose({q,Add(root,Rotate(q,Mul(point,scale)))});float s=.15f*scale*(.8f+.2f*std::sin(clock_*1.8f+i));stars_[i]->SetScale({s,s,s});stars_[i]->SetOpacity(presence); }
 }
 std::shared_ptr<Mesh> MeshObject(const std::vector<XrVector3f>& v,const std::vector<uint32_t>& i,XrColor4f color){auto m=std::make_shared<Mesh>();m->BuildObject(v,i,color);m->SetGeometryStatic(true);m->EnableWireframe(false);m->SetMovable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(m);return m;}
 std::shared_ptr<Mesh> Box(XrColor4f c){return MeshObject({std::begin(CUBE_POS_VERTICES),std::end(CUBE_POS_VERTICES)},{std::begin(CUBE_INDICES),std::end(CUBE_INDICES)},c);}
 std::shared_ptr<Mesh> Sphere(XrColor4f color){std::vector<XrVector3f> v;std::vector<uint32_t> ids;constexpr int n=16,m=10;for(int y=0;y<=m;++y)for(int x=0;x<=n;++x){float a=2*Pi*x/n,b=Pi*y/m;v.push_back({std::sin(b)*std::cos(a),std::cos(b),std::sin(b)*std::sin(a)});}for(int y=0;y<m;++y)for(int x=0;x<n;++x){uint32_t a=y*(n+1)+x,b=a+n+1;ids.insert(ids.end(),{a,a+1,b,a+1,b+1,b});}return MeshObject(v,ids,color);}
 std::shared_ptr<Mesh> Cylinder(XrColor4f c){std::vector<XrVector3f> v;std::vector<uint32_t> in;constexpr int n=128;for(int k=0;k<n;++k){float a=2*Pi*k/n;v.push_back({std::cos(a),0,std::sin(a)});v.push_back({std::cos(a),-1,std::sin(a)});}v.push_back({0,0,0});v.push_back({0,-1,0});for(int k=0;k<n;++k){uint32_t a=2*k,b=2*((k+1)%n);in.insert(in.end(),{256,b,a,a,b,b+1,a,b+1,a+1,257,a+1,b+1});}return MeshObject(v,in,c);}
 std::shared_ptr<Mesh> Ring(XrColor4f c,float start,float end,float thickness=.003f){std::vector<XrVector3f> v;std::vector<uint32_t> in;constexpr int n=128,sides=6;for(int i=0;i<=n;++i)for(int j=0;j<sides;++j){float a=Mix(start,end,i/float(n)),b=2*Pi*j/sides;v.push_back({(1+thickness*std::cos(b))*std::cos(a),thickness*std::sin(b),(1+thickness*std::cos(b))*std::sin(a)});}for(int i=0;i<n;++i)for(int j=0;j<sides;++j){uint32_t a=i*sides+j,b=(i+1)*sides+j,d=i*sides+(j+1)%sides,c0=(i+1)*sides+(j+1)%sides;in.insert(in.end(),{a,c0,b,a,d,c0});}return MeshObject(v,in,c);}
 void InitHands(){if(!IsExtensionEnabled(XR_EXT_HAND_TRACKING_EXTENSION_NAME))return;
  xrGetInstanceProcAddr(GetXrInstance(),"xrCreateHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&create_hand_));xrGetInstanceProcAddr(GetXrInstance(),"xrLocateHandJointsEXT",reinterpret_cast<PFN_xrVoidFunction*>(&locate_hand_));xrGetInstanceProcAddr(GetXrInstance(),"xrDestroyHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&destroy_hand_));if(!create_hand_||!locate_hand_||!destroy_hand_)return;
  for(int i=0;i<2;++i){if(hand_trackers_[i])continue;XrHandTrackerCreateInfoEXT ci{XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};ci.hand=i?XR_HAND_RIGHT_EXT:XR_HAND_LEFT_EXT;ci.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;if(XR_FAILED(create_hand_(GetXrSession(),&ci,&hand_trackers_[i])))hand_trackers_[i]=XR_NULL_HANDLE;}
 }
 bool LocateHand(int i,XrVector3f& tip,XrVector3f& direction,bool& press,bool& held,float dt,XrQuaternionf* wrist=nullptr,bool* wristValid=nullptr){
  press=held=false;if(!hand_trackers_[i]||!locate_hand_)return false;
  std::array<XrHandJointLocationEXT,XR_HAND_JOINT_COUNT_EXT> joints{};XrHandJointsLocateInfoEXT li{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};li.baseSpace=app_space_;li.time=current_frame_in_.predicted_display_time;
  XrHandJointLocationsEXT out{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};out.jointCount=joints.size();out.jointLocations=joints.data();bool ok=XR_SUCCEEDED(locate_hand_(hand_trackers_[i],&li,&out))&&out.isActive;
  for(int joint:{XR_HAND_JOINT_INDEX_TIP_EXT,XR_HAND_JOINT_THUMB_TIP_EXT})ok=ok&&(joints[joint].locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)&&Tabletop::Finite(joints[joint].pose.position);
  if(panel_drag_hand_==i||desk_.mode||state_.IsHandoff()||MarineAvailable()||state_.phase==Phase::StellarExplore){for(int n:{XR_HAND_JOINT_INDEX_TIP_EXT,XR_HAND_JOINT_THUMB_TIP_EXT})ok=ok&&(joints[n].locationFlags&XR_SPACE_LOCATION_POSITION_TRACKED_BIT);}
  if(i==0){bool open=ok&&panel_drag_hand_<0&&marine_owner_<0&&!grabbed_[0]&&!grabbed_[1]&&!desk_.mode&&!confirmation_open_&&guide_<0&&!pinch_[0].down;auto wrist=joints[XR_HAND_JOINT_WRIST_EXT];open=open&&(wrist.locationFlags&XR_SPACE_LOCATION_POSITION_TRACKED_BIT);for(int j:{XR_HAND_JOINT_INDEX_TIP_EXT,XR_HAND_JOINT_MIDDLE_TIP_EXT,XR_HAND_JOINT_RING_TIP_EXT,XR_HAND_JOINT_LITTLE_TIP_EXT}){auto v=joints[j];open=open&&(v.locationFlags&XR_SPACE_LOCATION_POSITION_TRACKED_BIT)&&Length(Sub(v.pose.position,wrist.pose.position))>.115f;}auto palm=Sub(joints[XR_HAND_JOINT_PALM_EXT].pose.position,current_frame_in_.head_pose.position);open=open&&Length(palm)>.18f&&Length(palm)<.65f&&Dot(Tabletop::NormalizeRay(palm),Rotate(current_frame_in_.head_pose.orientation,{0,0,-1}))>.976f;if(!open){palm_clock_=0;if(guide_<0)palm_latched_=false;}else if(!palm_latched_&&(palm_clock_+=dt)>=1.2f){palm_latched_=true;DockInFront();Feedback();}}
  if(!ok){pinch_[i].Update(false,0,0,dt);hand_rays_[i].Reset();return false;}
  if(wrist&&wristValid){const auto& j=joints[XR_HAND_JOINT_WRIST_EXT];*wristValid=(j.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)!=0;*wrist=j.pose.orientation;}
  auto index=joints[XR_HAND_JOINT_INDEX_TIP_EXT].pose.position,thumb=joints[XR_HAND_JOINT_THUMB_TIP_EXT].pose.position;tip=Mul(Add(index,thumb),.5f);
  // Shoulder-to-pinch aiming survives the index finger curling during a pinch.
  auto shoulder=Add(current_frame_in_.head_pose.position,Rotate(Yaw(base_yaw_),{i?.18f:-.18f,-.20f,0}));direction=Tabletop::NormalizeRay(Sub(tip,shoulder));
  hand_rays_[i].Update(true,tip,direction,dt);direction=hand_rays_[i].direction;tip=hand_rays_[i].origin;
  float width=0;auto& l=joints[XR_HAND_JOINT_INDEX_PROXIMAL_EXT];auto& r=joints[XR_HAND_JOINT_LITTLE_PROXIMAL_EXT];
  if((l.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)&&(r.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT))width=Length(Sub(l.pose.position,r.pose.position));
  press=pinch_[i].Update(true,Length(Sub(index,thumb)),width,dt);held=pinch_[i].down;return true;
 }
 void ClearPanelIntent(){panel_gaze_.ClearAim();for(auto& motion:takeover_motion_)motion={};}
 void ReleaseGrabs(){for(int i=0;i<2;++i){gaze_tap_[i].Clear();grabbed_[i]=false;last_grip_[i]=false;drag_intent_[i]={};controller_clutch_[i].Reset();}if(marine_owner_>=0)FinishMarine(true,false);panel_drag_hand_=-1;dual_=false;}
 void ApplyPair(std::array<XrVector3f,2> desired){
  const auto pair=Tabletop::PairDelta(grab_pos_,desired);
  yaw_+=pair.rotation;if(std::abs(pair.vertical)>.0001f)SetElevation(view_elevation_-pair.vertical);
  grab_pos_=desired;
 }
 void Manipulate(int i,bool held,XrVector3f p){
  if(SceneModal()||IsHandoff()||state_.paused){ReleaseGrabs();spin_=0;return;}
  if(!held){if(grabbed_[i])Persist();spin_=0;grabbed_[i]=false;return;}
  spin_=0;if(!grabbed_[i]){if(Length(Sub(p,center_))>1.8f)return;grabbed_[i]=true;grab_pos_[i]=p;last_move_[i]=input_time_;grab_speed_[i]=0;audio_.Play(7,.3f);return;}
  if(grabbed_[1-i]){auto after=grab_pos_;after[i]=p;ApplyPair(after);grab_speed_[i]=0;}
  else{auto d=Sub(p,grab_pos_[i]);if(Length(d)<.0015f)return;
   yaw_+=std::clamp(Dot(d,Rotate(Yaw(Heading(current_frame_in_.head_pose.orientation)),{1,0,0}))*5.0f,-.14f,.14f);
  }
  grab_pos_[i]=p;last_move_[i]=input_time_;
 }
 void RectHit(Hit& hit,XrVector3f o,XrVector3f d,XrPosef pose,XrVector3f scale,int id,Event e){auto inv=Inverse(pose.orientation);auto lp=Rotate(inv,Sub(o,pose.position)),ld=Rotate(inv,d);if(std::abs(ld.z)<.0001f)return;float t=-lp.z/ld.z;if(t<=0||t>=hit.distance)return;auto p=Add(lp,Mul(ld,t));if(std::abs(p.x)<=scale.x*.5f&&std::abs(p.y)<=scale.y*.5f)hit={id,t,pose.position,e};}
 void SphereHit(Hit& hit,XrVector3f o,XrVector3f d,XrVector3f c,float radius,int id,Event event){float dist=hit.distance;XrVector3f point{};if(Tabletop::SphereSurfaceHit(o,d,c,radius,dist,point))hit={id,dist,point,event};}
 static constexpr int PanelGripId=90;
 Hit PanelRay(XrVector3f o,XrVector3f d,float tolerance=.010f,int only=-1)const{
  Hit hit;if(!panel_visible_||(!FullTools()&&Dot(d,Rotate(panel_pose_.orientation,{0,0,1}))>=-.0001f))return hit;float best=INFINITY;
  auto test=[&](int id,Tabletop::UiRect r,Event e){if(only>=0&&only!=id)return;
   float distance=2.8f;XrVector3f point{};if(!Tabletop::UiTargetHit(o,d,r,panel_pose_,tolerance,distance,point))return;
   const float edge=Tabletop::PanelEdge(r,point,panel_pose_);if(edge>=best)return;
   best=edge;hit={id,distance,Tabletop::UiTargetCenter(r,panel_pose_),e};};
  for(size_t i=0;i<buttons_.size();++i){const auto& b=buttons_[i];if(b.visible)test(int(i),{b.x,b.y,b.w,b.h},b.e);}
  test(PanelGripId,PanelHandle(),{Act::Tools});return hit;
 }
 Hit Ray(XrVector3f o,XrVector3f d,int only=-1,float tolerance=0){Hit hit;
  hovered_crab_=false;if(state_.paused||SceneModal()||!ReadyForPhase())return hit;
  auto p=state_.phase;
  if(p==Phase::StellarExplore&&(only<0||(only>=262&&only<266))){for(int i=0;i<4;++i)if(stellar_inspect_[i].placed&&(only<0||only==262+i)){
   auto m=models_[4+i];float distance=hit.distance;XrVector3f point{};
   if(m&&m->IsVisible()&&Tabletop::AnimalBoundsRay(o,d,m->GetPose(),m->GetScale(),StellarAnimalBounds(i),AnimalTurn(i+12),tolerance+.004f,distance))hit={262+i,distance,Add(o,Mul(d,distance)),{Act::OceanRecall,12+i}};}
  }
  if(MarineAvailable()&&(only<0||(only>=250&&only<262))){auto m=models_[1];
   for(int i=0;i<12;++i)if(marine_->IsPlaced(i)&&(only<0||only==250+i)){float distance=hit.distance;XrVector3f point{};
    if(Tabletop::AnimalBoundsRay(o,d,m->GetPose(),m->GetScale(),MarineBounds(i),AnimalTurn(i),tolerance+.004f,distance))hit={250+i,distance,Add(o,Mul(d,distance)),{Act::OceanRecall,i}};}
  }
  if(!retreat_.Active()&&(Tabletop::LighthouseActive(p)||p==Phase::StellarEntry)&&ready_[0]&&(only<0||only==100)){
   float distance=hit.distance;XrVector3f point{};
   if(Tabletop::ModelBoundsTargetHit(o,d,models_[0]->GetPose(),models_[0]->GetScale(),Tabletop::LighthouseBody(),tolerance,distance,point))hit={100,distance,point,{p==Phase::StellarEntry?Act::StarsEnter:Tabletop::LighthouseAction(p)}};
  }
  if(p==Phase::Explore&&ready_[1]&&(only<0||only>=Tabletop::ExhibitId)){
   for(int index=0;index<Tabletop::ExhibitCount;++index){
    int id=Tabletop::ExhibitId+index;if(only>=0&&id!=only)continue;const auto& target=Tabletop::ExhibitTargets[index];
    const int actor=Tabletop::ExhibitActor(index);if(marine_->held==actor||marine_->IsPlaced(actor)||marine_->returnStage[actor])continue;
    if(play_.Running()&&!play_.won&&target.action==Act::OceanDiscover&&play_.mode==int(target.area))continue;
    float dist=hit.distance;XrVector3f point{};
    if(Tabletop::ModelBoundsTargetHit(o,d,models_[1]->GetPose(),models_[1]->GetScale(),target.bounds,tolerance+.006f,dist,point))hit={id,dist,point,{target.action,index}};
   }
  }
  if(p==Phase::Explore&&ready_[1]&&(only<0||only>=300)&&(hit.id<0||(hit.id>=250&&hit.id<262))){const int groups[]={1,5,6};for(int i=0;i<3;++i){int id=300+i;if(only>=0&&only!=id)continue;float dist=hit.distance;XrVector3f point{};
   if(Tabletop::ModelBoundsTargetHit(o,d,models_[1]->GetPose(),models_[1]->GetScale(),OceanMeta::Groups[groups[i]],tolerance,dist,point))hit={id,dist,point,{Act::OceanGlow,i}};}}
  if(PlayActive())for(int slot=0;slot<Tabletop::PlaySlots;++slot){int id=Tabletop::PlayTargetId+slot;
   if(play_.Hit(slot)&&(only<0||only==id))SphereHit(hit,o,d,PlayWorld(play_.Local(slot)),play_.Radius(slot)*PlayScale()+tolerance,id,{Act::OceanPlay,slot});
  }
  if(p==Phase::Reality&&!state_.aligned&&state_.assembled&&models_[1]->IsVisible()&&(only<0||only==150)){
   float dist=hit.distance;XrVector3f point{};if(Tabletop::ModelBoundsTargetHit(o,d,models_[1]->GetPose(),models_[1]->GetScale(),OceanMeta::Ocean,tolerance,dist,point))hit={150,dist,point,{mr_live_?Act::Align:Act::RealityRetry,SceneDirect}};
  }
  if(PickupAllowed()&&ready_[2]&&models_[2]->IsVisible()&&(only<0||only==151))SphereHit(hit,o,d,PickupKeyPosition(),.069f*scene_size_.Scale()+tolerance,151,{Act::Take,SceneDirect});
  if(p==Phase::StellarExplore){for(int i=0;i<4;++i){auto m=models_[4+i];const int id=Tabletop::StarFocusId+i;
   if(!m||!m->IsVisible()||!state_.CanCallStar(i)||(only>=0&&only!=id))continue;
   float distance=hit.distance;XrVector3f point{};auto pose=m->GetPose();auto scale=m->GetScale();
   if(Tabletop::StarFigureHit(i,o,d,pose,scale,tolerance,distance,point))hit={id,distance,point,{Act::StarCall,i}};
   if(stellar_held_!=i&&!stellar_inspect_[i].placed&&Tabletop::AnimalBoundsRay(o,d,pose,scale,StellarAnimalBounds(i),AnimalTurn(12+i),.012f+tolerance,distance))
    hit={id,distance,Add(o,Mul(d,distance)),{Act::StarCall,i}};
  }}

  return hit;
 }
 bool TrackedController(int i,XrPosef& pose){
  if(!current_frame_in_.controller_actives[i])return false;
  auto input=GetInputState();XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
  const auto needed=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
  if(XR_FAILED(xrLocateSpace(input.controller_aim_spaces[i],app_space_,current_frame_in_.predicted_display_time,&loc))||(loc.locationFlags&needed)!=needed||!Tabletop::Finite(loc.pose.position))return false;
  pose=loc.pose;return true;
 }
 void ConfigureAudioFocus(bool active){
  JNIEnv* env=nullptr;auto* vm=android_app_->activity->vm;bool attached=false;
  if(vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK){if(vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return;attached=true;}
  jobject activity=android_app_->activity->clazz;jclass cls=env->GetObjectClass(activity);jobject manager=nullptr;jclass managerClass=nullptr;
  auto volume=env->GetMethodID(cls,"setVolumeControlStream","(I)V");if(volume&&!env->ExceptionCheck())env->CallVoidMethod(activity,volume,3);
  auto service=env->GetMethodID(cls,"getSystemService","(Ljava/lang/String;)Ljava/lang/Object;");
  if(service&&!env->ExceptionCheck()){jstring name=env->NewStringUTF("audio");manager=env->CallObjectMethod(activity,service,name);env->DeleteLocalRef(name);}
  if(manager&&!env->ExceptionCheck()){managerClass=env->GetObjectClass(manager);auto method=env->GetMethodID(managerClass,active?"requestAudioFocus":"abandonAudioFocus",active?"(Landroid/media/AudioManager$OnAudioFocusChangeListener;II)I":"(Landroid/media/AudioManager$OnAudioFocusChangeListener;)I");
   if(method&&!env->ExceptionCheck()){if(active)env->CallIntMethod(manager,method,nullptr,3,1);else env->CallIntMethod(manager,method,nullptr);}
  }
  if(env->ExceptionCheck()){env->ExceptionClear();PLOGW("System audio focus unavailable; using normal game output.");}
  if(managerClass)env->DeleteLocalRef(managerClass);if(manager)env->DeleteLocalRef(manager);env->DeleteLocalRef(cls);if(attached)vm->DetachCurrentThread();
 }
 void RequestTrackingPermissions(){
  std::vector<const char*> requested;
  if(eye_tracking_supported_)requested.push_back("com.picovr.permission.EYE_TRACKING");
  if(IsExtensionEnabled(XR_EXT_HAND_TRACKING_EXTENSION_NAME))requested.push_back("com.picovr.permission.HAND_TRACKING");
  if(requested.empty())return;
  JNIEnv* env=nullptr;auto* vm=android_app_->activity->vm;bool attached=false;
  if(vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK){if(vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return;attached=true;}
  jobject activity=android_app_->activity->clazz;jclass cls=env->GetObjectClass(activity);
  jmethodID check=env->GetMethodID(cls,"checkSelfPermission","(Ljava/lang/String;)I");
  jmethodID request=env->GetMethodID(cls,"requestPermissions","([Ljava/lang/String;I)V");
  if(!env->ExceptionCheck()&&check&&request){std::vector<std::string> missing;
   for(auto name:requested){jstring permission=env->NewStringUTF(name);jint status=env->CallIntMethod(activity,check,permission);if(!env->ExceptionCheck()&&status!=0)missing.emplace_back(name);env->DeleteLocalRef(permission);if(env->ExceptionCheck())break;}
   if(!env->ExceptionCheck()&&!missing.empty()){jclass str=env->FindClass("java/lang/String");jobjectArray a=env->NewObjectArray(missing.size(),str,nullptr);
    for(size_t i=0;i<missing.size();++i){auto permission=env->NewStringUTF(missing[i].c_str());env->SetObjectArrayElement(a,i,permission);env->DeleteLocalRef(permission);}
    env->CallVoidMethod(activity,request,a,6905);env->DeleteLocalRef(a);env->DeleteLocalRef(str);
   }
  }
  if(env->ExceptionCheck()){env->ExceptionClear();PLOGW("Tracking permission request unavailable; use system app permissions.");}
  env->DeleteLocalRef(cls);if(attached)vm->DetachCurrentThread();
 }
 bool LocateGaze(XrPosef& pose){
  auto in=GetInputState();if(!eye_tracking_supported_||!in.gaze_active||!in.gaze_action_space)return false;
  XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
  constexpr auto flags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
  if(XR_FAILED(xrLocateSpace(in.gaze_action_space,app_space_,current_frame_in_.predicted_display_time,&loc))||(loc.locationFlags&flags)!=flags)return false;
  pose=loc.pose;if(!(loc.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT))pose.position=current_frame_in_.head_pose.position;
  auto q=pose.orientation;float norm=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
  if(!Tabletop::Finite(pose.position)||!std::isfinite(norm)||norm<.5f||norm>1.5f)return false;
  float n=std::sqrt(norm);pose.orientation={q.x/n,q.y/n,q.z/n,q.w/n};return true;
 }
 uint8_t InteractionOwners()const{
  using I=Tabletop::InteractionOwnership;
  return I::Bit(panel_drag_hand_)|I::Bit(marine_owner_)|I::Bit(play_.grab)|I::Bit(desk_.owner)|
    (grabbed_[0]?I::Bit(grab_hand_[0]?0:2):0)|(grabbed_[1]?I::Bit(grab_hand_[1]?1:3):0);
 }
 void YieldInteraction(int incoming=-1){
  const uint8_t owners=InteractionOwners();if(!owners)return;
  ownership_.Transfer(owners,incoming);
  if(grabbed_[0]||grabbed_[1])Persist();
  if(panel_drag_hand_>=0){panel_drag_hand_=-1;panel_layout_.placed=true;}
  if(desk_.owner>=0){center_=desk_.origin;desk_.Begin(center_);}
  play_.CancelGrab();
  const auto incomingClutch=incoming>=2?controller_clutch_[incoming-2]:Tabletop::GripClutch{};
  ReleaseGrabs();
  if(incoming>=2){controller_clutch_[incoming-2]=incomingClutch;last_grip_[incoming-2]=incomingClutch.held;}
  spin_=0;
  for(auto& h:scene_hold_)h.Clear();ClearPanelIntent();attention_.Block();
 }
 void Input(float dt){
  int fixationHit=-1,source=-1;XrVector3f fixationRay{};
  bool activated=false,headValid=false,sampleValid=false;
  auto activate=[&](Event e){if(activated)return;
   if(sampleValid&&fixationHit>=0)shared_fixation_.Commit(fixationHit,source,fixationRay,head_ray_.direction,headValid);
   panel_gaze_.ClearAim();YieldInteraction();PLOGI("Interaction action=%d index=%d phase=%d",int(e.act),e.index,int(state_.phase));Queue(e.act,e.index);activated=true;attention_.Block();};
  uint32_t pressed=current_frame_in_.all_buttons_bitmask&~last_buttons_;last_buttons_=current_frame_in_.all_buttons_bitmask;
  int forward=Tabletop::SceneForward(state_,confirmation_open_,guide_>=0||view_menu_||scene_menu_,RecoverySlot()>=0,mr_live_);
  if(pressed&(XrFrameIn::kButtonB|XrFrameIn::kButtonBackLeft|XrFrameIn::kButtonBackRight)){
   if(InteractionOwners()){YieldInteraction();return;}
   activate({BackAction()});
  }else if((pressed&XrFrameIn::kButtonA)&&forward>=0&&!desk_.mode)activate({Act(forward)});
  if((pressed&XrFrameIn::kButtonMenu)&&!activated&&!InteractionOwners()){DockInFront();Feedback();return;}
  if(activated)return;
  XrPosef look=current_frame_in_.head_pose;bool eye=LocateGaze(look);
  eye_ray_.Update(eye,look.position,Rotate(look.orientation,{0,0,-1}),dt);
  headValid=(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)&&(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_POSITION_VALID_BIT);
  head_ray_.Update(headValid,current_frame_in_.head_pose.position,Rotate(current_frame_in_.head_pose.orientation,{0,0,-1}),dt);
  source=(eye||eye_ray_.RetainSource())?1:0;auto& ray=source==1?eye_ray_:head_ray_;
  sampleValid=headValid&&(source==0||eye);fixationRay=ray.direction;

  if(source!=gaze_source_){gaze_source_=source;UpdateUI();}
  struct HandSample{XrVector3f tip{},dir{};XrQuaternionf wrist{0,0,0,1};bool wristValid=false,press=false,held=false,valid=false;};
  HandSample hands[2];bool handTracked[2]{},manipulating=false;bool placing=desk_.mode;
  for(int i=0;i<2;++i){auto& h=hands[i];h.valid=LocateHand(i,h.tip,h.dir,h.press,h.held,dt,&h.wrist,&h.wristValid);handTracked[i]=h.valid;
   if(!ownership_.Accept(i,h.valid,h.held))h.press=h.held=false;}
  struct PadSample{XrPosef pose{};bool valid=false,gripValid=false,down=false,press=false,grip=false,freshGrip=false;};PadSample pads[2];
  for(int i=0;i<2;++i){auto& p=pads[i];p.valid=TrackedController(i,p.pose);
   p.down=trigger_clutch_[i].Update(p.valid,p.valid?current_frame_in_.controller_trigger_value[i]:0);
   p.press=p.down&&!last_trigger_[i];last_trigger_[i]=p.down;
   const float grip=p.valid?current_frame_in_.controller_grip_value[i]:0;
   const bool gripAvailable=ownership_.Accept(i+2,p.valid,grip>=.35f);
   p.gripValid=p.valid&&gripAvailable&&std::isfinite(grip);
   const bool carrying=panel_drag_hand_==i+2||marine_owner_==i+2;
   p.grip=controller_clutch_[i].Update(p.gripValid,grip,carrying);
   p.freshGrip=!carrying&&p.grip&&!last_grip_[i];last_grip_[i]=p.grip;
  }
  auto isButton=[&](Hit hit){return hit.id>=0&&hit.id<int(buttons_.size());};
  panel_->SetInstrumentAim();
  const float panelDistance=UiSafe::Distance(ray.origin,panel_pose_.position);
  Hit panelLook=sampleValid?PanelRay(ray.origin,ray.direction,Tabletop::AimTolerance(panelDistance,false)):Hit{};
  if(sampleValid&&panel_gaze_.target>=0&&panel_gaze_.source==source){
   const auto exact=PanelRay(ray.origin,ray.direction,0);
   if(!isButton(exact)){
    const auto retained=PanelRay(ray.origin,ray.direction,Tabletop::AimTolerance(panelDistance,true),panel_gaze_.target);
    if(isButton(retained))panelLook=retained;
   }
  }
  Hit gaze=sampleValid?Ray(ray.origin,ray.direction):Hit{};
  if(panelLook.id>=0&&gaze.id>=0){if(Tabletop::Instrument::PreferScene(false,false,gaze.distance,panelLook.distance))panelLook={};else gaze={};}
  if(sampleValid&&panelLook.id<0&&gaze.id<0&&attention_.target>=0){
   const bool recall=attention_.target>=250&&attention_.target<266;
   gaze=Ray(ray.origin,ray.direction,attention_.target,recall?.018f:.008f);
  }
  Tabletop::SeparateDwell(panel_gaze_,attention_,sampleValid,isButton(panelLook),gaze.id>=0);
  const bool recallFocus=gaze.event.act==Act::OceanRecall&&gaze.id>=0;
  const bool parkedUnderSameLook=released_look_.Suppress(gaze.id,sampleValid,dt)&&recallFocus;
  fixationHit=panelLook.id>=0?panelLook.id:gaze.id;
  const bool waitForLook=shared_fixation_.Step(fixationHit,source,fixationRay,sampleValid,dt);
  using Owner=Tabletop::InteractionOwnership;
  auto retireHeld=[&](int incoming){
   uint8_t held=0;
   for(int i=0;i<2;++i){if(hands[i].held)held|=Owner::Bit(i);if(pads[i].grip)held|=Owner::Bit(i+2);drag_intent_[i]={};scene_hold_[i].Clear();}
   ownership_.Transfer(held,incoming);
  };
  auto panelCommit=[&](Hit h){
   retireHeld(-1);activate(h.event);
   PLOGI("Panel action=%d",int(h.event.act));
  };
  Hit best=panelLook.id>=0?panelLook:gaze,explicitPreview{};bool handPreview=false;
  const bool gazeConfirmsPanel=Tabletop::GazePinchReady(panel_gaze_,panelLook.id,source,sampleValid&&!waitForLook);
  const bool justReleased=marine_release_frame_;marine_release_frame_=false;
  auto objectHeld=[&](){return play_.grab>=0||marine_owner_>=0||marine_release_frame_||justReleased;};
  Hit handHit[2]{},handPanel[2]{},padHit[2]{},padPanel[2]{};XrVector3f padDir[2]{};
  bool local[2]{};int desiredMarine[2]{-1,-1},priority[2]{};
  const bool gazeWhale=sampleValid&&panelLook.id<0&&WhaleRay(ray.origin,ray.direction,2.6f,.018f);
  whale_aim_=false;
  const uint8_t owners=InteractionOwners();
  for(int i=0;i<2;++i){
   auto& h=hands[i];hand_mark_[i]->SetVisible(h.valid);if(h.valid)hand_mark_[i]->SetPose({{0,0,0,1},h.tip});
   if(h.valid){
    auto near=TouchPanel(h.tip);auto pointing=PanelRay(h.tip,h.dir,.012f);
    if(!isButton(near)&&near.id!=PanelGripId&&pointing.id==PanelGripId&&panelLook.id!=PanelGripId)pointing={};
    bool direct=false;float depth=INFINITY;
    if(!SceneModal()&&!state_.paused){desiredMarine[i]=MarineNear(h.tip);direct=desiredMarine[i]>=0;
     if(!direct)desiredMarine[i]=MarineRay(h.tip,h.dir,.54f,&depth);
     if(desiredMarine[i]<0&&gazeWhale&&pointing.id<0&&WhaleRay(h.tip,h.dir,1.65f,.052f,&depth))desiredMarine[i]=Tabletop::Marine::PrimaryWhale;}
    const bool playNear=!SceneModal()&&!state_.paused&&PlayTargetNear(h.tip)>=0;
    if(playNear&&!direct)desiredMarine[i]=-1;
    auto pointedScene=Ray(h.tip,h.dir);
    const auto head=current_frame_in_.head_pose;
    const auto headForward=Rotate(Yaw(Heading(head.orientation)),{0,0,-1});
    const bool handForward=Dot(Sub(h.tip,head.position),headForward)>.19f;
    // A resting hand can confirm a gazed key; a deliberate reach points on its own.
    const bool canClaimRay=handForward||!isButton(panelLook)||pointing.id>=0;
    const float rayDepth=canClaimRay&&pointedScene.id>=0&&pointedScene.distance<1.05f?pointedScene.distance:INFINITY;
    const float actorDepth=canClaimRay?depth:INFINITY;
    const bool sceneIntent=Tabletop::Instrument::PreferScene(direct||playNear,near.id>=0,std::min(actorDepth,rayDepth),pointing.id>=0?pointing.distance:INFINITY);
    const auto gazeKey=gazeConfirmsPanel&&isButton(panelLook)?panelLook:Hit{};
    const int selection=sceneIntent?-1:Tabletop::PanelPinchTarget(near.id,gazeKey.id,pointing.id,false);
    if(selection>=0){
     handPanel[i]=near.id>=0?near:pointing.id>=0?pointing:gazeKey;
     if((near.id>=0||pointing.id>=0)&&!handPreview){explicitPreview=handPanel[i];handPreview=true;}
     if(h.press&&!(owners&Owner::Bit(i))){
      if(isButton(handPanel[i]))panelCommit(handPanel[i]);
      else {retireHeld(i);YieldInteraction(i);BeginPanelDrag(i,h.tip,near.id!=PanelGripId);}
      ui_pinch_[i]=true;return;
     }
    }else{
     handHit[i]=pointedScene.id>=0?pointedScene:Ray(h.tip,h.dir);local[i]=direct||playNear||desiredMarine[i]>=0;
     priority[i]=direct||playNear?4:local[i]?2:0;
     whale_aim_|=desiredMarine[i]==Tabletop::Marine::PrimaryWhale;
    }
   }
   const auto& pad=pads[i];if(!pad.valid)continue;
   padDir[i]=Rotate(pad.pose.orientation,{0,0,-1});padPanel[i]=TouchPanel(pad.pose.position);
   if(padPanel[i].id<0){padPanel[i]=PanelRay(pad.pose.position,padDir[i],.010f);padHit[i]=Ray(pad.pose.position,padDir[i]);
    if(padHit[i].id>=0&&padPanel[i].id>=0){if(padHit[i].distance+.025f<padPanel[i].distance)padPanel[i]={};else padHit[i]={};}}
   if(padPanel[i].id>=0&&explicitPreview.id<0)explicitPreview=padPanel[i];
   if(pad.press&&isButton(padPanel[i])){panelCommit(padPanel[i]);return;}
   if(pad.freshGrip&&padPanel[i].id==PanelGripId&&!(owners&Owner::Bit(i+2))){retireHeld(i+2);YieldInteraction(i+2);BeginPanelDrag(i+2,pad.pose.position,true);return;}
  }
  // A blink pauses progress. A committed action gates both kinds of gaze
  // until the user moves off the old fixation, even across a world change.
  const bool confirm=isButton(panelLook)&&panelLook.event.act==Act::Confirm;
  const float panelSeconds=Tabletop::Instrument::DwellSeconds(confirm,isButton(panelLook)&&Tabletop::Instrument::IsRoute(panelLook.event.act),source);
  const auto stickR=current_frame_in_.right_joystick_position,stickL=current_frame_in_.left_joystick_position;
  const bool deliberate=owners||desk_.owner>=0||objectHeld()||hands[0].held||hands[1].held||pads[0].down||pads[1].down||pads[0].grip||pads[1].grip||std::abs(stickR.x)>.25f||std::abs(stickL.y)>.30f;
  // A quiet hand ray must never veto gaze. Only an actual press/grab claims input.
  if(panel_gaze_.Step(isButton(panelLook)?panelLook.id:-1,source,sampleValid,false,panelSeconds,dt,deliberate||waitForLook)){
   panelCommit(panelLook);return;
  }
  if(owners||deliberate||waitForLook)best={};
  if(!owners&&explicitPreview.id>=0&&(best.id<0||deliberate))best=explicitPreview;
  if(panel_gaze_.target>=0&&panel_gaze_.target<int(buttons_.size())&&!deliberate){
   const auto& b=buttons_[panel_gaze_.target];
   if(b.visible){const auto point=Tabletop::UiTargetCenter({b.x,b.y,b.w,b.h},panel_pose_);best={panel_gaze_.target,Length(Sub(point,ray.origin)),point,b.e};}
  }
  const bool freeView=placed_&&!placing&&!state_.paused&&!state_.IsHandoff()&&!SceneModal()&&ReadyForPhase();
  if(owners){
   const auto across=Rotate(Yaw(Heading(current_frame_in_.head_pose.orientation)),{1,0,0});
   const bool turning=grabbed_[0]||grabbed_[1];
   for(int i=0;i<2;++i){
    auto& hand=hands[i];const auto& pad=pads[i];const auto& h=handHit[i];const auto& ph=padHit[i];
    const bool incumbent=(owners&Owner::Bit(i))!=0;
    if(pad.press&&ph.id>=0){activate(ph.event);return;}
    if(!freeView)continue;
    if(hand.valid&&hand.press&&!incumbent&&handPanel[i].id<0){
     if(local[i]&&desiredMarine[i]>=0&&BeginMarine(desiredMarine[i],i,hand.tip,hand.dir,hand.wrist,hand.wristValid,true))return;
     if(local[i]&&desiredMarine[i]<0&&PlayActive()&&play_.mode==2&&!play_.won&&
        Tabletop::PlayDistance2(PlayLocal(hand.tip),Tabletop::PlayPlaces[2][0])<=.095f*.095f){YieldInteraction(i);play_.BeginGrab(i,PlayLocal(hand.tip));return;}
     if(h.id>=0&&h.distance<1.35f&&!local[i]){activate(h.event);return;}
    }
    if(pad.freshGrip&&padPanel[i].id<0&&!(owners&Owner::Bit(i+2))){
     int animal=MarineNear(pad.pose.position);if(animal<0)animal=MarineRay(pad.pose.position,padDir[i],1.68f);
     if(BeginMarine(animal,i+2,pad.pose.position,padDir[i],pad.pose.orientation,true,true))return;
    }
    if(!turning&&!incumbent&&takeover_motion_[i].Step(hand.valid,hand.press,hand.held,h.id<0&&gaze.id<0&&panelLook.id<0&&handPanel[i].id<0&&!local[i],hand.tip,across)){
     YieldInteraction(i);drag_intent_[i].candidate=drag_intent_[i].active=true;grab_hand_[i]=true;Manipulate(i,true,hand.tip);return;
    }
    if(!turning&&!(owners&Owner::Bit(i+2))&&takeover_motion_[i+2].Step(pad.valid,pad.freshGrip,pad.grip,
         ph.id<0&&padPanel[i].id<0,pad.pose.position,across)){
     YieldInteraction(i+2);grab_hand_[i]=false;Manipulate(i,true,pad.pose.position);return;
    }
   }
  }else for(auto& motion:takeover_motion_)motion={};
  const bool pair=hands[0].valid&&hands[1].valid&&hands[0].held&&hands[1].held;
  const bool freshPair=(hands[0].press||hands[1].press)&&!ui_pinch_[0]&&!ui_pinch_[1]&&
    !local[0]&&!local[1]&&handPanel[0].id<0&&handPanel[1].id<0&&panelLook.id<0&&handHit[0].id<0&&handHit[1].id<0;
  const bool twoHandView=pair&&freeView&&!objectHeld()&&panel_drag_hand_<0&&(dual_||freshPair);
  if(dual_&&!twoHandView){for(int i=0;i<2;++i){if(grab_hand_[i])Manipulate(i,false,hands[i].tip);ui_pinch_[i]=hands[i].held;}dual_=false;}
  if(twoHandView){
   const std::array<XrVector3f,2> tips{hands[0].tip,hands[1].tip};
   if(dual_)ApplyPair(tips);else {grab_pos_=tips;grabbed_[0]=grabbed_[1]=true;}
   dual_=true;
  }
  if(hands[0].press&&hands[1].press&&!objectHeld()&&panel_drag_hand_<0&&!twoHandView&&(priority[0]||priority[1])){int loser=priority[1]>priority[0]?0:1;hands[loser].press=false;ui_pinch_[loser]=true;scene_hold_[loser].Clear();drag_intent_[loser]={};}
  for(int i=0;i<2;++i){auto tip=hands[i].tip,dir=hands[i].dir;bool press=hands[i].press,held=hands[i].held,valid=hands[i].valid;hand_mark_[i]->SetVisible(valid);
   if(panel_drag_hand_==i){TrackPanelDrag(valid,held,tip,dt);scene_hold_[i].Clear();ui_pinch_[i]=held;manipulating=true;continue;}
   if(panel_drag_hand_>=0||(objectHeld()&&marine_owner_!=i&&play_.grab!=i)){
    scene_hold_[i].Clear();drag_intent_[i]={};if(held)ui_pinch_[i]=true;else ui_pinch_[i]=false;manipulating=true;continue;}
   if(marine_owner_==i){TrackCarry(i,valid,held,tip,hands[i].wrist,hands[i].wristValid,dt);
    scene_hold_[i].Clear();ui_pinch_[i]=held;manipulating=true;continue;}
   if(twoHandView){hand_mark_[i]->SetPose({{0,0,0,1},tip});scene_hold_[i].Clear();ui_pinch_[i]=true;grab_hand_[i]=true;
    manipulating=true;continue;}
   if(play_.grab==i){
    if(!PlayActive())play_.CancelGrab();
    else if(!valid)play_.Lose(dt);
    else {hand_mark_[i]->SetPose({{0,0,0,1},tip});auto at=PlayLocal(tip);
     if(held)play_.Carry(at);else if(play_.Release(at))activate({Act::OceanPlay,1});}
    scene_hold_[i].Clear();grabbed_[i]=false;manipulating=true;continue;
   }
   auto h=handHit[i];auto selected=h.distance<1.35f?h:Hit{};bool onButton=handPanel[i].id>=0;
   if(valid&&press&&!activated&&!onButton&&!placing&&!grabbed_[0]&&!grabbed_[1]&&!objectHeld()&&desiredMarine[i]>=0){
    bool grabbed=BeginMarine(desiredMarine[i],i,tip,hands[i].dir,hands[i].wrist,hands[i].wristValid);
    if(grabbed||selected.event.act!=Act::StarCall){scene_hold_[i].Clear();drag_intent_[i]={};
     ui_pinch_[i]=true;manipulating=true;continue;}}
   if(valid&&press&&!activated&&!onButton&&!grabbed_[0]&&!grabbed_[1]&&PlayActive()){
    auto at=PlayLocal(tip);
    if(play_.BeginGrab(i,at)){scene_hold_[i].Clear();ui_pinch_[i]=true;attention_.Block();Feedback();audio_.Play(7,.27f);manipulating=true;continue;}
    int near=-1;float d=.079f*.079f;for(int slot=0;slot<Tabletop::PlaySlots;++slot){if(!play_.Hit(slot))continue;float k=Tabletop::PlayDistance2(at,play_.Local(slot));if(k<d){d=k;near=slot;}}
    if(near>=0){auto pos=PlayWorld(play_.Local(near));selected={Tabletop::PlayTargetId+near,Length(Sub(pos,tip)),pos,{Act::OceanPlay,near}};}
   }
   bool pickup=PickupAllowed();bool tapped=pickup_taps_[i].Step(pickup&&valid&&!onButton&&!ui_pinch_[i],press,held,dt);
   if(pickup&&valid&&!held)ui_pinch_[i]=false;
   if(pickup&&valid){hand_mark_[i]->SetPose({{0,0,0,1},tip});
    if(onButton){scene_hold_[i].Clear();continue;}
    if(tapped)activate({Act::Take,SceneDirect});
    // Reserve short pinches for release. Keep the left-hand back gesture.
    if(press)hold_origin_[i]=tip;
    if(i==0&&scene_hold_[0].Step(true,press,held,true,Length(Sub(tip,hold_origin_[0]))<.026f,dt,1.2f))activate({Act::RealityBack});
    continue;
   }
   if(placing){if(i==0&&desk_.owner<0){if(press)hold_origin_[0]=tip;if(scene_hold_[0].Step(valid,press,held,gaze.id<0&&h.id<0&&panelLook.id<0&&!onButton,Length(Sub(tip,hold_origin_[0]))<.026f,dt,1.2f)){activate({Act::Cancel,16});continue;}}bool ui=(gaze.id>=0||h.id>=0||panelLook.id>=0||onButton);bool owned=desk_.owner>=0;auto result=desk_.Sample(i,valid,held,ui,tip,current_frame_in_.head_pose.position.y);if(valid)hand_mark_[i]->SetPose({{0,0,0,1},tip});OnDeskSample(result);manipulating|=owned||desk_.owner>=0;continue;}
   if(!valid){gaze_tap_[i].Clear();scene_hold_[i].Clear();drag_intent_[i].Update(false,false,false,false,{});if(pinch_[i].missing>.18f){if(grab_hand_[i])grabbed_[i]=false;ui_pinch_[i]=false;}continue;}
   hand_mark_[i]->SetPose({{0,0,0,1},tip});
   if(best.id<0&&h.id>=0)best=h;
   if(!held)ui_pinch_[i]=false;
   const bool aimFree=selected.id<0&&!local[i]&&!onButton&&!grabbed_[0]&&!grabbed_[1]&&!activated;
   const bool gazeReady=sampleValid&&!waitForLook&&!parkedUnderSameLook&&gaze.id>=0&&!isButton(gaze)&&gaze.event.act!=Act::OceanGlow&&
     attention_.target==gaze.id&&attention_.source==source&&attention_.elapsed>=.12f&&!attention_.blocked;
   if(press&&aimFree&&gazeReady&&!hands[1-i].held){gaze_tap_[i].Begin(gaze.id,source,tip);ui_pinch_[i]=true;}
   if(gaze_tap_[i].Active()){
    if(gaze_tap_[i].Step(held,sampleValid&&!activated&&!hands[1-i].held,gaze.id,source,tip,dt)){activate(gaze.event);best=gaze;}
    scene_hold_[i].Clear();drag_intent_[i]={};manipulating=true;continue;
   }
   if(press&&!activated&&!grabbed_[0]&&!grabbed_[1]&&!ui_pinch_[i]&&selected.id>=0&&!isButton(selected)){activate(selected.event);best=selected;ui_pinch_[i]=true;}
   if(press)hold_origin_[i]=tip;
   bool stationary=Length(Sub(tip,hold_origin_[i]))<.026f;
   bool empty=gaze.id<0&&h.id<0&&panelLook.id<0&&!onButton&&!local[i]&&!ui_pinch_[i]&&!grabbed_[0]&&!grabbed_[1];
   if(scene_hold_[i].Step(valid,press,held,empty,stationary,dt,Tabletop::Attention::Seconds)&&!activated){
    if(i==0)activate({BackAction(),16});
    else if(forward>=0)activate({Act(forward),16});
    else if(!state_.IsHandoff()&&!SceneModal()&&!state_.paused){Handle({Act::Place});if(desk_.mode){desk_.armed[i]=true;OnDeskSample(desk_.Sample(i,true,true,false,tip,current_frame_in_.head_pose.position.y));activated=true;placing=true;Feedback();}}
    if(activated){for(auto& sh:scene_hold_)sh.Clear();attention_.Block(true);manipulating=true;continue;}
   }
   bool drag=drag_intent_[i].Update(true,press&&!activated&&!grabbed_[1-i],held,onButton||panelLook.id>=0||local[i]||ui_pinch_[i],tip);
   if(!SceneModal()&&!state_.paused&&!placing){if(scene_hold_[i].armed&&stationary)drag=false;grab_hand_[i]=true;Manipulate(i,drag&&!ui_pinch_[i],tip);}
   manipulating=manipulating||grabbed_[i];
  }
  bool controllerMoving=false;
  for(int i=0;i<2;++i){const auto& pad=pads[i];
   const auto pose=pad.pose;const bool valid=pad.valid,press=pad.press;
   if(panel_drag_hand_==i+2){TrackPanelDrag(pad.gripValid,pad.grip,pose.position,dt);manipulating=true;continue;}
   if(marine_owner_==i+2){TrackCarry(i+2,pad.gripValid,pad.grip,pose.position,pose.orientation,valid,dt);manipulating=true;continue;}
   if(placing){bool owned=desk_.owner>=0;if(!handTracked[i]||desk_.owner==i+2)OnDeskSample(desk_.Sample(2+i,valid,pad.grip,padPanel[i].id>=0,pose.position,current_frame_in_.head_pose.position.y));manipulating|=owned||desk_.owner>=0;continue;}
   if(handTracked[i]&&!pad.down&&!pad.grip)continue;
   if(!valid){if(!grab_hand_[i])grabbed_[i]=false;continue;}
   if(panel_drag_hand_>=0||objectHeld()||dual_||activated){manipulating=true;continue;}
   auto h=padHit[i];bool gripping=pad.grip;
   if(pad.freshGrip&&padPanel[i].id<0&&!confirmation_open_&&!grabbed_[0]&&!grabbed_[1]&&freeView){
    int animal=MarineNear(pose.position);if(animal<0)animal=MarineRay(pose.position,padDir[i],1.68f);
    if(animal>=0&&(BeginMarine(animal,i+2,pose.position,padDir[i],pose.orientation,true)||h.event.act!=Act::StarCall)){manipulating=true;continue;}}
   if(press&&!grabbed_[0]&&!grabbed_[1]&&h.id>=0){activate(h.event);best=h;continue;}
   if(gripping&&!grabbed_[i]&&(!pad.freshGrip||h.id>=0||padPanel[i].id>=0))gripping=false;
   if(!SceneModal()&&!state_.paused){grab_hand_[i]=false;Manipulate(i,gripping,current_frame_in_.controller_poses[i].position);}
   manipulating=manipulating||grabbed_[i];
   auto right=current_frame_in_.right_joystick_position,left=current_frame_in_.left_joystick_position;
   if(freeView&&!objectHeld()&&panel_drag_hand_<0&&i==1){
    if(std::abs(right.x)>.25f){yaw_+=right.x*1.3f*dt;controllerMoving=true;}
    if(std::abs(left.y)>.30f){SetElevation(view_elevation_+left.y*.24f*dt);controllerMoving=true;}
   }
  }
  int seenGlow=!deliberate&&!manipulating&&!waitForLook&&gaze.id>=300&&gaze.id<303?gaze.id-300:-1;
  if(seenGlow>=0){glow_target_=seenGlow;glow_focus_=std::min(1.f,glow_focus_+dt*2.8f);}else glow_focus_=std::max(0.f,glow_focus_-dt*2.1f);
  if(glow_focus_<.01f&&input_time_>glow_until_)glow_target_=-1;
  // Resting tracked hands/controllers do not disable eye dwell. Only deliberate input does.
  if(!activated&&attention_.Update(parkedUnderSameLook?-1:gaze.id,source,dt,manipulating||deliberate||controllerMoving||waitForLook,recallFocus?1.40f:Tabletop::Attention::Seconds,sampleValid))activate(gaze.event);
  const int previousHover=hover_id_;
  if(best.id<0)locked_id_=-1;hover_id_=best.id;float progress=isButton(best)&&best.id==panel_gaze_.target?panel_gaze_.Progress():best.id==gaze.id?attention_.Progress():0;
  if(state_.phase==Phase::StellarExplore&&hover_id_!=previousHover){
   auto starHint=[](int id){return (id>=Tabletop::StarFocusId&&id<Tabletop::StarFocusId+4)||(id>=262&&id<266);};
   if(starHint(hover_id_)||starHint(previousHover))UpdateUI();
  }
  const bool instrumentFocus=!FullTools()&&isButton(best);
  if(instrumentFocus){const auto& b=buttons_[best.id];panel_->SetInstrumentAim(b.x,b.y,b.w,b.h,progress);}
  cursor_->SetVisible(best.id>=0&&!instrumentFocus);for(auto& g:gaze_progress_)g->SetVisible(false);
  if(best.id>=0&&!instrumentFocus){if(isButton(best)||locked_id_!=best.id||Length(Sub(locked_point_,best.point))>.075f){locked_point_=best.point;locked_id_=best.id;}auto point=Sub(locked_point_,Mul(Rotate(look.orientation,{0,0,-1}),.006f));cursor_->SetPose({{0,0,0,1},point});float r=.003f*std::clamp(best.distance,.6f,2.f);cursor_->SetScale({r,r,r});
   XrQuaternionf q,vertical{std::sin(Pi/4),0,0,std::cos(Pi/4)};auto facing=isButton(best)||best.id==PanelGripId?panel_pose_.orientation:current_frame_in_.head_pose.orientation;XrQuaternionf_Multiply(&q,&facing,&vertical);
   for(int i=0;i<24;++i){auto g=gaze_progress_[i];g->SetVisible(i<int(progress*24));g->SetPose({q,point});float scale=.015f*std::clamp(best.distance,.6f,2.f);g->SetScale({scale,scale,scale});}
  }
  // The visible target, highlight and hit test use the same Button rectangle.
  for(size_t i=0;i<buttons_.size();++i){auto& b=buttons_[i];bool hot=b.visible&&int(i)==hover_id_;StyleButton(b,hot,progress>.65f);}
  std::string hint=source==1?"眼动注视":"头向辅助";
  if(source==0&&eye_tracking_supported_)hint+="（眼动未就绪）";
  if(waitForLook||(attention_.blocked&&attention_.requireAway))hint+=" · 移开视线后可再次操作";
  else if(best.id>=0&&progress>0)hint+=" · "+std::to_string(int(progress*100))+"%";
  else if(isButton(best))hint+=" · 看住或捏一下执行";
  else if(best.id==PanelGripId)hint+=" · 捏住把手可移动面板";
  else hint+=" · 看住场景目标触发";
  if(FullTools())panel_->UpdateText(input_id_,panel_controls_&&guide_<0?"":hint.c_str());
 }

 void WriteMRDiagnostics(const char* stage){
  XrSystemProperties system{XR_TYPE_SYSTEM_PROPERTIES};XrInstanceProperties runtime{XR_TYPE_INSTANCE_PROPERTIES};
  xrGetSystemProperties(GetXrInstance(),GetXrSystemId(),&system);xrGetInstanceProperties(GetXrInstance(),&runtime);
  auto boolean=[](bool value){return value?"true":"false";};
  std::string data="{\"version\":6950,\"device\":"+Hi3dPerf::Json(system.systemName)+",\"runtime\":"+Hi3dPerf::Json(runtime.runtimeName)+",\"runtimeVersion\":"+std::to_string(runtime.runtimeVersion)+
   ",\"extensionAdvertised\":"+boolean(IsExtensionSupported(XR_FB_PASSTHROUGH_EXTENSION_NAME))+",\"extensionEnabled\":"+boolean(IsExtensionEnabled(XR_FB_PASSTHROUGH_EXTENSION_NAME))+
   ",\"supportsPassthrough\":"+boolean(passthrough_&&passthrough_->SupportsPassthrough())+",\"backendActive\":"+boolean(mr_live_)+",\"stage\":"+Hi3dPerf::Json(stage)+
   ",\"reason\":"+Hi3dPerf::Json(mr_failure_text_)+",\"operation\":"+Hi3dPerf::Json(passthrough_?passthrough_->LastOperation():"extension-unavailable")+
   ",\"xrResult\":"+std::to_string(passthrough_?passthrough_->LastResult():XR_ERROR_EXTENSION_NOT_PRESENT)+",\"stylePolicy\":\"runtime-default-no-set-style-call\",\"cameraImageVerified\":false}\n";
  Atomic(storage_+"/hi3d-mr-diagnostics-r15.json",data);
 }
 void StartMR(bool retry){
  mr_attempted_=true;mr_live_=false;
  auto failure=Tabletop::RealityFailure::Unavailable;
  try{if(passthrough_&&retry)passthrough_->ResetForRetry();failure=Tabletop::BeginReality(passthrough_.get());
   if(failure==Tabletop::RealityFailure::None&&!passthrough_->EnablePassthroughLayer(Tabletop::RealityLayer,true))failure=Tabletop::RealityFailure::Enable;
  }catch(const std::exception& e){PLOGW("MR passthrough: %s",e.what());failure=Tabletop::RealityFailure::Initialize;}
  mr_live_=failure==Tabletop::RealityFailure::None;
  mr_failure_text_=mr_live_?"":Tabletop::RealityReason(failure);
  if(!mr_live_){if(passthrough_){passthrough_->EnablePassthroughLayer(Tabletop::RealityLayer,false);passthrough_->Pause();}}
  else if(retry)message_="MR 透视已重新请求，请实际确认看见真实环境。";
  WriteMRDiagnostics(retry?"manual-retry":"startup");PLOGI("MR passthrough status=%d",int(failure));UpdateUI();
 }
 std::string VoiceGuidePath()const{return storage_+"/hi3d-voice-guide.txt";}
 std::string SoundMixPath()const{return storage_+"/hi3d-sound-mix.txt";}
 void CancelVoiceGuide(){voice_guide_.Cancel();narration_.Stop();audio_.Guide(Tabletop::VoiceGuide::Stop);narrating_=false;}
 void ClearHandoff(){state_.real=false;state_.aligned=false;}
 void ExitApplication(){
  if(exit_requested_)return;
  exit_requested_=true;confirmation_open_=view_menu_=false;
  EndTool();state_.paused=true;ReleaseGrabs();spin_=0;attention_.Block(true);
  CancelVoiceGuide();audio_.StopEffects();audio_.Pause(true);ConfigureAudioFocus(false);OnSaveCheckpoint();
  XrResult result=XR_ERROR_SESSION_NOT_RUNNING;
  if(IsSessionRunning())result=xrRequestExitSession(GetXrSession());
  PLOGI("Application exit requested, OpenXR result=%d",int(result));
  ANativeActivity_finish(android_app_->activity);
 }
 void Feedback(int side=-1){auto in=GetInputState();for(int i=0;i<2;++i)if((side<0||side==i)&&current_frame_in_.controller_actives[i]){XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};v.amplitude=.18f;v.duration=20000000;v.frequency=XR_FREQUENCY_UNSPECIFIED;XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=in.vibrate_action;info.subactionPath=in.controller_subaction_paths[i];xrApplyHapticFeedback(GetXrSession(),&info,reinterpret_cast<XrHapticBaseHeader*>(&v));}}
 bool Atomic(const std::string& path,const std::string& data){auto temp=path+".tmp";{std::ofstream f(temp,std::ios::binary);if(!f)return false;f<<data;f.flush();if(!f)return false;}return std::rename(temp.c_str(),path.c_str())==0;}
 void Persist(){if(!save_ready_)return;journal_.Submit({state_,std::remainder(yaw_,2*Pi),scene_size_.Scale(),pinned_,user_paused_,anchor_key_,{true,town_lit_,physical_visit_done_,ocean_visit_,star_visit_},Tabletop::NavigationSave::Capture(scene_trail_,entry_intent_)});}
 void OnSaveCheckpoint()override{Persist();journal_.Flush();}
 void SuspendInteraction(){
  EndTool();confirmation_open_=view_menu_=false;ResetPointers();spin_=0;state_.paused=true;
  narration_.SetPaused(true);audio_.Pause(true);
  std::lock_guard<std::mutex> lock(event_mutex_);events_.clear();
 }
 void ResetPointers(){ClearPanelIntent();panel_gaze_={};shared_fixation_={};play_.CancelGrab();locked_id_=-1;for(auto& t:pickup_taps_)t.Clear();for(auto& h:scene_hold_)h.Clear();attention_.Reset();eye_ray_.Reset();head_ray_.Reset();for(int i=0;i<2;i++){pinch_[i]={};trigger_clutch_[i].Reset();last_trigger_[i]=false;hand_rays_[i].Reset();ui_pinch_[i]=false;}ReleaseGrabs();}
 static float Heading(XrQuaternionf q){auto v=Rotate(q,{0,0,-1});return std::atan2(-v.x,-v.z);}
 void DockInFront(){if(!panel_plane_||!placed_)return;
  panel_manual_=false;compact_dock_.reset();panel_gaze_.ClearAim();locked_id_=-1;
  auto head=current_frame_in_.head_pose;panel_pose_=UiSafe::NearSeed(head,center_);panel_layout_.Reset(head);instrument_anchor_=center_;panel_full_=FullTools();
  if(!panel_full_)panel_pose_=Tabletop::Instrument::Incline(panel_pose_);
  const auto foot=VisiblePanelFootprint();
  const std::array<XrVector3f,2> eyes{current_frame_in_.views[0].pose.position,current_frame_in_.views[1].pose.position};
  panel_visible_=FindPanel(panel_pose_,foot,panel_protected_scene_,eyes,head,center_)||ClearPanel(panel_pose_,foot,panel_protected_scene_,eyes);
  panel_plane_->SetPose(panel_pose_);panel_plane_->SetVisible(panel_visible_);ShowInstrument();
 }
 void EndTool(){scene_menu_=false;if(desk_.mode){center_=desk_backup_;desk_={};}guide_=-1;ReleaseGrabs();}
 void OnDeskSample(Tabletop::DeskDrag::Result r){using T=Tabletop::DeskDrag;if(r==T::None)return;center_=desk_.preview;if(r==T::Lost&&!panel_controls_){EndTool();attention_.Block(true);UpdateUI();return;}if(r==T::Commit){origin_=center_;view_elevation_=0;pinned_=true;resume_fallback_=false;localized_=false;anchor_key_="-";anchor_.Lock(app_space_,current_frame_in_.predicted_display_time,{Yaw(base_yaw_),center_});Persist();audio_.Play(7,.3f);Feedback();attention_.Block(true);}if(r!=T::Move)UpdateUI();}
 bool CustomizedXrEventHandlerSetup()override{RegisterXrEventHandler({XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING,[](void* ptr,const XrEventDataBaseHeader* event,bool*,bool*){auto* self=static_cast<TabletopWorld*>(static_cast<BasicOpenXrWrapper*>(ptr));auto e=*reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(event);if(e.referenceSpaceType==self->app_space_type_)self->space_changes_.push_back(e);}});return true;}
 void UpdateReference(){
  while(!space_changes_.empty()&&current_frame_in_.predicted_display_time>=space_changes_.front().changeTime){
   const auto e=space_changes_.front();space_changes_.erase(space_changes_.begin());EndTool();
   if(e.poseValid){
    XrPosef inverse{},panel{};XrPosef_Invert(&inverse,&e.poseInPreviousSpace);
    if(placed_){center_=origin_=Add(inverse.position,Rotate(inverse.orientation,center_));base_yaw_-=Heading(e.poseInPreviousSpace.orientation);}
    room_scenery_.Rebase(e.poseInPreviousSpace);
    if(panel_manual_){compact_dock_.reset();XrPosef_Multiply(&panel,&inverse,&panel_pose_);panel_pose_=panel;panel_layout_.Reset(current_frame_in_.head_pose);panel_layout_.placed=true;}
    else DockInFront();
   }else{localized_=false;placed_=false;panel_manual_=false;room_scenery_.Reset();placement_tracking_seconds_=0;}
   ResetPointers();
  }
 }
 Tabletop::AsyncJournal journal_;Tabletop::DeskDrag desk_;Tabletop::DeskAnchor anchor_;std::string anchor_key_="-";float checkpoint_clock_=0;bool save_ready_=false,pinned_=false,localized_=false,user_paused_=false;XrVector3f desk_backup_{};float palm_clock_=0;bool palm_latched_=false;bool resume_fallback_=false;int guide_=-1;std::vector<XrEventDataReferenceSpaceChangePending> space_changes_;

 void SaveResult(){Atomic(storage_+"/hi3d-v069-r3-handoff.json",std::string("{\"version\":6919,\"baseline\":69,\"handoff\":\"user-confirmed\",\"actualPrinting\":false,\"liveGeneration\":false,\"tabletopMrPassthrough\":")+(state_.real?"true":"false")+"}\n");}
 Tabletop::UiRect PanelHandle()const{return FullTools()?Tabletop::UiRect{Hi3dDock::HandleX,Hi3dDock::HandleFullY,Hi3dDock::HandleW,Hi3dDock::HandleH}:Tabletop::Instrument::Grip();}
 Hit TouchPanel(XrVector3f tip)const{
  if(!panel_visible_)return {};auto n=Rotate(panel_pose_.orientation,{0,0,1});
  const auto approach=Dot(Sub(tip,panel_pose_.position),n);if(approach>.030f||approach<(FullTools()?-.030f:-.012f))return {};
  return PanelRay(Add(tip,Mul(n,.031f)),Mul(n,-1),.009f);
 }
 void BeginPanelDrag(int owner,XrVector3f origin,bool remote){panel_gaze_.ClearAim();for(auto& tap:gaze_tap_)tap.Clear();panel_drag_hand_=owner;panel_drag_.Begin(panel_pose_,origin,remote);panel_drag_stream_.Begin(origin);panel_manual_=true;compact_dock_.reset();
  for(auto& h:scene_hold_)h.Clear();for(auto& d:drag_intent_)d={};attention_.Block();if(!spoken_panel_&&!narrating_)RequestVoice(Tabletop::GuideScene::PanelDrag,true);PLOGI("Panel drag started owner=%d",owner);audio_.Play(7,.20f,InteractionPan(panel_pose_.position));if(owner>=2)Feedback(owner-2);}
 void MovePanelDrag(XrVector3f origin,float dt){if(panel_drag_.MoveWith(origin,current_frame_in_.head_pose.position,panel_footprint_,panel_protected_scene_,panel_eyes_,panel_pose_,dt,
  [this](auto p){return FullTools()?p:Tabletop::Instrument::Incline(p);},[this](auto p,auto f,const auto& s,const auto& e){return ClearPanel(p,f,s,e);})){
  panel_plane_->SetPose(panel_pose_);ShowInstrument();
 }}
 void TrackPanelDrag(bool valid,bool held,XrVector3f origin,float dt){using Sample=Tabletop::CarrySample;
  switch(panel_drag_stream_.Update(valid,held,origin,dt)){
   case Sample::Move:MovePanelDrag(origin,dt);break;
   case Sample::Rebase:panel_drag_.Rebase(panel_pose_,origin);break;
   case Sample::Freeze:break;
   case Sample::Place:FinishPanelDrag(true);break;
   case Sample::Interrupted:FinishPanelDrag(false);break;
  }}
 void FinishPanelDrag(bool deliberate){const int owner=panel_drag_hand_;panel_drag_hand_=-1;panel_layout_.placed=true;attention_.Block();PLOGI("Panel drag ended deliberate=%d",deliberate);if(deliberate){audio_.Play(6,.22f,InteractionPan(panel_pose_.position));if(owner>=2)Feedback(owner-2);}}
 int PlayTargetNear(XrVector3f tip)const{if(!PlayActive())return -1;auto local=PlayLocal(tip);float best=.079f*.079f;int target=-1;
  for(int i=0;i<Tabletop::PlaySlots;++i)if(play_.Hit(i)){auto d=Tabletop::PlayDistance2(local,play_.Local(i));if(d<best){best=d;target=i;}}return target;}

 bool MarineAvailable()const{return (state_.phase==Phase::Explore||state_.phase==Phase::Quiet)&&ready_[1]&&models_[1]&&models_[1]->IsVisible()&&!SceneModal()&&!state_.paused;}
 OceanMeta::Bounds MarineBounds(int i)const{
  auto b=Tabletop::Marine::Envelope(i);const auto& d=marine_->displacement[i];
  const auto& bind=animations_[1]->bind[Tabletop::Marine::PickNodes[i]].p;const auto& want=marine_->reference[i];
  b.cx+=d[0]+(state_.phase==Phase::Quiet?bind[0]-want[0]:0);b.cy+=d[1]+(state_.phase==Phase::Quiet?bind[1]-want[1]:0);b.cz+=d[2]+(state_.phase==Phase::Quiet?bind[2]-want[2]:0);return b;
 }
 static OceanMeta::Bounds StellarAnimalHome(int i){return Tabletop::Contact::StarHome(i);}
 OceanMeta::Bounds StellarAnimalBounds(int i)const{auto b=StellarAnimalHome(i);auto d=stellar_inspect_[i].offset;b.cx+=d.x;b.cy+=d.y;b.cz+=d.z;return b;}
 XrQuaternionf AnimalTurn(int index)const{const auto turn=index<12?marine_->rotation[index]:stellar_inspect_[index-12].turn;return {turn[0],turn[1],turn[2],turn[3]};}
 bool WhaleRay(XrVector3f origin,XrVector3f direction,float distance,float margin,float* depth=nullptr)const{
  constexpr int whale=Tabletop::Marine::PrimaryWhale;if(!MarineAvailable()||marine_->returnStage[whale])return false;
  auto model=models_[1];bool hit=Tabletop::AnimalBoundsRay(origin,direction,model->GetPose(),model->GetScale(),MarineBounds(whale),AnimalTurn(whale),margin,distance);if(hit&&depth)*depth=distance;return hit;
 }
 int MarineNear(XrVector3f tip)const{int best=-1;float limit=1.f;
  const bool ocean=MarineAvailable(),stars=state_.phase==Phase::StellarExplore&&!state_.paused&&!SceneModal();if(!ocean&&!stars)return -1;
  for(int j=0;j<(ocean?12:4);++j){
   auto b=ocean?MarineBounds(j):StellarAnimalBounds(j);auto model=models_[ocean?1:j+4];if(!model||!model->IsVisible())continue;
   if(!Tabletop::ModelBoundsContact(tip,model->GetPose(),model->GetScale(),b,AnimalTurn(j+(ocean?0:12)),.018f))continue;
   auto point=Tabletop::ModelBoundsCenter(model->GetPose(),model->GetScale(),b);
   float score=Length(Sub(tip,point));if(score<limit){limit=score;best=j+(ocean?0:12);}}
  return best;
 }
 int MarineRay(XrVector3f origin,XrVector3f direction,float maxDistance=1.68f,float* depth=nullptr)const{
  const bool ocean=MarineAvailable(),stars=state_.phase==Phase::StellarExplore&&!state_.paused&&!SceneModal();if(!ocean&&!stars)return -1;
  int best=-1;float distance=maxDistance;
  for(int i=0;i<(ocean?12:4);++i){
   auto m=models_[ocean?1:i+4];if(!m||!m->IsVisible())continue;
   auto b=ocean?MarineBounds(i):StellarAnimalBounds(i);const int actor=i+(ocean?0:12);
   if(Tabletop::AnimalBoundsRay(origin,direction,m->GetPose(),m->GetScale(),b,AnimalTurn(actor),.013f,distance))best=actor;}
  if(best>=0&&depth)*depth=distance;return best;
 }
 template<class Emit>void StarObstacles(int actor,Emit emit)const{
  Tabletop::Contact::VisitStars(actor,[&](int other){const auto& animal=stellar_inspect_[other];return Tabletop::Contact::Motion{{animal.offset.x,animal.offset.y,animal.offset.z},animal.turn};},emit);}
 bool BeginMarine(int target,int owner,XrVector3f tip,XrVector3f aim,XrQuaternionf wrist,bool wristValid,bool takeover=false){
  if(target<0||target>=16||!Tabletop::Finite(tip)||(!takeover&&(input_time_<marine_regrab_until_||marine_owner_>=0)))return false;
  if(takeover&&(target==(stellar_held_>=0?stellar_held_+12:marine_->held)||(target<12&&marine_->returnStage[target])))return false;
  auto model=models_[target<12?1:4+target-12];if(!model||!model->IsVisible())return false;auto bounds=target<12?MarineBounds(target):StellarAnimalBounds(target-12);auto original=AnimalTurn(target);
  const bool direct=Tabletop::ModelBoundsContact(tip,model->GetPose(),model->GetScale(),bounds,original,.018f);
  if(!direct){auto pose=model->GetPose();auto scale=model->GetScale();float distance=1.69f;if(!Tabletop::AnimalBoundsRay(tip,aim,pose,scale,bounds,original,target==Tabletop::Marine::PrimaryWhale?.052f:.013f,distance))return false;
   auto origin=Rotate(Inverse(pose.orientation),Sub(tip,pose.position)),delta=Rotate(Inverse(pose.orientation),Mul(aim,distance));
   bool clear=Tabletop::Contact::ClearSegment({origin.x/scale.x,origin.y/scale.y,origin.z/scale.z},{delta.x/scale.x,delta.y/scale.y,delta.z/scale.z},[&](auto emit){if(target<12)marine_->Obstacles(target,emit);else StarObstacles(target-12,emit);});if(!clear)return false;}
  if(takeover)YieldInteraction(owner);
  grasp_frame_.Begin(direct?Sub(Tabletop::ModelBoundsCenter(model->GetPose(),model->GetScale(),bounds),tip):XrVector3f{0,target<12?.037f:.045f,0},original,wrist,wristValid);
  if(group_recall_.active){group_recall_.Clear();message_.clear();UpdateUI();}
  if(target>=12){stellar_held_=target-12;stellar_inspect_[stellar_held_].placed=false;}
  else if(!marine_->Grab(target))return false;
  return_dock_.Reset();const auto home=target<12?Tabletop::Marine::Envelope(target):StellarAnimalHome(target-12);
  return_radius_=Tabletop::ReturnDock::Radius(home.sx*model->GetScale().x,home.sz*model->GetScale().z);
  auto markerHome=home;markerHome.cy-=home.sy*.52f;
  return_marker_->SetPose({model->GetPose().orientation,Tabletop::ModelBoundsCenter(model->GetPose(),model->GetScale(),markerHome)});
  return_marker_->SetScale({return_radius_*.82f,return_radius_*.82f,return_radius_*.82f});
  return_marker_->SetOpacity(.45f);return_marker_->SetVisible(true);
  for(auto& tap:gaze_tap_)tap.Clear();marine_owner_=owner;carry_limited_=carry_gaps_=0;carry_stream_.Begin(tip);
  if(!spoken_grab_[target>=12?1:0]&&!narrating_)RequestVoice(target>=12?Tabletop::GuideScene::StarGrab:Tabletop::GuideScene::AnimalGrab,true);
  for(auto& h:scene_hold_)h.Clear();for(auto& i:drag_intent_)i={};attention_.Block();
  PLOGI("Animal grabbed actor=%d owner=%d",target,owner);audio_.Play(7,.25f,InteractionPan(tip));if(owner>=2)Feedback(owner-2);return true;
 }
 void FinishMarine(bool place=true,bool feedback=true){
  const bool docked=place&&return_dock_.ShouldReturn(feedback);if(docked)place=false;
  int actor=stellar_held_>=0?12+stellar_held_:marine_->held;if(place&&actor>=0)released_look_.Place(actor);
  if(stellar_held_>=0){auto& a=stellar_inspect_[stellar_held_];a.placed=place;
   a.target=place?a.offset:XrVector3f{};a.targetTurn=place?a.turn:Tabletop::V4{0,0,0,1};stellar_held_=-1;}
  else marine_->Release(place);
  const int owner=marine_owner_;PLOGI("Grasp end actor=%d owner=%d constrainedFrames=%d trackingGaps=%d deliberate=%d",actor,owner,carry_limited_,carry_gaps_,feedback?1:0);marine_owner_=-1;marine_release_frame_=true;marine_regrab_until_=input_time_+.16f;
  const float pan=InteractionPan(docked?return_marker_->GetPose().position:carry_stream_.last);
  return_dock_.Reset();return_marker_->SetVisible(false);attention_.Reset();if(feedback){audio_.Play(docked?8:4,docked?.28f:.20f,pan);if(owner>=2)Feedback(owner-2);}
 }
 std::optional<Tabletop::Contact::Box> ViewerFor(int slot)const{auto m=models_[slot];if(!m||!ready_[slot])return {};return Tabletop::Contact::ViewerBox(current_frame_in_.head_pose.position,m->GetPose(),m->GetScale(),(current_frame_in_.head_location_flags&XR_SPACE_LOCATION_POSITION_VALID_BIT)!=0);}
 void FreezeCarry(){grasp_frame_.tracked=false;if(stellar_held_>=0){auto& a=stellar_inspect_[stellar_held_];a.target=a.offset;a.targetTurn=a.turn;}else if(marine_->held>=0){int i=marine_->held;marine_->desired[i]=marine_->displacement[i];marine_->desiredRotation[i]=marine_->rotation[i];}}
 void TrackCarry(int owner,bool valid,bool held,XrVector3f tip,XrQuaternionf wrist,bool wristValid,float dt){using S=Tabletop::CarrySample;if(!valid){if(carry_stream_.missing==0)++carry_gaps_;if(owner<2)hand_rays_[owner].Reset();}auto action=carry_stream_.Update(valid,held,tip,dt);
  if(action==S::Move){CarryMarine(tip,wrist,wristValid);return;}if(action==S::Place){FinishMarine();return;}
  if(action==S::Interrupted){FinishMarine(true,false);if(owner<2)pinch_[owner]={};else controller_clutch_[owner-2].Reset();return;}
  FreezeCarry();if(action==S::Rebase){int actor=stellar_held_>=0?12+stellar_held_:marine_->held;auto m=models_[actor<12?1:actor-8];auto b=actor<12?MarineBounds(actor):StellarAnimalBounds(actor-12);grasp_frame_.Begin(Sub(Tabletop::ModelBoundsCenter(m->GetPose(),m->GetScale(),b),tip),AnimalTurn(actor),wrist,wristValid);}}
 void CarryMarine(XrVector3f tip,XrQuaternionf wrist,bool tracked){
  if(!Tabletop::Finite(tip))return;const bool star=stellar_held_>=0;const auto m=models_[star?4+stellar_held_:1];
  const auto pose=m->GetPose();const auto scale=m->GetScale();auto inv=Inverse(pose.orientation);
  if(!ViewerFor(star?4+stellar_held_:1)){FreezeCarry();return;}auto gripPose=grasp_frame_.Sample(tip,wrist,tracked,pose.orientation);tip=gripPose.position;
  const auto rel=Rotate(inv,Sub(tip,pose.position));auto out=gripPose.orientation;
  const Tabletop::V4 q{out.x,out.y,out.z,out.w};
  if(star){auto b=StellarAnimalHome(stellar_held_);const float cap=.95f/std::max(.001f,scale.x);auto& a=stellar_inspect_[stellar_held_];
   const float x=std::clamp(rel.x/scale.x-b.cx,-cap,cap),z=std::clamp(rel.z/scale.z-b.cz,-cap,cap);
   float floor=.35f;
   if(stellar_held_==3){
    floor=Tabletop::PigBeamFloor(x,z,.12f);
    const auto front=Rotate(out,{0,0,-1});
    if(front.x*front.x+front.z*front.z>.025f){const auto yawOnly=Yaw(std::atan2(-front.x,-front.z));a.targetTurn={yawOnly.x,yawOnly.y,yawOnly.z,yawOnly.w};}
   }else a.targetTurn=q;
   a.target={x,std::clamp(rel.y/scale.y-b.cy,floor-b.cy,cap),z};
  }else if(marine_->held>=0){int i=marine_->held;auto b=MarineBounds(i);auto off=marine_->displacement[i];
   marine_->Carry({rel.x/scale.x-b.cx+off[0],rel.y/scale.y-b.cy+off[1],rel.z/scale.z-b.cz+off[2],0},q);}
  XrVector3f local=star?stellar_inspect_[stellar_held_].target:XrVector3f{marine_->desired[marine_->held][0],marine_->desired[marine_->held][1],marine_->desired[marine_->held][2]};
  XrVector3f world{local.x*scale.x,local.y*scale.y,local.z*scale.z};bool wasNear=return_dock_.near;
  bool near=return_dock_.Update(world,return_radius_);return_marker_->SetOpacity(near?.98f:.45f);
  if(near&&!wasNear){Feedback(marine_owner_>=2?marine_owner_-2:-1);message_="松手，伙伴会沿潮路回原位";UpdateUI();}
 }
 void InitInstrument(){
  using namespace Hi3dBrand;const auto f=Tabletop::Instrument::Footprint();
  const Color body[]{Hex(0x312418),Hex(0x122e37),Hex(0x2e254a)};
  const Color edge[]{Hex(0xa97842),Hex(0x438999),Hex(0x8e78b9)};
  const Color line[]{Hex(0xf5c579),Hex(0x83dedd),Hex(0xdac2ff)};
  for(int theme=0;theme<3;++theme){
   std::vector<MeshVertex> vertices;std::vector<uint32_t> indices;
   auto ring=[&](float inset,float cut,float z,Color color){
    const float l=f.left+inset,r=f.right-inset,b=f.bottom+inset,u=f.top-inset;
    for(const auto v:std::array<XrVector3f,8>{{{l+cut,b,z},{r-cut,b,z},{r,b+cut,z},{r,u-cut,z},{r-cut,u,z},{l+cut,u,z},{l,u-cut,z},{l,b+cut,z}}})vertices.push_back({v,{color.r,color.g,color.b,1}});
   };
   const float cut=theme==0?.011f:theme==1?.019f:.024f;
   ring(.011f,cut*.7f,-.0015f,body[theme]);ring(.005f,cut*.85f,-.003f,line[theme]);
   ring(.001f,cut,-.0075f,edge[theme]);ring(.001f,cut,-.022f,body[theme]);ring(.008f,cut*.75f,-.032f,edge[theme]);
   for(uint32_t i=1;i<7;++i)indices.insert(indices.end(),{0,i,i+1,32,33+i,32+i});
   for(uint32_t j=0;j<4;++j)for(uint32_t i=0;i<8;++i){const auto a=j*8+i,b=j*8+(i+1)%8;indices.insert(indices.end(),{a,a+8,b+8,a,b+8,b});}
   auto shell=std::make_shared<Mesh>();shell->BuildObject(vertices,indices);shell->SetGeometryStatic(true);shell->EnableWireframe(false);shell->SetVisible(false);
   shell->SetMovable(false);shell->SetClickable(false);scenes_.at(SAMPLE_SCENE_TYPE_CUSTOM).AddObject(shell);instrument_shell_[theme]=shell;
  }
 }
 void InitPanel(){
  InitInstrument();
  GuiWindow::Builder b;panel_=b.SetSize(800,800).SetFontSize(28).NoScrollbar().SetBgColor(Hi3dBrand::Background.r,Hi3dBrand::Background.g,Hi3dBrand::Background.b,1).SetTextColor(1,1,1,1).SetText("Hi3D 桌面 MR · 自由探索").Build();
  status_id_=panel_->AddText("载入高清小镇",24,66);panel_->SetComponentTextSize(status_id_,28);
  desc_id_=panel_->AddText("请稍候，场景将出现在正前方。",24,128);panel_->SetComponentTextSize(desc_id_,24);
  input_id_=panel_->AddText("看住按钮或捏一下即可执行。",24,212);panel_->SetComponentTextSize(input_id_,20);
  help_id_=panel_->AddText("",24,710);panel_->SetComponentTextSize(help_id_,20);
  stage_id_=panel_->AddText("小镇 · 水世界 · 天宫",24,774);panel_->SetComponentTextSize(stage_id_,20);panel_->SetComponentPos(stage_id_,24,762);
  auto add=[&](const char* label,Act act,int index=-1){Button v;v.label=label;v.e={act,index};v.component=panel_->AddButton(label,-10000,-10000,[](){});panel_->SetComponentTextSize(v.component,act==Act::VoiceGuide||act==Act::MusicLevel||act==Act::EffectsLevel||act==Act::Tools?22:28);StyleButton(v,false);buttons_.push_back(v);};
  Tabletop::RegisterPanel(add);
  panel_plane_=std::make_shared<GuiPlane>(panel_pose_,XrVector3f{Tabletop::UiMeters,Tabletop::UiMeters,1},panel_);panel_plane_->SetMovable(false);panel_plane_->SetClickable(false);scenes_.at(SAMPLE_SCENE_TYPE_GUI).AddObject(panel_plane_);
 }
 void UpdateUI(){if(!panel_)return;auto p=state_.phase;const bool failure=RecoverySlot()>=0;std::string title,desc;
  switch(p){
  case Phase::Town:title="一灯归航 · 守灯人";desc="注视灯塔，点亮小镇";break;
  case Phase::Awakening:title="灯塔已点亮";desc="灯光正在扫过整座小镇";break;
  case Phase::Entry:title="灯光已完整横扫小镇";desc="注视灯塔，进入赛博水世界";break;
  case Phase::Entering:title="从小镇进入赛博水世界";desc=state_.elapsed<1.3f?"灯光收束，小镇即将缓沉":state_.elapsed<4.9f?"小镇缓沉，水世界渐渐升起":"水世界已升起，请看向主体";break;
  case Phase::Explore:{
   if(group_recall_.active){title="正在游回归位";desc="已召回全体 · 伙伴正在沿安全路线游回";break;}
   int index=hover_id_-Tabletop::ExhibitId;
   if(play_.Running()){
    title=std::string(Tabletop::PlayNames[play_.mode])+" · 海之印记 "+std::to_string(play_.Sum())+"/3";
    if(play_.won)desc=std::string(play_.Sum()==3?"三枚印记齐了 · 海域共鸣":Tabletop::PlayWin[play_.mode])+"\n看伙伴重玩；空处右手长捏，全体归位。";
    else if(play_.mode==2)desc=play_.grab>=0?(play_.NearSocket()?"已对准插槽 · 松手接通":"把光核拖入发光插槽"):
        play_.armed?"再看发光插槽，接通电路":"捏拖光核到插槽，或先看光核";
    else desc=std::string(Tabletop::PlayIntro[play_.mode])+" "+std::to_string(play_.Count())+"/3\n看住或短捏发光目标。";
   }else{
    title="三片海域 · 三个玩法";
    if(Tabletop::ExhibitIndex(index)){int area=int(Tabletop::ExhibitTargets[index].area);desc=std::string("看住伙伴 · ")+Tabletop::PlayNames[area];}
    else desc="捏住伙伴近看或移动；拖回发光原位圈内松手即可归位。\n松在别处则留在那里；看住它也可召回。";
   }
   break;
  }
  case Phase::Homecoming:title="循光归位";desc="看伙伴沿潮路游回，聚成一方微缩海。";break;
  case Phase::Quiet:title="潮水落定 · 一方海入掌";desc="可以绕看微缩模型；空处右手长捏去天宫。";break;
  case Phase::Keyreturn:case Phase::Ready:case Phase::Revealing:title="归位完成 · 准备现实取模";break;
  case Phase::Reality:title=state_.real?"数字已归位 · 在现实桌面取模":"现实透视未接入";desc=state_.real?(state_.aligned?"拿起桌上实物后，注视钥匙或短捏一次":"注视完整模型，显露真实桌面") :"注视完整模型，重试现实透视";break;
  case Phase::Taken:title=state_.real?"你也守着一方世界":"演练确认完成";desc="取物已确认，即将回到小镇";break;
  case Phase::Closing:title="灯火在等你回家";desc="海正回到微缩小镇。";break;
  case Phase::Outro:{const char* lines[]={"潮汐退去 · 归航的灯重新亮起","你让散落的伙伴游回归位","它们把一片海留在你的手心","这一方世界记得你的召集","守灯人 · 请把这束光带回家","下一次灯亮时我们还会相见"};title=lines[std::min(5,int(state_.elapsed/4))];break;}
  case Phase::Complete:title="星光归港 · 灯塔仍亮着";desc="注视灯塔再入水世界；也可前往天宫。";break;
  case Phase::StellarSafe:title="把海放稳 · 再去见星辰";desc="放稳实物后，在空处右手长捏继续。";break;
  case Phase::StellarLoading:title="归航星庭正在显现";desc=failure?"天宫载入中断，可重试或返回小镇。":"星庭资源载入中 · "+std::to_string(std::count(ready_.begin()+3,ready_.end(),true))+" / 5";break;
  case Phase::StellarEntry:title="海的回声 · 成为天上的星";desc="再看灯塔，或在空处右手长捏进入。";break;
  case Phase::StellarEntering:title=state_.starsFromOcean?"潮路映入星图 · 天宫升起":"归航星图 · 天宫升起";desc="古人以二十八宿记天象。后世故事将星宿写成星官。";break;
  case Phase::StellarExplore:title="天宫 · 二十八宿的四席";desc="注视星官听故事，捏住灵兽可拿近。选星盘可回小镇或水世界。";
   if(story_seat_>=0&&story_remaining_>0){
    static constexpr const char* seats[]={"亢金龙 · 东方青龙","虚日鼠 · 北方玄武","娄金狗 · 西方白虎","室火猪 · 北方玄武"};
    static constexpr const char* tales[]={"小雷音寺里，龙角帮悟空脱离金铙。","虚、室同属北方，虚宿在归航图上辨方向。","顺着潮路看向岸边，灯火标出归港的方向。","伙伴回到星位，星光就能沿潮路回到灯塔。"};
    title=seats[story_seat_];desc=tales[story_seat_];
   }break;
  case Phase::StellarConverge:title="每一道回应 · 都有归处";desc="四席已回应，等待归星之钥出现。";break;
  case Phase::StellarKey:title="把这场归航留在掌心";desc="看着归星之钥，等待光环走满。";break;
  case Phase::StellarKeepsake:title="山河入寸 · 星辰有归";desc="观察归航纪念，片刻后可返回小镇。";break;
  case Phase::StellarFinale:title="世界归航 · 光也回到家";desc="可返回小镇，也可选择星庭重新苏醒。";break;
  case Phase::StellarReturn:title="星光沿潮路回到灯塔";desc=town_lit_?"小镇正在重新亮起。":"小镇正在重新显现。";break;
  }
  if(state_.paused){title="已暂停 · "+title;desc="看向空处，右手长捏恢复。";}
  if(!ReadyForPhase()||(p==Phase::Entry&&!ready_[1]))desc=p==Phase::Entry?(failed_[1]?"选择入口后可重试水世界。":"正在载入水世界"):"高清资源载入中，请稍候。";
  if(!message_.empty())desc=message_;
  if(p==Phase::Reality&&!mr_live_&&!mr_failure_text_.empty())desc=mr_failure_text_+"。\n可在更多操作中重试现实透视。";
  if(!ReadyForPhase()&&p!=Phase::Town&&p!=Phase::StellarLoading)desc=failure?"当前场景未载入，可重试或返回。":"正在恢复场景，载入后继续上次进度。";
  if(state_.paused)desc="看向空处，右手长捏恢复。";
  else if(failure)desc=ReadyForPhase()?"水世界未载入，可重试或取消航线。":"当前场景未载入，可就地重试。";
  if(scene_menu_){const char* names[]={"奇幻小镇","赛博水世界","归航天宫"};title="切换场景";desc=std::string("当前位置：")+names[int(Tabletop::CurrentDestination(state_))]+"\n从下方选择目的地。";}
  if(view_menu_){title="视角调整 · 主体观察";desc=std::string("当前尺寸：")+Tabletop::ScreenSizeLabel(scene_size_.Index())+(pinned_?"\n桌面已固定，可旋转或选择尺寸。":"\n可旋转、升降或选择尺寸。");}
  if(guide_>=0){static const char* t[]={"操作指南  1 / 4 · 选择","操作指南  2 / 4 · 桌面与视角","操作指南  3 / 4 · 探索海域","操作指南  4 / 4 · 返回与存档"};static const char* d[]={"注视场景里的灯塔、伙伴或星宿即可触发。\n菜单：看住按钮或捏一下即可执行，手柄用扳机。","在空处捏住，左右拖动可旋转场景。\n整体尺寸只在「视角调整」选择固定档位。","手指向大鲸并捏住移动；拖回发光原位圈松手归位。\n放在别处会留在那里，单独摆放不影响全局。","在桌边航标上，直接选择小镇、水世界或天宫。\n看住或捏一下路线；「返上一站」可回到来处。"};title=t[guide_];desc=d[guide_];}
  if(desk_.mode){title=desk_.owner>=0?"正在移动 · 松手固定":"桌面摆放 · 等待捏住";desc=desk_.owner>=0?"把四角标记对准真实桌面后松手。\n如需中断，看住或捏一下「取消摆放」。":"先张开手，看向桌面空处，捏住移动。\n使用手柄时，握住侧握把移动。";}
  if(confirmation_open_){title="请确认本次操作";switch(confirmation_event_.act){
   case Act::ExitApp:desc="将保存当前进度，关闭应用并返回系统。\n如手中有实体模型，请先放稳。";break;
   case Act::StarsReturn:desc="将离开星庭，返回微缩小镇。";break;
   case Act::ExitOcean:desc=state_.phase>=Phase::Taken?"请先把手中实体放稳，再返回小镇。\n已完成的实体交接会保留。":"返回小镇后，可以继续水世界的探索。";break;
   case Act::Align:desc="请确认已看清预置实体、双手和桌沿。\n确认后隐藏数字模型，方便手动取物。";break;
   case Act::Take:desc=state_.real?"请确认你已经手动取出实体模型。":"当前为演练，确认仅推进演练流程。";break;
   case Act::Reset:desc="将从小镇重新开始，覆盖当前剧情进度。\n桌面摆放会保留。";break;
   case Act::Continue:desc="请确认双手与模型已离开取物区。";break;
   default:desc="请确认实体模型已放稳、双手已空出。";break;}}
  if(!confirmation_open_&&guide_<0&&!desk_.mode&&!state_.paused&&!failure){if(p==Phase::StellarFinale)desc="看空处，左手长捏返回小镇。";}
  std::string caption=desc.empty()?title:desc;
  if(!SceneModal()){
  if(p==Phase::Awakening)caption=desc="灯光正在扫过整座小镇";
  if(p==Phase::Entry&&entry_intent_.pending<0)caption=desc="灯光已完整横扫；注视灯塔进入水世界";
  if(entry_intent_.pending==int(Act::Enter)||entry_intent_.pending==int(Act::ReenterOcean))caption="已选择进入 · 水世界载入中";
  if(p==Phase::Reality){caption=!mr_live_?"现实透视未就绪，注视模型重试":!state_.aligned?"注视完整模型，显露真实桌面":ready_[2]?"拿起实物后，注视钥匙或短捏一次":"拿起实物后，短捏一次";}
  if(retreat_.Active())caption=desc="潮路退去 · 正在回港";
  if(destination_pending_>=0&&Tabletop::CurrentDestination(state_)==Tabletop::Destination::Town&&!retreat_.Active()&&p!=Phase::Awakening)caption="已选定目的地 · 等待场景就绪";
  if(marine_owner_>=0)caption=return_dock_.near?"已对准原位 · 松手归位":"捏住移动 · 放回发光圈内松手归位";
  else if(whale_aim_&&message_.empty())caption="手指向大鲸 · 捏合并拉近";
  else if(hover_id_>=250&&hover_id_<266&&message_.empty())caption=released_look_.id==hover_id_?"已放好 · 移开视线再看可召回":"看住即可召回 · 捏住可重新摆放";
  else if(hover_id_>=Tabletop::StarFocusId&&hover_id_<Tabletop::StarFocusId+4)caption="看住，或看着短捏，听星宿的故事";
  if(failure||state_.paused)caption=state_.paused?"已暂停，可选择继续体验":ReadyForPhase()?"水世界未载入 · 可重试":"当前场景未载入 · 可重试";
  }
  auto nl=caption.find('\n');if(nl!=std::string::npos)caption.resize(nl);
  if(Tabletop::Instrument::Settled(p)&&!retreat_.Active())instrument_theme_=int(Tabletop::CurrentDestination(state_));
  if(Tabletop::Instrument::Settled(p)&&!failure&&message_.empty()&&marine_owner_<0&&!whale_aim_&&story_seat_<0&&!(hover_id_>=250&&hover_id_<266)&&!state_.paused&&destination_pending_<0&&entry_intent_.pending<0&&!retreat_.Active()){
   const char* atlas[]={"灯塔路牌 · 奇幻小镇","潮汐舵台 · 赛博水世界","星轨罗盘 · 归航天宫"};
   if(p!=Phase::Explore||!group_recall_.active)caption=atlas[instrument_theme_];
  }
  panel_->SetInstrumentTheme(FullTools()?-1:instrument_theme_);
  panel_->SetSceneCaption(FullTools()?"":caption);panel_->UpdateText(status_id_,title.c_str());panel_->UpdateText(desc_id_,desc.c_str());
  const char* helper=confirmation_open_?"看空处：右手长捏确认，左手长捏取消。":desk_.mode?"松手固定 · 跟踪中断会撤销这次拖动。":guide_==0?"拖面板请捏住顶部把手。":guide_==1?"抓住动物只能移动该动物，整体尺寸保持不变。":guide_==2?"捏住动物近看，拖回发光原位圈松手归位。":guide_==3?"找不到航标：看住左手掌，或按手柄菜单键。":state_.paused?"在空处右手长捏可继续体验。":"注视主体触发 · 空处左右捏拖旋转。";panel_->UpdateText(help_id_,panel_controls_&&!SceneModal()?"":helper);
  std::string status=!journal_.Healthy()?"进度保存失败 · 请检查设备存储空间":!mr_live_?(mr_failure_text_.empty()?"MR 未接入 · 可重试现实透视":"MR · "+mr_failure_text_):desk_.mode?"摆放模式":pinned_?(localized_&&anchor_key_!="-"?"桌面已定位 · 已保存空间锚点":anchor_.usable&&(anchor_.want||anchor_.job!=Tabletop::DeskAnchor::Idle)?"桌面已固定 · 正在定位":resume_fallback_&&!localized_?"进度已恢复 · 请重新摆放桌面":"桌面已固定 · 本次空间内有效"):"空处右手长捏摆放 · 看左手掌可唤出指南";panel_->UpdateText(stage_id_,panel_controls_&&!SceneModal()?"":status.c_str());
  for(auto& b:buttons_){auto a=b.e.act;auto control=FullTools()?Tabletop::DualLayout(UIContext(),a,b.e.index,guide_,desk_.mode,placed_,pinned_,panel_controls_):Tabletop::Instrument::Layout(UIContext(),a,b.e.index);bool show=control.visible;auto rect=control.rect;
   b.visible=show;b.x=rect.x;b.y=rect.y;b.w=rect.w;b.h=rect.h;
   panel_->SetComponentPos(b.component,show?b.x:-10000,show?b.y:-10000);panel_->SetComponentSize(b.component,b.w,b.h);
   const char* label=a==Act::Environment?(wide_environment_?"环境：环绕":"环境：轻透"):a==Act::MusicLevel?(sound_mix_.music==2?"配乐：正常":sound_mix_.music==1?"配乐：柔和":"配乐：关闭"):a==Act::EffectsLevel?(sound_mix_.effects==2?"音效：正常":sound_mix_.effects==1?"音效：柔和":"音效：关闭"):a==Act::VoiceGuide?(voice_choice_==2?"语音：女声":voice_choice_==1?"语音：男声":"语音：关闭"):a==Act::Tools?(panel_controls_?"收起菜单":"更多操作"):!FullTools()&&a==Act::PreviousScene?"返上一站":!FullTools()&&a==Act::SceneDestination?(b.e.index==0?"返回小镇":b.e.index==1?"去水世界":"去天宫"):a==Act::Return&&group_recall_.active?"正在游回归位…":a==Act::Recenter&&desk_.mode?"先将模型移到面前":a==Act::Cancel&&confirmation_open_?"取消":a==Act::Cancel&&desk_.mode?"取消摆放":a==Act::Cancel&&!SceneModal()?"取消切换":a==Act::SceneDestination&&b.e.index==1&&ocean_visit_?"继续赛博水世界":a==Act::SceneDestination&&b.e.index==2&&star_visit_?"继续归航天宫":a==Act::Place&&pinned_?"重新摆放桌面":a==Act::Recenter&&pinned_?"找回操作面板":b.e.act==Act::Confirm&&confirmation_event_.act==Act::ExitApp?"确认退出应用":b.e.act==Act::Confirm&&confirmation_event_.act==Act::ExitOcean?"确认返回小镇":b.e.act==Act::Wake&&entry_intent_.pending==int(Act::Wake)?"已选择点灯 · 小镇载入中":(a==Act::Enter||a==Act::ReenterOcean)&&entry_intent_.pending==int(a)?"已选择进入 · 水世界载入中":(a==Act::Enter||a==Act::ReenterOcean)&&!ready_[1]?(failed_[1]?"重新载入水世界":"进入水世界 · 正在载入"):b.e.act==Act::Pause?(state_.paused?"继续体验":"暂停体验"):b.e.act==Act::ViewMenu?(view_menu_?"返回场景操作":"视角调整"):b.e.act==Act::Take&&!state_.real?"确认演练取物":b.label.c_str();panel_->UpdateText(b.component,label);
  }
 }

 static constexpr int SceneDirect=-18;Tabletop::PickupTap pickup_taps_[2];float pickup_after_=0;int locked_id_=-1;XrVector3f locked_point_{};Tabletop::GazeTap gaze_tap_[2];Tabletop::PanelDwell panel_gaze_;Tabletop::SharedFixation shared_fixation_;Tabletop::InteractionOwnership ownership_;Tabletop::TakeoverDrag takeover_motion_[4];
 bool panel_controls_=false,scene_menu_=false;
 bool town_lit_=false,physical_visit_done_=false,restoring_ocean_=false,restoring_star_=false;
 Tabletop::SceneTrail scene_trail_;int destination_pending_=-1;std::optional<Tabletop::State> ocean_visit_,star_visit_;
 std::optional<Tabletop::Marine::Placement> ocean_placement_;
 Tabletop::OceanExhibit ocean_exhibit_;Tabletop::OceanPlay ocean_play_;Tabletop::GroupRecall ocean_recall_;float hint_until_=10.f;Tabletop::SceneHold scene_hold_[2];XrVector3f hold_origin_[2]{};
 Tabletop::SceneSize scene_size_;
 Tabletop::State state_;Tabletop::Attention attention_;Tabletop::Audio audio_;Tabletop::SoundMix sound_mix_;Tabletop::VoiceGuide voice_guide_;Tabletop::AndroidNarration narration_;float next_voice_status_=0;bool narrating_=false;int voice_choice_=1;Tabletop::PinchRecognizer pinch_[2];Tabletop::GripClutch controller_clutch_[2],trigger_clutch_[2];Tabletop::StableRay eye_ray_,head_ray_,hand_rays_[2];Tabletop::DragIntent drag_intent_[2];Tabletop::EntryIntent entry_intent_;std::unique_ptr<Tabletop::Marine> marine_;
 bool returned_from_ocean_=false,spoken_panel_=false;std::array<bool,2> spoken_grab_{};
 Tabletop::OceanExhibit exhibit_;
 Tabletop::OceanPlay play_;
 struct PlayMeshes{std::shared_ptr<Mesh> crystal,ring,complete;};
 std::array<std::array<PlayMeshes,Tabletop::PlaySlots>,3> play_meshes_;
 std::array<std::shared_ptr<Mesh>,3> play_wave_;
 std::array<std::shared_ptr<Mesh>,12> play_sparks_;
 std::array<std::shared_ptr<Mesh>,16> ocean_motes_;
 std::array<std::shared_ptr<Mesh>,6> stellar_clouds_;
 std::array<std::shared_ptr<Mesh>,3> stellar_lanterns_;
 std::array<std::array<std::shared_ptr<Mesh>,2>,3> exhibit_rings_;
 std::array<std::shared_ptr<Mesh>,3> exhibit_life_;
 std::array<std::array<std::shared_ptr<GltfModel>,4>,5> scenery_models_;
 std::array<std::array<std::shared_ptr<Mesh>,2>,3> immersive_layers_;
 Tabletop::Horizon::Grade horizon_grade_;bool wide_environment_=true;
 std::function<void()> scenery_pending_;int scenery_loading_=-1;
 std::array<bool,5> scenery_failed_{};std::array<Tabletop::AssetReveal,5> scenery_reveal_{};std::array<float,5> scenery_fade_{};
 int story_seat_=-1;float story_remaining_=0;
 Tabletop::RoomScenery room_scenery_;Tabletop::OceanRetreat retreat_;float retreat_exhibit_=0,frame_alpha_=0;
 std::optional<Tabletop::State> star_departure_;Tabletop::ScenePresence star_return_from_{};
 std::array<std::unique_ptr<Tabletop::Animation>,8> animations_;
 std::array<std::shared_ptr<GltfModel>,8> models_;std::array<bool,8> ready_{};std::array<std::vector<std::string>,8> names_;std::array<std::vector<std::vector<int>>,8> children_;
 std::array<UiSafe::BoundsCache,8> protected_cache_;Hi3dPerf::Recorder profiler_;
 std::array<std::atomic<double>,8> load_cpu_ms_{};std::array<std::atomic<size_t>,8> load_bytes_{};
 std::array<double,8> load_gpu_ms_{},load_gpu_peak_ms_{};
 bool resume_idle_after_focus_=false;float placement_tracking_seconds_=0;bool mr_live_=false,mr_attempted_=false,exit_requested_=false;bool audio_started_cue_=false;unsigned homecoming_audio_step_=0;
 std::function<void()> pending_;int pending_slot_=-1,retry_slot_=-1;std::array<bool,8> failed_{};bool stars_requested_=false;
 std::array<std::shared_ptr<Mesh>,8> desk_marks_;std::shared_ptr<Mesh> cursor_,assembly_frame_,return_marker_;std::array<std::shared_ptr<Mesh>,24> gaze_progress_;std::array<std::shared_ptr<Mesh>,2> hand_mark_;std::array<std::shared_ptr<Mesh>,28> stars_;std::array<std::shared_ptr<Mesh>,4> proxies_;
 std::array<std::shared_ptr<Mesh>,3> instrument_shell_;int instrument_theme_=0;bool compact_manual_=false;XrVector3f instrument_anchor_{};
 bool panel_visible_=true,panel_manual_=false,panel_full_=false;UiSafe::Footprint panel_footprint_=Tabletop::PanelFootprint(false);std::optional<XrPosef> compact_dock_;std::vector<UiSafe::Box> panel_protected_scene_;std::array<XrVector3f,2> panel_eyes_{};UiSafe::Placement panel_layout_;std::shared_ptr<GuiWindow> panel_;std::shared_ptr<GuiPlane> panel_plane_;int status_id_=-1,stage_id_=-1,input_id_=-1,desc_id_=-1,help_id_=-1;std::vector<Button> buttons_;
 Tabletop::GraspFrame grasp_frame_;Tabletop::CarryStream carry_stream_;Tabletop::Art::FocusLight ocean_focus_light_;int carry_limited_=0,carry_gaps_=0;Tabletop::ReleasedLook released_look_;Tabletop::ReturnDock return_dock_;float return_radius_=.04f;Tabletop::GroupRecall group_recall_;
 struct StellarInspection{XrVector3f offset{},target{};Tabletop::V4 turn{0,0,0,1},targetTurn{0,0,0,1};float motion=0;bool placed=false;Tabletop::Contact::Trail trail;Tabletop::Contact::BlockedReturn stalled;};
 std::array<StellarInspection,4> stellar_inspect_{},stellar_visit_placement_{};int stellar_held_=-1;
 int marine_owner_=-1,panel_drag_hand_=-1,glow_target_=-1;bool marine_release_frame_=false,whale_aim_=false;Tabletop::DockDrag panel_drag_;Tabletop::CarryStream panel_drag_stream_;float glow_focus_=0,glow_until_=0,marine_regrab_until_=0;XrQuaternionf marine_wrist_{0,0,0,1};bool marine_wrist_valid_=false;
 std::shared_ptr<Passthrough> passthrough_;
 PFN_xrCreateHandTrackerEXT create_hand_=nullptr;PFN_xrLocateHandJointsEXT locate_hand_=nullptr;PFN_xrDestroyHandTrackerEXT destroy_hand_=nullptr;XrHandTrackerEXT hand_trackers_[2]{XR_NULL_HANDLE,XR_NULL_HANDLE};
 std::string storage_,message_,mr_failure_text_;std::mutex event_mutex_;std::vector<Event> events_;bool placed_=false,was_focused_=false,audio_ok_=false,dual_=false,hovered_crab_=false;
 std::array<XrVector3f,4> response_viewer_{};std::array<bool,4> response_viewer_valid_{};
 bool grab_hand_[2]{},ui_pinch_[2]{},last_trigger_[2]{},last_grip_[2]{};bool confirmation_open_=false,view_menu_=false;Event confirmation_event_{Act::Reset};int gaze_source_=-1,hover_id_=-1;float view_elevation_=0;std::array<bool,2> grabbed_{};std::array<XrVector3f,2> grab_pos_{};std::array<float,2> grab_speed_{},last_move_{};uint32_t last_buttons_=0;
 float last_hand_retry_=0,input_time_=0,base_yaw_=0,yaw_=0,clock_=0,ui_clock_=0,spin_=0,claw_=0;XrVector3f center_{0,.8f,-.9f},origin_{0,.8f,-.9f};XrPosef panel_pose_{{0,0,0,1},{-.76f,0,-1.4f}};
 std::chrono::steady_clock::time_point last_;
};
void android_main(struct android_app* app){auto c=std::make_shared<Configurations>();c->target_refresh_rate="72";auto world=std::make_shared<TabletopWorld>(c);world->Run(app);}
