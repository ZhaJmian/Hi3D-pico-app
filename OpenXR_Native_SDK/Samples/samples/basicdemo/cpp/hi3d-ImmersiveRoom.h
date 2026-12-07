#pragma once
#include "hi3d-OceanBackdrop.h"
#include "hi3d-RoomScenery.h"
#include "hi3d-ArtDirection.h"

namespace Tabletop::Horizon {
using Backdrop::Model;
using Backdrop::Plus;
using Backdrop::Times;
using Backdrop::Tau;
using Backdrop::Tint;
inline constexpr float Rad(float degrees){return degrees*Tau/360.f;}
inline XrVector3f Polar(float azimuth,float radius,float y){return {std::sin(azimuth)*radius,y,-std::cos(azimuth)*radius};}
inline XrVector3f Minus(XrVector3f a,XrVector3f b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float Horizontal(XrVector3f a){return std::hypot(a.x,a.z);}
inline float DotXZ(XrVector3f a,XrVector3f b){return a.x*b.x+a.z*b.z;}
inline float Smooth(float a,float b,float x){return Ease((x-a)/(b-a));}

// Actual textured GLBs, all normalized to unit width. Deliberate asymmetry and
// two depth bands avoid the look of a wall tiled with identical copies.
struct Landmark {int asset,instance;float angle,radius,base,width,turn,alpha;};
inline constexpr std::array<Landmark,16> Landmarks{{
 {3,0,-9,6.8f,-1.35f,4.70f,15,.91f}, {3,1,-72,10.8f,-2.05f,6.0f,-137,.72f},
 {3,2,60,8.9f,-1.78f,4.65f,114,.82f}, {3,3,169,12.8f,-2.5f,7.10f,43,.69f},
 {0,0,-38,6.7f,-1.47f,4.10f,-28,.83f}, {0,1,104,8.5f,-2.0f,4.85f,113,.77f},
 {0,2,-147,10.2f,-1.97f,5.6f,145,.69f},
 {1,0,8,12.f,-2.70f,9.1f,16,.76f}, {1,1,-94,8.5f,-2.06f,5.6f,-92,.71f},
 {1,2,159,11.2f,-2.22f,6.5f,152,.73f},
 {2,0,42,7.5f,-1.42f,3.7f,25,.88f}, {2,1,-115,11.8f,-2.30f,4.0f,-142,.72f},
 {4,0,-9,9.5f,.39f,4.35f,11,.94f}, {4,1,-70,13.2f,1.17f,4.7f,-117,.77f},
 {4,2,65,11.5f,.85f,3.60f,132,.84f}, {4,3,164,15.5f,1.28f,5.05f,79,.74f},
}};
inline constexpr int Copies[]={3,3,2,4,4};
// Bounding radius of each GLB in XZ plus a small content margin.
inline constexpr float AssetRadius[]={.72f,.56f,.60f,.79f,.90f};
// Canonical GLBs are grounded at y=0; these upper bounds include an asset margin.
inline constexpr float AssetHeight[]={.40f,.60f,.83f,.52f,1.40f};
struct ViewCull {
 struct Eye {XrVector3f origin{},normal[4]{};bool valid=false;};
 Eye eyes[2];
 static Eye BuildEye(XrPosef pose,XrFovf fov){
  Eye e;e.origin=pose.position;
  if(!(fov.angleLeft<-.05f&&fov.angleRight>.05f&&fov.angleDown<-.05f&&fov.angleUp>.05f))return e;
  if(!std::isfinite(pose.orientation.w)||!std::isfinite(pose.position.x))return e;
  const XrVector3f local[]={{std::cos(fov.angleLeft),0,std::sin(fov.angleLeft)},
   {-std::cos(fov.angleRight),0,-std::sin(fov.angleRight)},
   {0,std::cos(fov.angleDown),std::sin(fov.angleDown)},
   {0,-std::cos(fov.angleUp),-std::sin(fov.angleUp)}};
  for(int i=0;i<4;++i)XrQuaternionf_RotateVector3f(&e.normal[i],&pose.orientation,&local[i]);
  e.valid=true;return e;
 }
 bool Keep(XrVector3f base,XrVector3f up,float radius,float height)const{
  for(const auto& eye:eyes){
   if(!eye.valid)return true;
   const auto d=Minus(base,eye.origin);
   // Pad beyond the visible planes for small pose corrections during display.
   const float margin=.18f+.12f*std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
   bool outside=false;
   for(auto n:eye.normal){
    const float v=n.x*up.x+n.y*up.y+n.z*up.z;
    const float support=std::max(0.f,v*height)+radius*std::sqrt(std::max(0.f,1-v*v));
    if(n.x*d.x+n.y*d.y+n.z*d.z+support< -margin){outside=true;break;}
   }
   if(!outside)return true;
  }
  return false;
 }
};
inline int World(int asset){return asset==3?0:asset==4?2:1;}
inline XrVector3f Position(const Landmark& l){return Polar(Rad(l.angle),l.radius,l.base);}
inline float NearClearance(float viewDistance,float tableDistance,float bound){
 // Full protection for hands and table; feather out geometry if the user walks
 // toward a remote landmark. Its location never follows the viewer or table.
 return std::min(Smooth(bound+1.20f,bound+2.80f,viewDistance),Smooth(bound+.96f,bound+1.56f,tableDistance));
}
inline float Visibility(XrVector3f delta,XrVector3f forward,float bound,float halfFov){
 const float distance=Horizontal(delta),heading=Horizontal(forward);
 if(distance<=bound||heading<.25f)return 1.f;
 const float a=std::acos(std::clamp(DotXZ(delta,forward)/(heading*distance),-1.f,1.f));
 const float edge=std::clamp(halfFov,Rad(44),Rad(63))+std::asin(std::min(.99f,bound/distance));
 return 1-Smooth(edge+Rad(3),edge+Rad(10),a);
}
inline float HorizonLight(int world,XrVector3f roomOffset,float time,float accent){
 const float az=std::atan2(roomOffset.x,-roomOffset.z);
 if(world==1){
  const float crest=.5f+.5f*std::cos(az*2.f-time*.34f+.55f*std::sin(az*3.f));
  return .075f*crest*crest+accent*(.10f+.20f*crest);
 }
 if(world==2){
  const float crest=.5f+.5f*std::cos(az-time*.15f+.52f);
  return .045f*crest+accent*(.08f+.20f*crest*crest);
 }
 return 0;
}
struct Grade {
 std::array<float,3> depth{},accent{};float level=1;
 void Step(ScenePresence p,Art::Cues cue,float lighthouse,bool wide,bool handling,float dt,float observing=0){
  const float desired=wide?(handling?.72f:1.f-.12f*std::clamp(observing,0.f,1.f)):.37f;
  level+=(desired-level)*(1-std::exp(-dt*(handling?5.f:2.3f)));
  const float weights[]={p.town,p.ocean,p.stars};
  const float trails[]={lighthouse,cue.tide,cue.starlight};
  for(int i=0;i<3;++i){
   float target=std::clamp(weights[i],0.f,1.f);
   depth[i]+=(target-depth[i])*(1-std::exp(-dt*3.5f));
   accent[i]+=(target*trails[i]-accent[i])*(1-std::exp(-dt*3.f));
  }
 }
};

// Soft, metre-scale colored geometry. No full-screen layer or eye-locked FX.
inline void Faces(Model& m,uint32_t base,int nx,int ny){
 for(int j=0;j<ny;++j)for(int i=0;i<nx;++i){uint32_t a=base+j*(nx+1)+i,b=a+nx+1;m.indices.insert(m.indices.end(),{a,a+1,b+1,a,b+1,b});}
}
template<class Sample>inline void Grid(Model& m,int nx,int ny,Sample sample){
 const auto first=uint32_t(m.vertices.size());
 for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i)m.vertices.push_back(sample(float(i)/nx,float(j)/ny));
 Faces(m,first,nx,ny);
}
inline float Texture(float x,float y){return .56f*std::sin(x*.61f+y*.85f)+.28f*std::sin(x*1.27f-y*1.34f+.91f)+.16f*std::cos(x*2.48f+y*2.32f);}
inline float Feather(float u){return std::max(0.f,1.f-u*u);}
inline XrColor4f Alpha(XrColor4f c,float a){c.a=std::clamp(a,0.f,1.f);return c;}
inline constexpr XrColor4f Twilight{.16f,.24f,.39f,1},Amber{.99f,.57f,.26f,1};
inline constexpr XrColor4f DeepCyan{.035f,.18f,.29f,1},Aqua{.30f,.92f,.97f,1};
inline constexpr XrColor4f Night{.19f,.20f,.41f,1},Pearl{.88f,.79f,.98f,1},Gold{1.f,.78f,.43f,1};

inline void Mist(Model& m,int world,int layer){
 const bool stars=world==2,ocean=world==1;
 const float radius=layer==0?18.f:12.5f;
 const auto cool=stars?Night:ocean?DeepCyan:Twilight, warm=stars?Pearl:ocean?Aqua:Amber;
 Grid(m,104,14,[=](float u,float v){
  const float a=Tau*u;
  const float band=stars?(layer==0?2.1f:.4f):ocean?(layer==0?-.65f:-1.3f):(layer==0?.20f:-1.50f);
  const float ripple=Texture(4.f*std::cos(a),4.f*std::sin(a));
  const float y=band+(2*v-1)*(stars?2.45f:ocean?1.55f:1.4f)+.48f*ripple;
  const float arc=.54f+.46f*std::cos(a+(world-1)*.5f);
  float n=Texture(10.f*std::cos(a)+1.9f*v,10.f*std::sin(a)+4.1f*v);
  const float volume=std::pow(Feather(2*v-1),1.8f)*(.61f+.27f*n+.11f*ripple);
  auto color=Tint(cool,warm,std::clamp((stars?.40f:ocean?.20f:.39f)+.28f*ripple+.17f*arc-.13f*(2*v-1),0.f,1.f));
  return Backdrop::Vertex{Polar(a,radius+.31f*ripple,y),Alpha(color,volume*(layer==0?(stars?.34f:.31f):.19f))};
 });
}
inline XrVector3f PlanePoint(XrVector3f origin,float a,float x,float y,float z=0){return Plus(origin,{std::cos(a)*x+std::sin(a)*z,y,std::sin(a)*x-std::cos(a)*z});}
// Grounded translucent volumes with feathered edges, not hard transparent planes.
inline void Shafts(Model& m,int world){
 const int count=world==1?12:6;
 for(int i=0;i<count;++i){
  const bool sea=world==1;
  const float a=Rad((sea?12.f:-24.f)+i*(360.f/count)),radius=sea?12.8f+(i%3)*1.31f:14.8f+(i%2)*2.0f;
  const float top=sea?5.9f+(i%4)*.91f:4.5f+(i%3)*.8f,drop=sea?7.0f:3.2f;
  auto origin=Polar(a,radius,top);
  Grid(m,12,12,[=](float u,float v){
   const float spread=sea?.18f+v*.78f:.25f+v*.92f;
   const float x=(2*u-1)*spread+v*(sea?1.12f:2.41f);
   const float dust=(.56f+.44f*std::sin(3.7f*i+u*13.f+v*7.f));
   const float a=(sea?.35f:.21f)*std::pow(Feather(2*u-1),2.f)*std::sin(3.14159265f*v)*(.61f+.39f*dust)*(1-.35f*v);
   return Backdrop::Vertex{PlanePoint(origin,Rad((sea?12.f:-24.f)+i*(360.f/count)),x,-v*drop,.32f*v),Alpha(sea?Tint(Aqua,Pearl,.43f-.26f*v):Tint(Amber,Gold,.45f*v),a)};
  });
 }
}
inline void Canopy(Model& m){
 for(int band=0;band<8;++band){
  const float az=Rad(band*45.f+14),start=.58f,rad=10.7f+band%3*1.75f;
  Grid(m,46,8,[=](float u,float v){
   const float a=az+(2*u-1)*start;
   const float s=std::sin(u*10.f+band*1.8f),t=std::cos(u*18.5f-band);
   const float y=5.15f+band%3*1.10f+.64f*s+(.18f+.58f*u)*(2*v-1);
   const float alpha=.29f*std::pow(Feather(2*u-1),1.45f)*std::pow(Feather(2*v-1),2.7f)*(.58f+.42f*std::sin(u*16.f+band)*std::sin(u*16.f+band));
   return Backdrop::Vertex{Polar(a,rad+.61f*t+.24f*(2*v-1),y),Alpha(Tint(DeepCyan,Aqua,.78f+.17f*s),alpha)};
  });
 }
}
inline void Disc(Model& m,XrVector3f origin,float az,float radius,XrColor4f shade,XrColor4f light,bool moon){
 Grid(m,26,26,[=](float u,float v){
  const float x=2*u-1,y=2*v-1,r2=x*x+y*y;
  const float feather=1-Smooth(.78f,.98f,r2);
  const float edge=std::sqrt(std::max(0.f,1-r2));
  const float grain=Texture(x*17,y*23);
  const float highlight=std::clamp(.41f*edge-.45f*x+.13f*y+.09f*grain,0.f,1.f);
  const float phase=moon?(.19f+.81f*Smooth(.065f,.24f,edge*.51f-.68f*x+.12f*y)):1.f;
  return Backdrop::Vertex{PlanePoint(origin,az,x*radius,y*radius,-.13f*edge),Alpha(Tint(shade,light,highlight),feather*phase*(moon?.83f:.61f))};
 });
}
inline void LightDot(Model& m,float a,XrVector3f p,float r,XrColor4f color,float value){
 // Two feather rings keep a tiny light stable in stereo even on a bright room wall.
 const uint32_t n=uint32_t(m.vertices.size());m.vertices.push_back({p,Alpha(color,value)});
 for(int i=0;i<8;++i){float s=Tau*i/8.f;m.vertices.push_back({PlanePoint(p,a,std::cos(s)*r,std::sin(s)*r),Alpha(color,0)});}
 for(uint32_t i=0;i<8;++i)m.indices.insert(m.indices.end(),{n,n+1+i,n+1+(i+1)%8});
}
inline void Motifs(Model& m,int world){
 Backdrop::Random random{75403u+uint32_t(world*3343)};
 const int count=world==0?112:world==1?167:224;
 for(int i=0;i<count;++i){
  const float a=random.Between(0,Tau),r=random.Between(10.3f,20.4f),lane=random.Next();
  const float h=world==0?-.34f+random.Between(-.41f,.42f)+.32f*std::sin(a*6.f):world==1?random.Between(.10f,6.2f):random.Between(2.2f,10.7f);
  auto c=world==0?Tint(Amber,Gold,lane):world==1?Tint(Aqua,Pearl,lane*.48f):Tint(Pearl,Gold,lane*lane);
  const float width=random.Between(.019f,world==2?.098f:.069f)*(i%11==0?1.8f:1.f);
  LightDot(m,a,Polar(a,r,h),width,c,(.37f+.44f*lane)*(i%11==0?1.f:.74f));
 }
}
inline void Orbits(Model& m){
 for(int ring=0;ring<3;++ring){
  Grid(m,112,4,[=](float u,float v){
   const float a=Tau*u, r=15.8f+ring*.88f,y=5.6f+ring*.57f+2.6f*std::sin(a+.63f)+.23f*std::sin(a*2);
   const float dash=std::pow(.5f+.5f*std::cos(a*9.0f-ring*.61f),2.4f);
   const float a0=Feather(2*v-1)*(.12f+.39f*dash);
   return Backdrop::Vertex{Polar(a,r,y+(v-.5f)*(.062f+.012f*ring)),Alpha(ring==1?Pearl:Gold,a0)};
  });
 }
}
struct Atmosphere {Model volume,detail;};
inline Atmosphere Build(int world){
 Atmosphere a;Mist(a.volume,world,0);Mist(a.volume,world,1);
 if(world==0){Disc(a.volume,Polar(Rad(-54),21.f,3.2f),Rad(-54),1.46f,{.83f,.28f,.14f,1},Gold,false);Shafts(a.detail,0);}
 else if(world==1){Shafts(a.volume,1);Canopy(a.detail);}
 else {Disc(a.volume,Polar(Rad(26),18.4f,7.8f),Rad(26),1.77f,{.39f,.43f,.70f,1},Pearl,true);Orbits(a.detail);}
 Motifs(a.detail,world);return a;
}
}
