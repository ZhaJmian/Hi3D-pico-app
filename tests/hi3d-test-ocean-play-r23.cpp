#include "hi3d-OceanPlay.h"
#include "hi3d-Interaction.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <limits>

using namespace Tabletop;
void VerifyGarden(OceanPlay& p){
 p.Start(OceanArea::Garden);auto pos=p.Local(0);p.Step(.05f);assert(PlayDistance2(pos,p.Local(0))>0);
 for(int i:{1,0,2}){assert(p.Hit(i)&&p.Visible(i)&&p.Apply(i)&&p.Marked(i)&&!p.Apply(i));}
 assert(p.won&&p.Count()==3&&p.Sum()==1);p.Start(OceanArea::Garden);assert(p.Count()==0&&p.Sum()==1);
}
void VerifyTrench(OceanPlay& p){
 p.Start(OceanArea::Trench);assert(p.Visible(2)&&!p.Apply(2));
 for(int i:{0,1,2}){assert(p.Apply(i)&&p.Count()==i+1&&p.Marked(i)&&!p.Apply(i));}
 assert(p.won&&p.Sum()==2);
}
void VerifyBeacon(OceanPlay& p){
 auto cell=PlayPlaces[2][0],socket=PlayPlaces[2][1];
 p.Start(OceanArea::Beacon);assert(!p.Apply(1)&&p.Apply(0)&&!p.Apply(0)&&p.Hit(1)&&p.Apply(1)&&p.won&&p.Sum()==3);
 p.Start(OceanArea::Beacon);assert(!p.BeginGrab(0,{0,0,0})&&p.BeginGrab(0,cell));
 assert(!p.Apply(1)&&!p.BeginGrab(1,cell));p.Carry(socket);assert(p.NearSocket()&&p.grab==0);
 assert(p.Release(socket)&&p.Apply(1)&&p.won&&p.Sum()==3);
 p.Start(OceanArea::Beacon);assert(p.BeginGrab(1,cell)&&!p.Release(cell)&&p.Hit(0)&&p.grab<0);
 assert(p.BeginGrab(1,cell));p.Carry(socket);p.Lose(.04f);assert(!p.Release(socket)&&!p.won&&!p.armed);
 assert(p.BeginGrab(1,cell));for(int n=0;n<6;++n)p.Lose(.04f);assert(p.grab<0&&p.Hit(0));
 assert(p.BeginGrab(1,cell));p.Hide();assert(!p.Visible(0)&&p.grab<0&&p.Sum()==3);
}
int main(int argc,char** argv){
 OceanPlay state;assert(!state.Running()&&!state.Apply(0));VerifyGarden(state);VerifyTrench(state);VerifyBeacon(state);
 for(int mode=0;mode<3;++mode){state.Start(OceanArea(mode));for(int i=0;i<PlaySlots;++i)if(state.Visible(i)){
  auto p=state.Local(i);assert(p.y>=.1f&&std::abs(p.x)<=.49f&&p.z>=.39f&&p.z<=.63f);
  auto dot=[](XrVector3f a,XrVector3f b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto ray=[&](XrVector3f p){XrVector3f d{p.x,p.y-.52f,p.z-1.12f};float l=std::sqrt(dot(d,d));return XrVector3f{d.x/l,d.y/l,d.z/l};};
  for(int j=i+1;j<PlaySlots;++j)if(state.Visible(j))assert(dot(ray(p),ray(state.Local(j)))<.93f);
 }}
 Attention a;
 // A moving head/tracked-hand drag is not a selection; fresh dwell is required afterwards.
 for(int n=0;n<80;++n)assert(!a.Update(PlayTargetId,1,.021f,true,.84f));
 for(int n=0;n<39;++n)assert(!a.Update(PlayTargetId,1,.021f,false,.84f));
 bool fired=false;for(int n=0;n<3;++n)fired|=a.Update(PlayTargetId,1,.021f,false,.84f);assert(fired);
 a.Reset();fired=false;for(int n=0;n<60;++n)assert(!a.Update(1000,1,.021f,false,1.65f));
 for(int n=0;n<25;++n)fired=a.Update(1000,1,.021f,false,1.65f)||fired;assert(fired);
 State plot;plot.Go(Phase::Explore);assert(plot.Apply(Act::Return));for(int i=0;i<1490;++i)plot.Tick(1.f/72.f,true);assert(plot.ShowAssemblyFrame());
 if(argc>1){std::ofstream output(argv[1]);assert(output);output<<'[';
  OceanPlay sample;
  for(int mode=0;mode<3;++mode){if(mode)output<<',';sample.Start(OceanArea(mode));sample.Apply(0);output<<'[';
   for(int slot=0;slot<PlaySlots;++slot){if(slot)output<<',';auto p=sample.Local(slot);
    output<<'['<<p.x<<','<<p.y<<','<<p.z<<','<<sample.Radius(slot)<<','<<sample.Visible(slot)<<','<<sample.Hit(slot)<<','<<sample.Marked(slot)<<']';
   }output<<']';
  }output<<']';assert(output);
 }
 std::cout<<"PASS garden, ordered sonar, two-point gaze and two-hand arbitration, direct dock success, release/loss safety, target layout, dwell and optional main story.\n";
}
