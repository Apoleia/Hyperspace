/* MPL-2.0. Deterministic spatial box mesh foundation, independent of GPU API. */
#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <optional>
namespace hs {
struct CssBox {float x,y,width,height;unsigned depth;};
struct MeshVertex {float x,y,z,u,v;};
struct BoxMesh {std::array<MeshVertex,24> vertices{};std::array<unsigned,36> indices{};};
inline std::optional<BoxMesh> compileBox(CssBox b,float pixelsPerMetre=400.f){
 if(!std::isfinite(b.x)||!std::isfinite(b.y)||!std::isfinite(b.width)||!std::isfinite(b.height)||!std::isfinite(pixelsPerMetre)||pixelsPerMetre<=0||b.width<=0||b.height<=0||b.width>16384||b.height>16384||std::abs(b.x)>100000||std::abs(b.y)>100000)return {};
 const float l=b.x/pixelsPerMetre,r=(b.x+b.width)/pixelsPerMetre,t=-b.y/pixelsPerMetre,d=-(b.y+b.height)/pixelsPerMetre;
 const float z=-2.1f+std::min(b.depth,8u)*.035f,back=z-.025f;
 if(!std::isfinite(l)||!std::isfinite(r)||!std::isfinite(t)||!std::isfinite(d))return {};
 BoxMesh m;
 const std::array<std::array<MeshVertex,4>,6> faces{{
 {{{l,t,z,0,0},{l,d,z,0,1},{r,d,z,1,1},{r,t,z,1,0}}},
 {{{r,t,back,0,0},{r,d,back,0,1},{l,d,back,1,1},{l,t,back,1,0}}},
 {{{l,t,back,0,0},{l,d,back,0,1},{l,d,z,1,1},{l,t,z,1,0}}},
 {{{r,t,z,0,0},{r,d,z,0,1},{r,d,back,1,1},{r,t,back,1,0}}},
 {{{l,t,back,0,0},{l,t,z,0,1},{r,t,z,1,1},{r,t,back,1,0}}},
 {{{l,d,z,0,0},{l,d,back,0,1},{r,d,back,1,1},{r,d,z,1,0}}}
 }};
 for(unsigned f=0;f<6;f++){for(unsigned i=0;i<4;i++)m.vertices[f*4+i]=faces[f][i];const unsigned k=f*4;unsigned ix[]={k,k+1,k+2,k,k+2,k+3};for(unsigned i=0;i<6;i++)m.indices[f*6+i]=ix[i];}
 return m;
}
}
