#include "../openxr/scene_grid.h"
#include <cassert>
#include <iostream>
int main(){using namespace hs;assert(contentLayerLimit(1)==1);assert(contentLayerLimit(5)==4);
 auto h=intersectQuad({0,0,0},{0,-.83f,-1.45f},ChromeCenter,ChromeWidth,ChromeHeight);
 assert(h&&std::abs(h->u-.5f)<1e-5f&&std::abs(h->v-.5f)<1e-5f);
 assert(!intersectQuad({0,0,0},{0,0,-1},ChromeCenter,ChromeWidth,ChromeHeight));
 std::cout<<"PASS: foreground browser chrome geometry and composition layer budget\n";}
