#include "../openxr/box_mesh.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){using namespace hs;
 auto m=compileBox({0,0,440,600,0});assert(m);
 assert(std::abs(m->vertices[2].x-1.1f)<1e-5f);assert(std::abs(m->vertices[2].y+1.5f)<1e-5f);
 assert(m->vertices[0].u==0&&m->vertices[2].v==1);
 for(auto i:m->indices)assert(i<m->vertices.size());
 auto n=compileBox({20,40,100,100,100});assert(n);assert(n->vertices[0].z>m->vertices[0].z);
 assert(!compileBox({0,0,0,1,0}));assert(!compileBox({0,0,10,10,0},0));
 assert(!compileBox({std::numeric_limits<float>::infinity(),0,10,10,0}));
 std::cout<<"PASS: CSS box extrusion, mesh topology, UV orientation, depth bounds and invalid input rejection\n";
}
