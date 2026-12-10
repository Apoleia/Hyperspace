/* MPL-2.0. Portable world-space quad hit test, shared with native presenter tests. */
#pragma once
#include <cmath>
#include <optional>
namespace hs {
struct V3 {float x,y,z;};
struct Q {float x,y,z,w;};
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V3 rotate(Q q,V3 v){V3 u{q.x,q.y,q.z},t=cross(u,v);t={2*t.x,2*t.y,2*t.z};auto c=cross(u,t);return {v.x+q.w*t.x+c.x,v.y+q.w*t.y+c.y,v.z+q.w*t.z+c.z};}
struct Hit {float distance,u,v;};
// OpenXR aim points along -Z. Cards face +Z; UV origin is top-left.
inline std::optional<Hit> intersectQuad(V3 origin,V3 direction,V3 center,float width,float height){
 if(!std::isfinite(origin.x)||!std::isfinite(origin.y)||!std::isfinite(origin.z)||!std::isfinite(direction.x)||!std::isfinite(direction.y)||!std::isfinite(direction.z)||width<=0||height<=0||direction.z>=-1e-5f)return {};
 float t=(center.z-origin.z)/direction.z;if(t<=0)return {};
 float u=(origin.x+t*direction.x-center.x)/width+0.5f,v=0.5f-(origin.y+t*direction.y-center.y)/height;
 if(u<0||u>1||v<0||v>1)return {};
 return Hit{t,u,v};
}
}
