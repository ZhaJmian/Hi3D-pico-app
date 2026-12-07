#pragma once
#include <cstdint>
namespace Hi3dBrand {
struct Color {float r,g,b;};
constexpr Color Hex(uint32_t n){return {((n>>16)&255)/255.f,((n>>8)&255)/255.f,(n&255)/255.f};}
// Public www.hi3d.ai brand-default/hover/active and text/background tokens.
inline constexpr Color Accent=Hex(0x6bff46),Hover=Hex(0x52eb32),Active=Hex(0x3cc824);
inline constexpr Color Background=Hex(0x101010),DarkText=Hex(0x101010),White=Hex(0xffffff);
// Public supported-button-white tokens composited over the opaque background.
inline constexpr Color Secondary=Hex(0x232323),SecondaryHover=Hex(0x404040),SecondaryActive=Hex(0x585858);
struct Button {Color background,text;};
constexpr Button Style(bool primary,bool hovered,bool active=false){return primary?Button{active?Active:hovered?Hover:Accent,DarkText}:Button{active?SecondaryActive:hovered?SecondaryHover:Secondary,White};}
}
