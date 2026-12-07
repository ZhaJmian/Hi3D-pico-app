#include "imgui.h"
#include "imgui_internal.h"
#include "../OpenXR_Native_SDK/Samples/framework/src/gui/hi3d-UiGlyphs.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
struct Raster {
 int w=1000,h=670,aw=0,ah=0;unsigned char* atlas=nullptr;std::vector<unsigned char> p;
 Raster():p(w*h*3){for(int i=0;i<w*h;++i){p[i*3]=7;p[i*3+1]=16;p[i*3+2]=24;}}
 void rect(int x,int y,int width,int height){for(int j=y;j<y+height;++j)for(int i=x;i<x+width;++i)if(i>=0&&i<w&&j>=0&&j<h){auto k=(j*w+i)*3;p[k]=15;p[k+1]=74;p[k+2]=85;}}
 void text(ImFont* font,float x,float y,const char* str){float start=x;for(const char* t=str;*t;){unsigned cp;int count=ImTextCharFromUtf8(&cp,t,nullptr);assert(count>0);t+=count;if(cp=='\n'){x=start;y+=font->FontSize+9;continue;}auto* g=font->FindGlyphNoFallback(ImWchar(cp));assert(g);
   int x0=int(std::floor(x+g->X0)),x1=int(std::ceil(x+g->X1)),y0=int(std::floor(y+g->Y0)),y1=int(std::ceil(y+g->Y1));
   for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){if(i<0||i>=w||j<0||j>=h)continue;float u=(i+.5f-x-g->X0)/std::max(.001f,g->X1-g->X0),v=(j+.5f-y-g->Y0)/std::max(.001f,g->Y1-g->Y0);int a=std::clamp(int((g->U0+(g->U1-g->U0)*u)*aw),0,aw-1),b=std::clamp(int((g->V0+(g->V1-g->V0)*v)*ah),0,ah-1);float alpha=atlas[(b*aw+a)*4+3]/255.f;int k=(j*w+i)*3;for(int c=0;c<3;++c)p[k+c]=unsigned((1-alpha)*p[k+c]+alpha*(c==0?221:242));}
   x+=g->AdvanceX;
  }}
};
int main(int argc,char** argv){assert(argc==3);ImGui::CreateContext();auto& io=ImGui::GetIO();std::ifstream f(argv[1],std::ios::binary);std::vector<char> bytes{std::istreambuf_iterator<char>(f),{}};assert(bytes.size()>1000000);
 ImFontGlyphRangesBuilder builder;builder.AddRanges(io.Fonts->GetGlyphRangesDefault());builder.AddText(Hi3dUiGlyphText);ImVector<ImWchar> ranges;builder.BuildRanges(&ranges);
 std::vector<ImFont*> fonts;for(int size:{28,16,20,24,32,36,40}){ImFontConfig c;c.FontDataOwnedByAtlas=false;c.SizePixels=float(size);fonts.push_back(io.Fonts->AddFontFromMemoryTTF(bytes.data(),int(bytes.size()),c.SizePixels,&c,ranges.Data));assert(fonts.back());}
 assert(io.Fonts->Build());Raster r;io.Fonts->GetTexDataAsRGBA32(&r.atlas,&r.aw,&r.ah);assert(r.aw<=4096&&r.ah<=4096);
 int glyphs=0;for(auto* font:fonts){for(const char* t=Hi3dUiGlyphText;*t;){unsigned cp;int n=ImTextCharFromUtf8(&cp,t,nullptr);assert(n>0);t+=n;auto* g=font->FindGlyphNoFallback(ImWchar(cp));assert(g&&g->Visible&&g->U1>g->U0&&g->V1>g->V0);++glyphs;}}
 r.text(fonts[0],36,28,"Hi3D 一灯归航 · 从数字到实体");
 r.text(fonts[3],36,80,"注视与手势同时可用 · 真实头部跟踪始终保留。");
 r.text(fonts[0],36,137,"伙伴尚未归位");r.text(fonts[3],36,180,"鲸群与机械伙伴已分散。注视后触发游回归位。");
 r.text(fonts[2],36,224,"注视停留 1.2 秒触发，也可捏合确认。");
 r.rect(36,270,920,64);r.text(fonts[0],409,284,"游回归位");
 r.rect(36,350,920,64);r.text(fonts[0],190,364,"确认实体摆放与对齐");
 r.rect(36,430,445,64);r.rect(505,430,451,64);r.text(fonts[0],184,444,"返回小镇");r.text(fonts[0],650,444,"退出应用");
 r.text(fonts[3],36,536,"单手横拖旋转 / 竖拖升降，双手拉伸缩放。");r.text(fonts[3],36,577,"小镇 → 水世界 → 完整模型 → 实体");
 assert(stbi_write_png(argv[2],r.w,r.h,3,r.p.data(),r.w*3));
 std::cout<<"PASS actual Noto CJK + ImGui atlas "<<r.aw<<"x"<<r.ah<<"; "<<glyphs<<" visible glyph instances at all seven runtime sizes; PNG sample generated\n";
 ImGui::DestroyContext();
}
