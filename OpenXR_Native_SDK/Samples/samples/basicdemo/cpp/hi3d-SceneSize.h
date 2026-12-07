#pragma once
#include <cmath>
namespace Tabletop {
class SceneSize {
 int index_=1;
 static constexpr float Ratios[]{.8f,1.f,1.2f};
public:
 static constexpr int Count=3;
 static constexpr bool Valid(int i){return i>=0&&i<Count;}
 int Index()const{return index_;}
 float Scale()const{return Ratios[index_];}
 bool Select(int i){if(!Valid(i)||i==index_)return false;index_=i;return true;}
 void Restore(float legacy){index_=!std::isfinite(legacy)?1:legacy<.9f?0:legacy>1.1f?2:1;}
};
}
