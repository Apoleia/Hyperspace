/* MPL-2.0. Shared composition geometry for rendering and ray selection. */
#pragma once
#include "ray_math.h"
#include <vector>
#include <algorithm>
namespace hs {
inline V3 cardCenter(int index,int current,int cols){
 if(cols<=0)return {(index-current)*1.17f,0,-2.1f};
 return {(index%cols-current%cols)*1.1f,(current/cols-index/cols)*1.5f,-2.1f};
}
// Directional navigation never wraps across a CSS grid row.
inline int navigateCard(int count,int current,int cols,int dx,int dy){
 if(count<=0)return 0;
 current=std::clamp(current,0,count-1);
 if(cols<=0)return std::clamp(current+dx,0,count-1);
 const int row=current/cols,col=current%cols;
 if(dx){const int next=col+dx; if(next>=0&&next<cols&&row*cols+next<count)return row*cols+next;}
 if(dy){const int next=(row+dy)*cols+col;if(row+dy>=0&&next<count)return next;}
 return current;
}
struct StickStep {
 bool held=false;
 // One move per excursion, with hysteresis to prevent repeated motion.
 int update(float x,float y){
  if(!std::isfinite(x)||!std::isfinite(y)){held=false;return 0;}
  const float m=std::max(std::abs(x),std::abs(y));
  if(m<.30f){held=false;return 0;}
  if(held||m<.70f)return 0;
  held=true;
  return std::abs(x)>=std::abs(y)?(x>0?1:2):(y>0?3:4);
 }
};
// Browser-owned foreground chrome, in local OpenXR metres.
// Index 80 is reserved: document panels occupy indices 0 through 79.
inline constexpr int ChromeIndex=80;
inline constexpr V3 ChromeCenter{0,-0.83f,-1.45f};
inline constexpr float ChromeWidth=1.28f,ChromeHeight=0.30f;
inline constexpr V3 KeyboardCenter{0,-0.35f,-1.30f};
inline constexpr float KeyboardWidth=1.42f,KeyboardHeight=.85f;
inline constexpr unsigned contentLayerLimit(unsigned maxLayers){return maxLayers>1?maxLayers-1:maxLayers;}
inline std::vector<int> visibleCards(int count,int current,int cols,unsigned limit){
 if(count<=0||current<0||current>=count||!limit)return {};
 std::vector<int> out{current};
 auto add=[&](int i){if(i>=0&&i<count&&out.size()<limit&&std::find(out.begin(),out.end(),i)==out.end())out.push_back(i);};
 if(cols<=0){add(current-1);add(current+1);}
 else{if(current%cols>0)add(current-1);if(current%cols+1<cols)add(current+1);add(current-cols);add(current+cols);}
 return out;
}
}
