#include "../openxr/scene_grid.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){using namespace hs;
 assert(navigateCard(9,2,3,1,0)==2);
 assert(navigateCard(9,3,3,-1,0)==3);
 assert(navigateCard(9,4,3,0,1)==7);
 assert(navigateCard(9,4,3,0,-1)==1);
 assert(navigateCard(8,5,3,0,1)==5);
 assert(navigateCard(6,2,0,1,0)==3);
 assert(navigateCard(6,2,0,0,1)==2);
 StickStep s;assert(s.update(.5f,0)==0);assert(s.update(.8f,.1f)==1);
 assert(s.update(.9f,0)==0);assert(s.update(.4f,0)==0);
 assert(s.update(.1f,0)==0);assert(s.update(0,.8f)==3);
 assert(s.update(0,-.8f)==0);s.update(0,0);assert(s.update(0,-.8f)==4);
 s.update(std::numeric_limits<float>::quiet_NaN(),0);assert(s.update(-.8f,0)==2);
 std::cout<<"PASS: 2D grid movement, partial row boundaries and thumbstick hysteresis\n";
}
