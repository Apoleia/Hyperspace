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
inline std::vector<int> visibleCards(int count,int current,int cols,unsigned limit){
 if(count<=0||current<0||current>=count||!limit)return {};
 std::vector<int> out{current};
 auto add=[&](int i){if(i>=0&&i<count&&out.size()<limit&&std::find(out.begin(),out.end(),i)==out.end())out.push_back(i);};
 if(cols<=0){add(current-1);add(current+1);}
 else{if(current%cols>0)add(current-1);if(current%cols+1<cols)add(current+1);add(current-cols);add(current+cols);}
 return out;
}
}
