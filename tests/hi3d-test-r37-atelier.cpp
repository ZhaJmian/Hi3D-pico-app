#include "hi3d-ArtDirection.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
using namespace Tabletop::Art;
int main(){
 for(float rate:{36.f,72.f,90.f})for(Phase phase:{Phase::Entering,Phase::Homecoming,Phase::StellarEntering,Phase::StellarReturn}){
  State state;state.phase=phase;state.starsFromOcean=true;
  const float duration=phase==Phase::Entering?OceanEntrySeconds:phase==Phase::Homecoming?HomecomingSeconds:phase==Phase::StellarEntering?4.2f:StellarReturnSeconds;
  Cues last{};float previous=0;int accents=0;
  for(int frame=0;frame<=int(std::ceil(duration*rate));++frame){state.elapsed=std::min(duration,frame/rate);auto cue=LightPhrase(state);
   assert(cue.tide>=-.0001f&&cue.tide<=1.0001f&&cue.starlight>=-.0001f&&cue.starlight<=1.0001f);
   assert(std::abs(cue.tide-last.tide)<.06f&&std::abs(cue.starlight-last.starlight)<.09f);
   if(AccentAt(state,previous)!=Accent::None){++accents;assert((phase==Phase::Entering?cue.tide:cue.starlight)>.998f);}
   auto key=KeyColor(VisibleScene(state,true));for(float channel:key)assert(channel>1.f&&channel<1.5f);
   last=cue;previous=state.elapsed;
  }
  assert(std::abs(last.tide)+std::abs(last.starlight)<.0001f);assert(accents==int(phase==Phase::Entering||phase==Phase::StellarEntering));
 }
 State repeat;repeat.phase=Phase::StellarEntering;repeat.starsReplay=true;repeat.starsFromOcean=true;repeat.elapsed=2.72f;
 assert(LightPhrase(repeat).starlight==0&&AccentAt(repeat,2.68f)==Accent::None);
 FocusLight focus;for(int frame=0;frame<60;++frame)focus.Step(9,1,.016f);assert(focus.shown==9&&focus.level>.99f);
 focus.Step(0,.58f,0);assert(focus.shown==9&&focus.level>.99f);
 for(int frame=0;frame<80;++frame){const auto before=focus;focus.Step(0,.58f,.016f);if(before.shown!=focus.shown)assert(before.level<.055f&&focus.level==0);}
 assert(focus.shown==0&&std::abs(focus.level-.58f)<.005f);
 std::cout<<"PASS light phrase continuity, shared sound accent, replay and smooth target handoff\n";
}
