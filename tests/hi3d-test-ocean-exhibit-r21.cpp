#include "hi3d-OceanBackdrop.h"
#include "hi3d-OceanExhibit.h"
#include "hi3d-InteractionTargets.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Tabletop;

static void write_model(std::ostream& out,const Backdrop::Model& model){
 out<<'[';
 for(size_t index=0;index<model.vertices.size();++index){
  if(index)out<<',';auto& v=model.vertices[index];
  out<<v.position.x<<','<<v.position.y<<','<<v.position.z<<','<<v.color.r<<','<<v.color.g<<','<<v.color.b;
 }
 out<<']';
}

int main(int argc,char** argv){
 assert(argc==2);
 assert(ExhibitAvailable(Phase::Explore,true,true,false,false));
 assert(!ExhibitAvailable(Phase::Explore,true,true,true,false));
 assert(!ExhibitAvailable(Phase::Explore,true,true,false,true));
 assert(!ExhibitAvailable(Phase::Explore,false,true,false,false));
 assert(!ExhibitAvailable(Phase::Explore,true,false,false,false));
 assert(!ExhibitAvailable(Phase::Homecoming,true,true,false,false));
 assert(ExhibitPresence(Phase::Entering,1)==0&&ExhibitPresence(Phase::Entering,OceanEntrySeconds)>.999f);
 assert(ExhibitPresence(Phase::Homecoming,15)==1);
 const float reef=ExhibitPresence(Phase::Quiet,0);assert(reef>.5f&&reef<1);
 assert(ExhibitPresence(Phase::Homecoming,HomecomingSeconds)==reef);
 assert(ExhibitPresence(Phase::StellarLoading,0,1)==reef);
 assert(ExhibitPresence(Phase::StellarEntering,2,.5f)==reef*.5f);
 assert(ExhibitPresence(Phase::StellarReturn,1,.25f)==reef*.25f);
 for(auto phase:{Phase::Revealing,Phase::Reality,Phase::Taken,Phase::StellarExplore})assert(ExhibitPresence(phase,0)==0);

 OceanExhibit display;assert(display.active<0&&display.Discoveries()==0&&display.weight[0]==1);
 const XrPosef pose{{0,0,0,1},{0,0,0}};
 for(int index=0;index<ExhibitCount;++index){
  const auto& target=ExhibitTargets[index];const auto& box=target.bounds;
  auto origin=XrVector3f{0,.52f,1.12f};auto direction=NormalizeRay(UiSafe::Sub({box.cx,box.cy,box.cz},origin));
  float near=100;int selected=-1;XrVector3f point{};
  for(int candidate=0;candidate<ExhibitCount;++candidate){float distance=near;
   if(ModelBoundsTargetHit(origin,direction,pose,{1,1,1},ExhibitTargets[candidate].bounds,.006f,distance,point)){near=distance;selected=candidate;}}
  assert(selected==index);
  assert(target.action==Act::OceanDiscover);
  Attention gaze;int activations=0;for(int frame=0;frame<240;++frame)if(gaze.Update(ExhibitId+index,1,1.f/72)){++activations;assert(display.Trigger(index));}
  assert(activations==1&&display.area==target.area&&display.active==index&&!display.Trigger(index));
  display.Step(.42f);assert(display.Pulse(0)>0&&display.Pulse(1)>=0);
  for(int tick=0;tick<100;++tick)display.Step(.04f);
  assert(display.active<0&&display.weight[int(target.area)]>.999f);
 }
 assert(ExhibitCount==5&&display.Discoveries()==3&&!display.Trigger(-1)&&!display.Trigger(928));
 State story;story.Go(Phase::Explore);assert(!story.Apply(Act::OceanDiscover,0));assert(story.Apply(Act::Return));
 for(int tick=0;tick<1450;++tick)story.Tick(1.f/72,true);
 assert(story.ShowAssemblyFrame());

 auto areas=Backdrop::Build();std::ofstream export_data(argv[1]);assert(export_data);export_data<<'[';
 for(size_t area=0;area<areas.size();++area){if(area)export_data<<',';export_data<<'[';int triangles=0;
  for(const auto* batch:{&areas[area].structure,&areas[area].life}){
   if(batch==&areas[area].life)export_data<<',';
   assert(batch->vertices.size()==batch->indices.size()&&batch->vertices.size()%3==0);
   triangles+=int(batch->vertices.size()/3);
   for(size_t vertex=0;vertex<batch->vertices.size();++vertex){auto& data=batch->vertices[vertex];const auto& p=data.position;
    assert(batch->indices[vertex]==vertex&&std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));
    if(!(p.z<-.86f&&p.z>-2.f&&std::abs(p.x)<1.18f&&p.y>=.008f&&p.y<.96f)){
     std::cerr<<"Area "<<area+1<<" out of bounds: "<<p.x<<','<<p.y<<','<<p.z<<'\n';return 1;}
    assert(data.color.r>=0&&data.color.r<=1&&data.color.g>=0&&data.color.g<=1&&data.color.b>=0&&data.color.b<=1);}
   write_model(export_data,*batch);
  }
  assert(triangles>=700&&triangles<=4300);export_data<<']';std::cout<<"Area "<<area+1<<": "<<triangles<<" triangles in 2 batches\n";
 }export_data<<']';assert(export_data);
 std::cout<<"PASS: five distinct discovery targets, gaze release, three repeatable discoveries, depth envelope, reveal and clean physical handoff.\n";
}
