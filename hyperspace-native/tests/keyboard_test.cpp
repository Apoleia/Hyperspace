#include "../openxr/address_keyboard.h"
#include <cassert>
#include <iostream>
int main(){using namespace hs;std::wstring s;
 assert(keyboardCell(.05f,.28f)==0);assert(keyboardCell(.95f,.99f)==49);
 assert(keyboardCell(.9f,.1f)==-2);assert(keyboardCell(.1f,.1f)==-1);
 assert(editAddress(s,49)==EditResult::None);assert(editAddress(s,10)==EditResult::Changed&&s==L"q");
 assert(editAddress(s,47)==EditResult::Changed&&s.empty());editAddress(s,19);assert(editAddress(s,49)==EditResult::Submit);
 assert(editAddress(s,-2)==EditResult::Cancel&&s.empty());
 s.assign(512,L'a');assert(editAddress(s,0)==EditResult::None);assert(editAddress(s,48)==EditResult::Changed&&s.empty());
 std::cout<<"PASS: keyboard hit grid, editing, submission, cancellation, length bound\n";}
