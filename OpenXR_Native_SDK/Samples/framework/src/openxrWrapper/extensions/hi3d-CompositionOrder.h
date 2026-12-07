#pragma once
#include <openxr/openxr.h>
#include <vector>
namespace Hi3dComposition {
inline void InsertUnderlays(std::vector<XrCompositionLayerBaseHeader*>& layers,const std::vector<XrCompositionLayerBaseHeader*>& underlays){
 layers.insert(layers.begin(),underlays.begin(),underlays.end());
}
}
