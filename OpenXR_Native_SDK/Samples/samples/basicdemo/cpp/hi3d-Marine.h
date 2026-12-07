#pragma once
#include "hi3d-Animation.h"
#include "hi3d-MarineTargets.h"
#include "hi3d-UiProtection.h"
#include "hi3d-Contact.h"
#include <cstdint>
namespace Tabletop {
class Marine {
public:
 struct Track {uint32_t kind,index,count,frames;std::vector<uint32_t> nodes;std::vector<float> data;};
 std::vector<Pose> transitionStart;
 void BeginHomecoming(const Animation& a){transitionStart=a.current;lastPose=-1;}
 std::vector<Track> tracks;uint32_t fps=60;
 mutable int lastPose=-1;mutable float lastTime=-1;float lastRenderLife=-1;
 // Root nodes keep skin and tentacle animation intact while the whole animal is held.
 static constexpr int PickNodes[12]={31,290,362,364,366,368,370,393,398,408,418,428};
 static constexpr int PickBounds[12]={0,81,82,83,84,85,86,87,88,89,90,91};
 static constexpr int PrimaryWhale=9;
 std::array<V4,12> displacement{},desired{},reference{};
 std::array<V4,12> rotation{},desiredRotation{};
 static constexpr V4 Identity{0,0,0,1};std::array<int,12> returnStage{};int held=-1;float life=0;std::array<bool,12> placed{};
 std::array<float,12> inspectionMotion{};
 std::array<Contact::Trail,12> trails{};std::array<Contact::Vec,12> restShift{};std::array<bool,12> limited{};bool quietFrame=false;
 std::array<uint64_t,12> touched{};uint64_t sequence=0;
 std::array<Contact::BlockedReturn,12> stalled{};int blockedActor=-1;
 struct Placement {
  std::array<V4,12> displacement,desired,rotation,desiredRotation;
  std::array<int,12> returnStage;std::array<bool,12> placed;
  std::array<Contact::Trail,12> trails;std::array<uint64_t,12> touched;uint64_t sequence;
 };
 Placement SavePlacement()const{return {displacement,desired,rotation,desiredRotation,returnStage,placed,trails,touched,sequence};}
 void RestorePlacement(Placement data){displacement=data.displacement;desired=data.desired;rotation=data.rotation;desiredRotation=data.desiredRotation;returnStage=data.returnStage;placed=data.placed;trails=std::move(data.trails);touched=data.touched;sequence=data.sequence;stalled={};blockedActor=-1;lastPose=-1;}
 static OceanMeta::Bounds Envelope(int actor){auto bounds=MarineTargets[PickBounds[actor]];if(actor==0){bounds.sx+=.004f;bounds.sy+=.006f;bounds.sz+=.004f;}return bounds;}
 Contact::Box Body(int actor)const{auto box=Contact::Shape(Envelope(actor));if(quietFrame)box.center=Contact::Add(box.center,restShift[actor]);return box;}
 Contact::Motion Current(int actor)const{return {{displacement[actor][0],displacement[actor][1],displacement[actor][2]},rotation[actor]};}
 template<class Emit> void Obstacles(int actor,Emit emit)const{auto seat=Body(actor);auto anchored=[&](Contact::Box solid){Contact::RestPocket(seat,solid,emit);};for(const auto& solid:Contact::OceanSolids)anchored(solid);for(int fish=0;fish<80;++fish)anchored(quietFrame?Contact::RestFish[fish]:Contact::Shape(MarineTargets[fish+1]));for(int other=0;other<12;++other)if(other!=actor){auto motion=Current(other);auto solid=Contact::At(Body(other),motion);if(motion.offset==Contact::Vec{}&&motion.turn==Identity)anchored(solid);else emit(solid);}}
 int LastAway(uint16_t skip=0)const{int last=-1;for(int actor=0;actor<12;++actor){if(skip&(1u<<actor))continue;auto now=Current(actor);if(Contact::Length(now.offset)<.00015f&&Contact::Arc(now.turn,Identity)<.002f)continue;if(last<0||touched[actor]>touched[last])last=actor;}return last;}
 std::array<std::array<int,37>,4> planktonJoints{};
 bool planktonBound=false;
 bool BindPlankton(const std::vector<std::string>& names){
  auto index=[&](const std::string& name){auto it=std::find(names.begin(),names.end(),name);return it==names.end()?-1:int(it-names.begin());};
  for(int i=0;i<4;++i){auto prefix="Plankton_Jelly_"+std::to_string(i);auto& ids=planktonJoints[i];ids[0]=index(prefix+"_Bell");
   for(int j=1;j<=9;++j)for(int k=1;k<=4;++k)ids[1+(j-1)*4+k-1]=index(prefix+"_Tentacle0"+std::to_string(j)+"_"+std::to_string(k));
   if(std::any_of(ids.begin(),ids.end(),[](int id){return id<0;})){planktonBound=false;return false;}}
  return planktonBound=true;
 }
 bool Grab(int i){if(i<0||i>=12||held>=0)return false;
  held=i;touched[i]=++sequence;returnStage[i]=0;placed[i]=false;desired[i]=displacement[i];desiredRotation[i]=rotation[i];return true;
 }
 void Carry(V4 p,V4 q=Identity){if(held<0)return;desired[held][0]=std::clamp(p[0],-1.10f,1.10f);desired[held][1]=std::clamp(p[1],0.f,.85f);desired[held][2]=std::clamp(p[2],-1.10f,1.10f);desiredRotation[held]=q;}
 bool IsPlaced(int i)const{return i>=0&&i<12&&placed[i]&&held!=i;}
 void Recall(int i){if(i<0||i>=12||i==held)return;stalled[i]={};placed[i]=false;returnStage[i]=1;desiredRotation[i]=Identity;}
 void Release(bool keep=false){if(held<0)return;int i=held;held=-1;
  if(keep){placed[i]=true;returnStage[i]=0;desired[i]=displacement[i];desiredRotation[i]=rotation[i];}
  else Recall(i);
 }
 void ResetInteraction(){held=-1;for(auto& trail:trails)trail.points.clear();limited.fill(false);for(auto& p:displacement)p={};for(auto& p:desired)p={};returnStage.fill(0);placed.fill(false);rotation.fill(Identity);desiredRotation.fill(Identity);inspectionMotion.fill(0);}
 void StepInteraction(float dt,bool exploring,const Contact::Box* viewer=nullptr){if(!exploring){ResetInteraction();return;}if(!(dt>0))return;dt=std::clamp(dt,0.f,.08f);life+=dt;for(int i=0;i<12;++i){
   const float active=i==held?1.f:returnStage[i]?.55f:0.f;
   inspectionMotion[i]+=(active-inspectionMotion[i])*(1-std::exp(-dt*7.f));
   if(i!=held&&!returnStage[i])continue;
   if(i!=held&&returnStage[i]&&trails[i].points.empty()&&!placed[i]){
   if(returnStage[i]==1){desired[i]={displacement[i][0],std::max(.085f,displacement[i][1]),displacement[i][2],0};if(displacement[i][1]>=.08f)returnStage[i]=2;}
   else if(returnStage[i]==2){desired[i]={0,.085f,0,0};if(std::abs(displacement[i][0])+std::abs(displacement[i][2])<.008f)returnStage[i]=3;}
   else desired[i]={};} // Finish only at the common position AND rotation tolerance below.
   float k=1-std::exp(-dt*(i==held?10.f:5.0f));const auto before=Current(i);auto candidate=before;for(int axis=0;axis<3;++axis)candidate.offset[axis]+=(desired[i][axis]-candidate.offset[axis])*k;candidate.turn=Interpolate(before.turn,desiredRotation[i],k,true);
   if(i!=held&&!trails[i].points.empty())candidate=trails[i].Next(before,dt,.54f);
   if(candidate.offset==before.offset&&candidate.turn==before.turn&&i==held){limited[i]=false;continue;}
   auto after=Contact::Resolve(Body(i),before,candidate,[&](auto emit){Obstacles(i,emit);if(viewer)emit(*viewer);},limited[i],[&](Contact::Motion mark){if(i==held)trails[i].Record(before,mark,.005f);});
   displacement[i]={after.offset[0],after.offset[1],after.offset[2],0};rotation[i]=after.turn;
   if(i!=held&&returnStage[i]&&stalled[i].Step(limited[i],before,after,dt,.00005f)){returnStage[i]=0;placed[i]=true;blockedActor=i;}
   if(i!=held&&Contact::Length(after.offset)<.00015f&&Contact::Arc(after.turn,Identity)<.002f){returnStage[i]=0;desired[i]=displacement[i]={};rotation[i]=desiredRotation[i]=Identity;trails[i].points.clear();}
  }}
 explicit Marine(const std::vector<uint8_t>& b){size_t pos=0;auto u=[&](){if(pos+4>b.size())throw std::runtime_error("Truncated marine motion");uint32_t v;memcpy(&v,b.data()+pos,4);pos+=4;return v;};if(b.size()<16||memcmp(b.data(),"H069",4))throw std::runtime_error("Marine motion header");pos=4;auto version=u();fps=u();auto n=u();if(!((version==1&&fps==60&&n==5)||(version==2&&fps==30&&n==1)))throw std::runtime_error("Marine layout");for(uint32_t i=0;i<n;i++){Track t;t.kind=u();t.index=u();t.count=u();t.frames=u();if(!t.count||t.count>1000||t.frames<2||t.frames>1800||(version==2&&(t.kind!=1||t.frames!=601)))throw std::runtime_error("Marine bounds");for(uint32_t j=0;j<t.count;j++)t.nodes.push_back(u());size_t size=size_t(t.frames)*t.count*11;if(pos+size*4>b.size())throw std::runtime_error("Marine samples");t.data.resize(size);memcpy(t.data.data(),b.data()+pos,size*4);pos+=size*4;for(float x:t.data)if(!std::isfinite(x))throw std::runtime_error("Marine nonfinite sample");tracks.push_back(std::move(t));}if(pos!=b.size())throw std::runtime_error("Marine trailing data");ResetInteraction();
  for(const auto& t:tracks)if(t.kind==1)for(size_t n=0;n<t.nodes.size();++n)for(int i=0;i<12;++i)if(t.nodes[n]==static_cast<uint32_t>(PickNodes[i]))for(int k=0;k<3;++k)reference[i][k]=t.data[n*11+k];}
 void Sample(const Track& t,float seconds,Animation& a)const{
  float f=std::clamp(seconds*fps,0.f,float(t.frames-1));size_t lo=size_t(f),hi=std::min<size_t>(t.frames-1,lo+1);float k=f-lo;
  for(size_t j=0;j<t.count;++j){auto id=t.nodes[j];if(id>=a.current.size())throw std::runtime_error("Marine node mismatch");auto l=t.data.data()+(lo*t.count+j)*11,h=t.data.data()+(hi*t.count+j)*11;auto& p=a.current[id];p.p=Interpolate({l[0],l[1],l[2],0},{h[0],h[1],h[2],0},k,false);p.q=Interpolate({l[3],l[4],l[5],l[6]},{h[3],h[4],h[5],h[6]},k,true);p.s=Interpolate({l[7],l[8],l[9],0},{h[7],h[8],h[9],0},k,false);}
 }
 void ApplyPose(const State& s,Animation& a)const{
  a.current=a.bind;
  if(s.phase==Phase::Entering||s.phase==Phase::Explore||s.phase==Phase::Homecoming){
   for(const auto& t:tracks)if(t.kind==1)Sample(t,s.phase==Phase::Homecoming?s.elapsed:0,a);
  }
 }
 void ApplyPlankton(Animation& a,float clock,float flow=0,float idle=1)const{
  if(!planktonBound)return;
  for(int i=0;i<4;++i){const auto& ids=planktonJoints[i];const float amount=.14f*idle+inspectionMotion[i+3]*.70f+flow*.33f;
   if(amount<.001f)continue;
   const float phase=clock*(2.5f+i*.21f)+i*1.44f, pulse=amount*std::sin(phase);
   auto& bell=a.current[ids[0]];bell.s[0]*=1+.048f*pulse;bell.s[1]*=1-.065f*pulse;bell.s[2]*=1+.048f*pulse;
   for(int chain=0;chain<9;++chain)for(int joint=0;joint<4;++joint){const float wave=phase-.63f*joint+.68f*chain;
    BendJoint(a.current[ids[1+chain*4+joint]],amount*(.027f+.017f*joint)*std::sin(wave),amount*(.033f+.018f*joint)*std::cos(wave));}
  }
 }
 void ApplyInspectionMotion(Animation& animation,bool quiet=false)const{
  auto bend=[&](int node,float pitch,float roll){if(node<int(animation.current.size())&&!animation.matrix[node])BendJoint(animation.current[node],pitch,roll);};
  if(const float amount=inspectionMotion[0];amount>.001f){
   const float phase=life*4.7f;
   for(int leg=0;leg<6;++leg){const float wave=std::sin(phase+leg*1.63f);bend(17+leg*2,.16f*wave*amount,.04f*amount);bend(16+leg*2,-.10f*wave*amount,0);}
   bend(12,0,.18f*amount*std::sin(phase*.6f));bend(14,0,-.18f*amount*std::sin(phase*.6f+.8f));
  }
  for(int actor=1;actor<=2;++actor){const float amount=inspectionMotion[actor];if(amount<=.001f)continue;
   const int bell=PickNodes[actor]-3;
   if(bell>=int(animation.current.size()))continue;
   const float phase=life*3.15f+actor*.71f,pulse=std::sin(phase);
   auto& dome=animation.current[bell];dome.s[0]*=1+.055f*pulse*amount;dome.s[1]*=1-.035f*pulse*amount;dome.s[2]*=1+.055f*pulse*amount;
   for(int chain=0;chain<17;++chain)for(int joint=0;joint<4;++joint){
    const float wave=phase-.53f*joint+.37f*chain;
    bend(bell-1-chain*4-joint,amount*(.045f+.024f*joint)*std::sin(wave),amount*.042f*std::cos(wave));
   }
  }
  ApplyPlankton(animation,life,0,quiet?0:1);
  for(int actor=7;actor<=8;++actor)if(inspectionMotion[actor]>.001f)
   bend(PickNodes[actor]-4,.34f*inspectionMotion[actor]*std::sin(life*6.f),.13f*inspectionMotion[actor]*std::sin(life*8.f));
  for(int actor=PrimaryWhale;actor<12;++actor){
   const int root=PickNodes[actor];const float amount=inspectionMotion[actor];
   const float idle=placed[actor]||quiet?0.f:.008f,phase=life*2.5f+actor;
   for(int joint=0;joint<3;++joint)bend(root-5-joint,(idle+amount*(.06f+.024f*joint))*std::sin(phase-.48f*joint),0);
   bend(root-9,0,amount*.12f*std::sin(phase-.4f));bend(root-8,0,-amount*.12f*std::sin(phase-.82f));
  }
 }
 template<class Model> void Update(const State& s,Animation& a,Model& model){
  int pose=s.phase==Phase::Homecoming?1:(s.phase==Phase::Entering||s.phase==Phase::Explore?2:0);
  float time=pose==1?s.elapsed:0;
  if(pose==lastPose&&time==lastTime){if(s.phase!=Phase::Explore&&s.phase!=Phase::Quiet)return;bool displaced=held>=0;for(const auto& p:displacement)for(int c=0;c<3;++c)displaced|=std::abs(p[c])>.0001f;if(!displaced&&life-lastRenderLife<.033f)return;}
  lastPose=pose;lastTime=time;
  lastRenderLife=life;
  ApplyPose(s,a);
  if(s.phase==Phase::Explore||s.phase==Phase::Quiet){for(int i=0;i<12;++i){int node=PickNodes[i];if(node>=int(a.current.size()))continue;auto& pose=a.current[node];auto& p=pose.p;
   const auto b=MarineTargets[PickBounds[i]];XrVector3f arm{b.cx-reference[i][0],b.cy-reference[i][1],b.cz-reference[i][2]};
   auto w=rotation[i];XrQuaternionf turn{w[0],w[1],w[2],w[3]},out{};
   XrVector3f swung=UiSafe::Rotate(turn,arm);
   p[0]+=displacement[i][0]+arm.x-swung.x;p[1]+=displacement[i][1]+arm.y-swung.y;p[2]+=displacement[i][2]+arm.z-swung.z;
   XrQuaternionf before{pose.q[0],pose.q[1],pose.q[2],pose.q[3]};XrQuaternionf_Multiply(&out,&turn,&before);
   pose.q={out.x,out.y,out.z,out.w};
   if(!placed[i]&&held!=i&&(i==1||i==2))p[1]+=.0025f*std::sin(life*2.8f+i);
  }}
  if(s.phase==Phase::Explore||s.phase==Phase::Quiet)ApplyInspectionMotion(a,s.phase==Phase::Quiet);
  if(s.phase==Phase::Explore&&a.current.size()>=589){for(int i=0;i<80;++i){
   float phase=life*(4.1f+.19f*(i%7))+i*1.19f;
   YawJoint(a.current[429+2*i],.021f*std::sin(phase));YawJoint(a.current[430+2*i],.062f*std::sin(phase-.56f));
  }}
  if(s.phase==Phase::Homecoming){const float end=1-Ease((s.elapsed-16.5f)/3.5f), flow=Ease(s.elapsed/.8f)*end;
   ApplyPlankton(a,life+s.elapsed,flow,end);
   constexpr float lead=1.60f;
   if(s.elapsed<lead&&transitionStart.size()==a.current.size()){
    const float u=std::clamp(s.elapsed/lead,0.f,1.f),k=Ease(u);
    for(size_t i=0;i<a.current.size();++i){auto& dest=a.current[i];const auto& start=transitionStart[i];
     dest.p=Interpolate(start.p,dest.p,k,false);dest.q=Interpolate(start.q,dest.q,k,true);dest.s=Interpolate(start.s,dest.s,k,false);}
    for(int i=0;i<12;++i){size_t n=PickNodes[i];if(n>=a.current.size())continue;
     const auto& start=transitionStart[n].p;const auto& nominal=a.bind[n].p;
     const float drift=std::hypot(start[0]-nominal[0],start[2]-nominal[2]);
     a.current[n].p[1]+=std::min(.14f,drift*.055f)*std::pow(std::sin(3.14159265f*u),2.f);
    }
   }else transitionStart.clear();
  }
  // All actors are visible before and throughout return; the old entry fade is not used.
  auto m=model.GetPbrModel(model.GetDefaultGLTFModelHandle());auto& inst=model.GetModelInstance(model.GetDefaultGLTFModelInstanceHandle());inst.Hi3dOpacity.assign(m->GetNodeCount(),1);a.Flush(model);
 }
};
}
