#pragma once
#include "hi3d-OceanBackdrop.h"
namespace Tabletop::StellarSky {
struct Bank {XrVector3f pos;float width,height,yaw,opacity;};
// Back to front. Leave the desk, the front approach, and the compact dock clear.
inline constexpr Bank Banks[]={{{-.82f,.51f,-3.15f},2.67f,.46f,.10f,.58f},
 {{1.26f,.74f,-2.78f},2.25f,.43f,-.23f,.44f},{{.13f,.18f,-2.40f},2.94f,.35f,.02f,.57f},
 {{-1.40f,.39f,-2.12f},1.90f,.38f,.46f,.62f},{{1.46f,.36f,-1.92f},1.71f,.33f,-.48f,.56f},
 {{-.30f,.92f,-1.83f},1.46f,.25f,.14f,.42f}};
inline constexpr XrVector3f Lanterns[]={{-.94f,.53f,-2.38f},{.92f,.64f,-2.27f},{.21f,.43f,-1.91f}};
inline Backdrop::Model Cloud(int id){
 const auto& bank=Banks[id];Backdrop::Random random{uint32_t(1847+id*4787)};
 constexpr int nx=56,ny=21;
 struct Lobe {float x,y,rx,ry,w;};std::array<Lobe,9> lobes;
 for(size_t i=0;i<lobes.size();++i){float x=-.77f+.19f*float(i);float arch=std::exp(-2.8f*x*x);
  lobes[i]={x,random.Between(-.23f,.20f)+.12f*arch,random.Between(.17f,.30f),random.Between(.24f,.55f)*(.68f+.32f*arch),random.Between(.63f,1.12f)};
 }
 Backdrop::Model mesh;mesh.vertices.reserve((nx+1)*(ny+1));mesh.indices.reserve(6*nx*ny);
 auto smooth=[](float v){v=std::clamp(v,0.f,1.f);return v*v*(3.f-2.f*v);};
 for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
  const float x=2.f*i/nx-1.f,y=2.f*j/ny-1.f,phase=id*1.89f;
  const float py=y+.066f*std::sin(17.f*x+phase+3.f*y)+.035f*std::sin(34.f*x-7.f*y);
  const float px=x+.024f*std::sin(12.f*y+5.f*x+phase);
  float density=0,upper=0;
  for(auto l:lobes){float u=(px-l.x)/l.rx,v=(py-l.y)/l.ry;
   density+=l.w*std::exp(-2.f*(u*u+v*v));
   upper+=l.w*std::exp(-2.9f*(u*u+(v-.23f)*(v-.23f)));
  }
  const float veil=smooth((1.f-std::abs(x))/.21f)*smooth((1.f-std::abs(y))/.18f);
  float alpha=veil*smooth((density-.025f)/1.13f);
  const float texture=.048f*std::sin(33.f*x-13.f*y+phase)*std::sin(23.f*y+7.f*x)+.028f*std::sin(57.f*x+37.f*y);
  const float light=smooth(.29f+.34f*y+.37f*upper+texture);
  const XrColor4f shade=id==1||id==5?XrColor4f{.42f,.39f,.61f,1}:XrColor4f{.27f,.40f,.58f,1};
  auto color=Backdrop::Tint(shade,{.92f,.96f,1.f,1},light);
  color.a=alpha;
  mesh.vertices.push_back({{x*bank.width*.5f,y*bank.height*.5f,.08f*(1.f-x*x)-.028f*y*y},color});
  if(i&&j){uint32_t b=uint32_t(j*(nx+1)+i),a=b-nx-2;mesh.indices.insert(mesh.indices.end(),{a,a+1,b,a,b,b-1});}
 }
 return mesh;
}
}
