#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-RealityPortal.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-Interaction.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-UiProtection.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-UiProtectionData.h"
#include "../OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-NativeProfile.h"
#include <cassert>
#include <iostream>
using namespace Tabletop;
int main(int argc,char** argv){assert(argc==2);
 auto anchor=PlaceHandoffWindow({0,.8f,-1.12f},{0,1.4f,0},0);assert(std::abs(anchor.position.y-1.03f)<.001f&&std::abs(anchor.position.z+.87f)<.001f&&anchor.orientation.w==1);assert(PortalRadius==.35f);
 for(auto phase:{Phase::Town,Phase::Entry,Phase::Explore,Phase::Reality,Phase::Taken,Phase::Complete})for(bool mr:{false,true})for(bool real:{false,true}){
  State s;s.phase=phase;s.real=real;UiContext c{s,false,false,true,false,true,mr};std::vector<UiRect> buttons;
  for(auto action:{Act::Wake,Act::Enter,Act::Return,Act::Reveal,Act::Align,Act::Take,Act::Continue,Act::RealityRetry,Act::RealityBack,Act::ViewMenu,Act::Pause,Act::Reset,Act::WakeStars}){auto b=Layout(c,action);if(b.visible)buttons.push_back(b.rect);}
  for(int i=0;i<6;++i){auto b=Layout(c,Act::Nudge,i);if(b.visible)buttons.push_back(b.rect);}
  for(size_t i=0;i<buttons.size();++i)for(size_t j=i+1;j<buttons.size();++j)assert(!Overlap(buttons[i],buttons[j]));
  assert(Layout(c,Act::RealityRetry).visible==(!mr||phase==Phase::Reality));
 }
 std::cout<<"PASS MR failure retry across stages, live-image retry, no overlapping action rectangles, fixed metric handoff placement\n";
 Hi3dPerf::Recorder recorder;recorder.Open(argv[1],"macOS offline CPU benchmark; not PICO","CPU bounds workload only",0,0);
 UiSafe::BoundsCache cache;XrPosef pose{{0,0,0,1},{0,.8f,-1.12f}};XrVector3f scale{1,1,1};volatile size_t sink=0;size_t rebuild=0;
 for(int mode=0;mode<2;++mode)for(int i=0;i<361;++i){auto start=Hi3dPerf::Clock::now();
  auto compute=[&](){++rebuild;return UiSafe::ProtectedBoxes(UiSafeData::Models[1],nullptr,pose,scale);};
  if(mode)sink+=cache.Read(0,pose,scale,compute).size();else sink+=compute().size();
  recorder.Frame(start,Hi3dPerf::Ms(Hi3dPerf::Clock::now()-start),mode,true,0);
 }
 assert(rebuild==362);auto before=rebuild;pose.position.x+=.01f;cache.Read(0,pose,scale,[&](){++rebuild;return std::vector<UiSafe::Box>{};});assert(rebuild==before+1);
 cache.Read(1,pose,scale,[&](){++rebuild;return std::vector<UiSafe::Box>{};});assert(rebuild==before+2);scale.x=1.1f;cache.Read(1,pose,scale,[&](){++rebuild;return std::vector<UiSafe::Box>{};});assert(rebuild==before+3);
 recorder.Frame(Hi3dPerf::Clock::now(),0,1,false,0);
 std::cout<<"PASS 361 identical-pose samples rebuild bounds once; pose/animation/scale invalidate; recorder flushed real CPU measurements without inventing XR frame budget\n";
}
