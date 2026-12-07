#pragma once
#include "hi3d-SceneNavigation.h"
#include "hi3d-InteractionTargets.h"
#include <fstream>
#include <iomanip>
#include <fcntl.h>
#include <unistd.h>
#include <cstdint>
namespace Tabletop {
// A confirmed itinerary is durable; an open menu or unfinished physical gesture is not.
struct NavigationSave {
 int previous=-1,origin=-1,target=-1,wait=-1,index=-1;
 static int Id(std::optional<Destination> d){return d?int(*d):-1;}
 static NavigationSave Capture(const SceneTrail& trail,const EntryIntent& entry){return {Id(trail.previous),Id(trail.origin),Id(trail.target),entry.pending,entry.pendingIndex};}
 bool Valid()const{return previous>=-1&&previous<=2&&origin>=-1&&origin<=2&&target>=-1&&target<=2&&((origin<0&&target<0)||(origin>=0&&target>=0&&origin!=target))&&(wait==-1||wait==int(Act::Wake)||wait==int(Act::Enter)||wait==int(Act::ReenterOcean))&&(index==-1||index==PanelWakeIndex);}
 void Restore(const State& s,SceneTrail& trail,int& pending,EntryIntent& entry)const{
  trail={};entry={};pending=-1;if(!Valid())return;
  if(previous>=0)trail.previous=Destination(previous);
  if(origin>=0){if(int(CurrentDestination(s))==target)trail.previous=Destination(origin);else{trail.Begin(Destination(origin),Destination(target));if(target!=int(Destination::Town))pending=target;}}
  if(wait>=0&&EntryIntent::Matches(Act(wait),s.phase))entry.Select(Act(wait),s.phase,{},index);
 }
};
struct ResumeData {State state;float yaw=0,zoom=1;bool pinned=false,userPaused=false;std::string uuid="-";VisitProgress visits;NavigationSave navigation;};
inline bool ValidKey(const std::string& u){return u=="-"||(u.size()==32&&u.find_first_not_of("0123456789abcdef")==std::string::npos);}
struct Journal {
 std::string dir,last;unsigned long long seq=0;
 static uint32_t Sum(const std::string& s){uint32_t h=2166136261u;for(unsigned char c:s)h=(h^c)*16777619u;return h;}
 static std::string Payload(const ResumeData& d){std::ostringstream o;o<<std::setprecision(9)<<d.yaw<<' '<<d.zoom<<' '<<d.pinned<<' '<<d.userPaused<<' '<<d.uuid<<' '<<d.state.Snapshot();if(d.visits.known)o<<'|'<<int(d.visits.townLit)<<int(d.visits.physicalDone)<<'|'<<(d.visits.ocean?d.visits.ocean->Snapshot():"-")<<'|'<<(d.visits.stars?d.visits.stars->Snapshot():"-");if(d.visits.known){const auto& n=d.navigation;o<<'|'<<n.previous<<' '<<n.origin<<' '<<n.target<<' '<<n.wait<<' '<<n.index;}return o.str();}
 static bool DecodeState(const std::string& data,ResumeData& x){
  x.visits={};x.navigation={};
  auto end=data.find('|');if(!x.state.Restore(data.substr(0,end),end!=std::string::npos))return false;if(end==std::string::npos)return true;
  auto next=data.find('|',end+1);if(next==std::string::npos)return false;const auto flags=data.substr(end+1,next-end-1);
  if(flags.size()!=2||flags.find_first_not_of("01")!=std::string::npos)return false;
  auto split=data.find('|',next+1);if(split==std::string::npos)return false;
  const auto pos=data.find('|',split+1);
  const auto ocean=data.substr(next+1,split-next-1),stars=data.substr(split+1,pos==std::string::npos?pos:pos-split-1);State a,b;
  if(pos!=std::string::npos){auto& n=x.navigation;std::istringstream nav(data.substr(pos+1));if(!(nav>>n.previous>>n.origin>>n.target>>n.wait>>n.index)||!n.Valid())return false;nav>>std::ws;if(!nav.eof())return false;}
  if(ocean!="-"&&(!a.Restore(ocean,true)||a.phase<Phase::Explore||a.phase>Phase::Quiet))return false;
  if(stars!="-"&&(!b.Restore(stars,true)||b.phase<Phase::StellarExplore||b.phase>Phase::StellarFinale))return false;
  x.visits={true,flags[0]=='1',flags[1]=='1',ocean=="-"?std::nullopt:std::optional<State>{a},stars=="-"?std::nullopt:std::optional<State>{b}};return true;
 }
 std::string Path(int i)const{return dir+"/hi3d-resume-r15-"+std::to_string(i)+".txt";}
 bool Load(ResumeData& d){seq=0;last.clear();for(int i=0;i<2;++i){std::ifstream f(Path(i));std::string meta,row;unsigned long long n;uint32_t sum;int version;if(!std::getline(f,meta)||!std::getline(f,row)||row.size()>512)continue;std::istringstream m(meta);if(!(m>>version>>n>>sum)||version!=6915||n<=seq||n>1000000000000ULL||sum!=Sum(std::to_string(n)+":"+row))continue;std::istringstream in(row);ResumeData x;if(!(in>>x.yaw>>x.zoom>>x.pinned>>x.userPaused>>x.uuid)||!std::isfinite(x.yaw)||!std::isfinite(x.zoom)||x.zoom<.6f||x.zoom>1.5f||!ValidKey(x.uuid))continue;std::string state;std::getline(in,state);if(!DecodeState(state,x))continue;d=x;seq=n;last=row;}return seq!=0;}
 bool Save(const ResumeData& d){auto row=Payload(d);if(last==row)return true;auto n=seq+1;auto path=Path(n%2),tmp=path+".tmp";auto bytes="6915 "+std::to_string(n)+" "+std::to_string(Sum(std::to_string(n)+":"+row))+"\n"+row+"\n";int fd=open(tmp.c_str(),O_CREAT|O_TRUNC|O_WRONLY,0600);if(fd<0)return false;bool ok=write(fd,bytes.data(),bytes.size())==ssize_t(bytes.size())&&fsync(fd)==0;ok=(close(fd)==0)&&ok;if(!ok||rename(tmp.c_str(),path.c_str())!=0)return false;seq=n;last=row;return true;}
};}
