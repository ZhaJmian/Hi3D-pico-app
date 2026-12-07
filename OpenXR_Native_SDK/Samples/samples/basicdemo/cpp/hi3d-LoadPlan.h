#pragma once
#include "hi3d-SceneNavigation.h"
namespace Tabletop {
// Slot 2 is a retired prop. It is deliberately outside the scene dependency graph.
inline constexpr unsigned TownAsset=1u,OceanAsset=2u,StellarAssets=0xf8u;
inline unsigned SceneAssets(Phase p,bool starsFromOcean=false,bool replay=false){
 if(p<=Phase::Entry)return TownAsset;
 if(p==Phase::Entering)return TownAsset|OceanAsset;
 if(p<=Phase::Taken)return OceanAsset;
 if(p<Phase::StellarLoading)return TownAsset;
 if(p==Phase::StellarLoading)return starsFromOcean?OceanAsset:TownAsset;
 if(p==Phase::StellarEntering)return StellarAssets|(replay?0u:starsFromOcean?OceanAsset:TownAsset);
 if(p==Phase::StellarEntry||p==Phase::StellarReturn)return TownAsset|StellarAssets;
 return StellarAssets;
}
inline unsigned AssetMask(const std::array<bool,8>& flags){unsigned mask=0;for(unsigned i=0;i<flags.size();++i)if(flags[i])mask|=1u<<i;return mask;}
inline int FirstAsset(unsigned mask){for(int i=0;i<8;++i)if(mask&(1u<<i))return i;return -1;}
inline unsigned LoadingAssets(Phase p,bool fromOcean,bool replay=false){return SceneAssets(p,fromOcean,replay)|(p==Phase::StellarLoading?StellarAssets:0u);}
inline int BlockingAsset(Phase p,bool fromOcean,const std::array<bool,8>& failed,bool replay=false){return FirstAsset(LoadingAssets(p,fromOcean,replay)&AssetMask(failed));}
inline unsigned QueuedAssets(int destination,int entryAction){
 if(destination==int(Destination::Ocean)||entryAction==int(Act::Enter)||entryAction==int(Act::ReenterOcean))return TownAsset|OceanAsset;
 return entryAction==int(Act::Wake)?TownAsset:0u;
}
inline int RecoveryAsset(const State& state,const std::array<bool,8>& failed,unsigned queued){
 const int current=BlockingAsset(state.phase,state.starsFromOcean,failed,state.starsReplay);
 return current>=0?current:FirstAsset(queued&AssetMask(failed));
}
inline bool PhaseResourcesReady(Phase p,const std::array<bool,8>& ready,bool fromOcean=false,bool replay=false){const unsigned needed=SceneAssets(p,fromOcean,replay);return (AssetMask(ready)&needed)==needed;}
inline int NextSceneAsset(Phase p,bool fromOcean,bool starsRequested,int retry,const std::array<bool,8>& ready,const std::array<bool,8>& failed,bool replay=false,unsigned queued=0){
 const unsigned loaded=AssetMask(ready),bad=AssetMask(failed);
 if(retry>=0&&retry<8&&retry!=2&&!(loaded&(1u<<retry)))return retry;
 const unsigned needed=LoadingAssets(p,fromOcean,replay);
 if(int i=FirstAsset(needed&~(loaded|bad));i>=0)return i;
 if(needed&bad)return -1;
 if(int i=FirstAsset(queued&~(loaded|bad));i>=0)return i;
 return FirstAsset((TownAsset|OceanAsset|(starsRequested?StellarAssets:0u))&~(loaded|bad));
}
struct AssetReveal {
 static constexpr float Duration=.65f;
 float elapsed=0;
 float Step(bool ready,float dt){if(!ready){elapsed=0;return 0;}elapsed=std::min(Duration,elapsed+std::max(0.f,dt));return Ease(elapsed/Duration);}
};
}
