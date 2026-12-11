/* MPL-2.0. Browser-only URL keyboard; never used for webpage forms. */
#pragma once
#include <string>
#include <cmath>
#include <algorithm>
namespace hs {
inline constexpr const wchar_t* addressKeys[50]={
 L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",L"0",
 L"q",L"w",L"e",L"r",L"t",L"y",L"u",L"i",L"o",L"p",
 L"a",L"s",L"d",L"f",L"g",L"h",L"j",L"k",L"l",L".",
 L"z",L"x",L"c",L"v",L"b",L"n",L"m",L"-",L"_",L"/",
 L":",L"?",L"&",L"=",L"%",L"#",L"+",L"DEL",L"CLEAR",L"GO"
};
inline int keyboardCell(float u,float v){
 if(!std::isfinite(u)||!std::isfinite(v)||u<0||u>1||v<0||v>1)return -1;
 if(v<.2f)return u>=.8f?-2:-1;
 return std::min(4,int((v-.2f)*6.25f))*10+std::min(9,int(u*10));
}
enum class EditResult {None,Changed,Cancel,Submit};
inline EditResult editAddress(std::wstring& s,int cell){
 if(cell==-2){s.clear();return EditResult::Cancel;}
 if(cell<0||cell>=50)return EditResult::None;
 if(cell==49)return s.empty()?EditResult::None:EditResult::Submit;
 if(cell==48){s.clear();return EditResult::Changed;}
 if(cell==47){if(!s.empty())s.pop_back();return EditResult::Changed;}
 if(s.size()>=512)return EditResult::None;
 s+=addressKeys[cell];return EditResult::Changed;
}
}
