#include "hi3d-StarContact.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
using namespace Tabletop::Contact;
int main(){int cycles=0;for(float hz:{36.f,72.f,90.f})for(int actor=0;actor<4;++actor){auto body=Shape(StarHome(actor));std::array<Motion,4> actors{};Trail path;
 auto visit=[&](auto emit){VisitStars(actor,[&](int index){return actors[index];},emit);};bool blocked=false;
 for(int tick=0;tick<int(hz*2);++tick){auto before=actors[actor];Motion goal{tick<int(hz)?Vec{2.8f,7.f,2.2f}:Vec{-1.5f,6.f,2.0f},{0,.38941834f,0,.92106099f}};goal.offset=Add(before.offset,Add(goal.offset,before.offset,-1),1-std::exp(-9.f/hz));goal.turn=Interpolate(before.turn,goal.turn,1-std::exp(-9.f/hz),true);auto accepted=Resolve(body,before,goal,visit,blocked,[&](Motion mark){path.Record(before,mark,.07f);});actors[actor]=accepted;auto box=At(body,accepted);visit([&](Box obstacle){if(Overlap(box,obstacle)){float depth=100;for(int axis=0;axis<3;++axis)depth=std::min(depth,box.half[axis]+obstacle.half[axis]-std::abs(box.center[axis]-obstacle.center[axis]));assert(depth<.0001f);}});}
 if(Length(actors[actor].offset)<.40f){std::cerr<<"Star cannot leave perch: "<<actor<<" offset="<<Length(actors[actor].offset)<<"\n";return 2;}
 for(int tick=0;tick<int(hz*16);++tick){auto before=actors[actor];actors[actor]=Resolve(body,before,path.Next(before,1/hz,12.f),visit,blocked);if(Length(actors[actor].offset)<.00011f&&Arc(actors[actor].turn,{0,0,0,1})<.002f)break;}
 if(Length(actors[actor].offset)>.00011f||Arc(actors[actor].turn,{0,0,0,1})>.002f){std::cerr<<"Star recall failed: "<<actor<<" xyz="<<Length(actors[actor].offset)<<"\n";return 3;}++cycles;
 }
 Box animal{{0,0,0},{.05f,.05f,.05f}},neighbor{{.5f,0,0},{.03f,.12f,.1f}};Motion hand{{1,0,0},{0,0,0,1}};bool limited=false;auto waiting=Resolve(animal,hand,{},[&](auto emit){emit(neighbor);},limited);assert(limited&&waiting.offset[0]>.57f);auto finished=Resolve(animal,waiting,{},[](auto){},limited);assert(!limited&&Length(finished.offset)<1e-5f);
 std::cout<<"PASS "<<cycles<<" stellar companion chamber, rotation and return cycles; newly placed neighbor stops reverse motion\n";}
