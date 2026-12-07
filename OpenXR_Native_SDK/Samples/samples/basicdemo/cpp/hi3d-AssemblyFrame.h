#pragma once
#include "hi3d-OceanMetadata.h"
#include <cstdint>
namespace Tabletop {
struct AssemblyFrame {std::vector<std::array<float,3>> vertices;std::vector<uint32_t> indices;std::array<float,3> min,max;};
// Twelve thin box edges, in the same local coordinates as the completed source model.
inline AssemblyFrame CreateAssemblyFrame(const OceanMeta::Bounds& b,float margin=.012f,float thickness=.0013f){
 AssemblyFrame out;float c[3]={b.cx,b.cy,b.cz},s[3]={b.sx,b.sy,b.sz};
 for(int a=0;a<3;++a){out.min[a]=c[a]-s[a]*.5f-margin;out.max[a]=c[a]+s[a]*.5f+margin;}
 constexpr uint32_t faces[]={0,4,6,0,6,2,1,3,7,1,7,5,0,1,5,0,5,4,2,6,7,2,7,3,0,2,3,0,3,1,4,5,7,4,7,6};
 for(int axis=0;axis<3;++axis)for(int corner=0;corner<8;++corner)if(!(corner&(1<<axis))){
  std::array<float,3> low,high;
  for(int a=0;a<3;++a){if(a==axis){low[a]=out.min[a];high[a]=out.max[a];}else{float v=(corner&(1<<a))?out.max[a]:out.min[a];low[a]=v-thickness*.5f;high[a]=v+thickness*.5f;}}
  uint32_t first=out.vertices.size();for(int k=0;k<8;++k){std::array<float,3> p;for(int a=0;a<3;++a)p[a]=(k&(1<<a))?high[a]:low[a];out.vertices.push_back(p);}for(auto i:faces)out.indices.push_back(first+i);
 }
 return out;
}
}
