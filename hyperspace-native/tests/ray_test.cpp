#include "../openxr/ray_math.h"
#include <cassert>
#include <iostream>
int main(){using namespace hs;auto h=intersectQuad({0,0,0},{0,0,-1},{0,0,-2.1f},1.1f,1.5f);assert(h&&h->u==.5f&&h->v==.5f);auto a=intersectQuad({0,.75f,0},{0,0,-1},{0,0,-2.1f},1.1f,1.5f);assert(a&&a->v==0);assert(!intersectQuad({0,0,0},{0,0,1},{0,0,-2.1f},1.1f,1.5f));assert(!intersectQuad({0,0,0},{0,0,-1},{1.17f,0,-2.1f},1.1f,1.5f));assert(!intersectQuad({0,0,0},{1,0,0},{0,0,-2.1f},1.1f,1.5f));auto r=rotate({0,.70710678f,0,.70710678f},{0,0,-1});assert(std::abs(r.x+1)<1e-5&&std::abs(r.z)<1e-5);std::cout<<"PASS: ray hit, UV orientation, neighboring card miss, back/parallel rays, quaternion direction\n";}
