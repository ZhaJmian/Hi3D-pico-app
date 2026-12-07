#pragma once
#include "hi3d-Contact.h"
#include "hi3d-UiProtection.h"
#include <optional>
namespace Tabletop::Contact {
// Express a small physical head-space in the animal's local metres. Animal size
// and rotation come from Resolve; no species-dependent centre stand-off.
inline std::optional<Box> ViewerBox(XrVector3f head,XrPosef model,XrVector3f scale,bool valid){
 if(!valid||!(scale.x>.00001f&&scale.y>.00001f&&scale.z>.00001f))return {};
 auto q=model.orientation;auto p=UiSafe::Rotate({-q.x,-q.y,-q.z,q.w},UiSafe::Sub(head,model.position));
 if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return {};
 constexpr float radius=.115f;return Box{{p.x/scale.x,p.y/scale.y,p.z/scale.z},{radius/scale.x,radius/scale.y,radius/scale.z}};
}
}
