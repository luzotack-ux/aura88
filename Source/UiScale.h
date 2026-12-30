#pragma once
#include <algorithm>
namespace aura::ui {
inline constexpr int baseWidth=800, baseHeight=440;
inline constexpr int defaultWidth=1120, defaultHeight=616;
inline constexpr int maxWidth=1600, maxHeight=880;
struct Layout { float scale,x,y; };
inline Layout layout(int width,int height) noexcept {
 const float w=float(std::max(1,width)),h=float(std::max(1,height));
 const float scale=std::min(w/baseWidth,h/baseHeight);
 return {scale,(w-scale*baseWidth)*.5f,(h-scale*baseHeight)*.5f};
}
}
