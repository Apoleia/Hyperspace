#include "../openxr/scene_grid.h"
#include <cassert>
#include <iostream>
int main(){using namespace hs;auto a=cardCenter(4,3,3);assert(a.x==1.1f&&a.y==0);auto b=cardCenter(0,3,3);assert(b.y==1.5f&&b.x==0);auto c=cardCenter(6,3,3);assert(c.y==-1.5f);assert((visibleCards(9,3,3,5)==std::vector<int>{3,4,0,6}));assert((visibleCards(9,2,3,5)==std::vector<int>{2,1,5}));assert((visibleCards(9,4,3,1)==std::vector<int>{4}));assert((visibleCards(9,4,0,5)==std::vector<int>{4,3,5}));auto hit=intersectQuad({0,1.5f,0},{0,0,-1},b,1.1f,1.5f);assert(hit&&hit->u==.5f&&hit->v==.5f);std::cout<<"PASS: source grid row edges, vertical positions, layer limits, shared ray geometry\n";}
