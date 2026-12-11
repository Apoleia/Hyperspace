// MPL-2.0. Windows OpenXR composition-layer experiment; no vendor-specific runtime paths.
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <thread>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <locale>
#include <iostream>
#include "ray_math.h"
#include "scene_grid.h"
#include "address_keyboard.h"
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
constexpr int W=880,H=1200;
struct Card {std::wstring title,body; fs::path raster; XrSwapchain chain=XR_NULL_HANDLE;};
static void check(XrResult r,const char* where){if(XR_FAILED(r))throw std::runtime_error(std::string(where)+" ("+std::to_string(r)+")");}
static void hr(HRESULT r,const char* where){if(FAILED(r))throw std::runtime_error(where);}
static std::wstring utf8(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);std::wstring w(n,L'\0');MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n);return w;}
static void status(const fs::path& dir,const std::string& s){std::ofstream f(dir/L"status.txt",std::ios::binary|std::ios::trunc);f<<s;}
// Versioned scene manifest: textures are written before the manifest is atomically replaced.
static std::vector<Card> readScene(const fs::path& dir,std::string& sceneToken,int& columns,std::string& identity){
 std::ifstream f(dir/L"scene.txt",std::ios::binary);std::string line,token;int textured=0;std::vector<Card> v;
 if(!std::getline(f,line))return v;
 if(line.rfind("#HS5 ",0)!=0)return {};
 std::istringstream head(line.substr(5));if(!(head>>token>>textured>>columns>>identity))return {};
 auto valid=[](const std::string& s){return s.size()==32&&s.find_first_not_of("0123456789abcdef")==std::string::npos;};
 if(!valid(token)||!valid(identity)||textured<0||textured>16||columns<0||columns>4)return {};
 if(!std::getline(f,line))return {};
 sceneToken=token;
 do{auto at=line.find('\t');Card c;c.title=utf8(line.substr(0,at));if(at!=std::string::npos){std::wstring w=utf8(line.substr(at+1));for(wchar_t ch:w){if(ch==L'\t')c.body+=L"\n\n";else c.body+=ch;}}
 if((int)v.size()<textured)c.raster=dir/("texture-"+token+"-"+std::to_string(v.size())+".bmp");v.push_back(std::move(c));}while(v.size()<80&&std::getline(f,line));return v;
}
static std::vector<uint32_t> readRaster(const fs::path& path){
 if(path.empty())return {};std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=std::streamoff(54+W*H*4))return {};f.seekg(0);unsigned char header[54]{};if(!f.read(reinterpret_cast<char*>(header),54))return {};
 auto u32=[&](int n){return uint32_t(header[n])|(uint32_t(header[n+1])<<8)|(uint32_t(header[n+2])<<16)|(uint32_t(header[n+3])<<24);};
 if(header[0]!='B'||header[1]!='M'||u32(10)!=54||u32(14)!=40||u32(18)!=W||u32(22)!=uint32_t(-H)||header[26]!=1||header[27]!=0||header[28]!=32||header[29]!=0||u32(30)!=0)return {};
 std::vector<uint32_t> pixels(W*H);if(!f.read(reinterpret_cast<char*>(pixels.data()),W*H*4))return {};return pixels;
}
static std::vector<uint32_t> paint(const Card& c,int index,int count){
 if(auto pixels=readRaster(c.raster);!pixels.empty())return pixels;
 HDC dc=CreateCompatibleDC(nullptr);BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);if(!dc||!bmp||!bits)throw std::runtime_error("GDI allocation failed");auto old=SelectObject(dc,bmp);RECT all{0,0,W,H};FillRect(dc,&all,(HBRUSH)GetStockObject(WHITE_BRUSH));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(40,45,50));
 HFONT smallFont=CreateFontW(-24,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");HFONT title=CreateFontW(-62,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Georgia");HFONT body=CreateFontW(-37,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");auto oldfont=SelectObject(dc,smallFont);RECT r{54,43,W-54,90};std::wstring label=L"HYPERSPACE / "+std::to_wstring(index+1)+L" OF "+std::to_wstring(count);DrawTextW(dc,label.c_str(),-1,&r,DT_SINGLELINE|DT_NOPREFIX);SelectObject(dc,title);r={54,105,W-54,265};DrawTextW(dc,c.title.c_str(),-1,&r,DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS);HPEN pen=CreatePen(PS_SOLID,2,RGB(190,195,200));auto oldpen=SelectObject(dc,pen);MoveToEx(dc,54,274,nullptr);LineTo(dc,W-54,274);SelectObject(dc,body);r={54,302,W-54,H-60};DrawTextW(dc,c.body.c_str(),-1,&r,DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS);GdiFlush();std::vector<uint32_t> out((uint32_t*)bits,(uint32_t*)bits+W*H);for(auto& px:out)px|=0xff000000;SelectObject(dc,oldpen);SelectObject(dc,oldfont);SelectObject(dc,old);DeleteObject(pen);DeleteObject(smallFont);DeleteObject(title);DeleteObject(body);DeleteObject(bmp);DeleteDC(dc);return out;
}
// Browser chrome is drawn separately from untrusted document content.
static std::vector<uint32_t> paintChrome(bool keyboard,const std::wstring& address){
 HDC dc=CreateCompatibleDC(nullptr);
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;
 bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 void* bits=nullptr;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
 if(!dc||!bmp||!bits){if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);throw std::runtime_error("Chrome raster allocation failed");}
 auto old=SelectObject(dc,bmp);RECT all{0,0,W,H};
 HBRUSH bg=CreateSolidBrush(RGB(37,42,48));FillRect(dc,&all,bg);DeleteObject(bg);
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(250,250,250));
 // Physical surface has a different aspect ratio from its shared texture;
 // deliberately pre-stretch glyph height to compensate.
 HFONT font=CreateFontW(keyboard?-73:-172,keyboard?17:26,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
 auto oldfont=SelectObject(dc,font);
 HBRUSH cell=CreateSolidBrush(RGB(65,74,84));
 if(keyboard){
  RECT r{8,12,W*4/5-8,H/5-8};FillRect(dc,&r,cell);
  std::wstring visible=address.empty()?L"Enter website address":address.substr(address.size()>35?address.size()-35:0);
  DrawTextW(dc,visible.c_str(),-1,&r,DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
  RECT close{W*4/5+4,12,W-4,H/5-8};FillRect(dc,&close,cell);DrawTextW(dc,L"Cancel",-1,&close,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  for(int i=0;i<50;i++){int col=i%10,row=i/10;RECT k{col*W/10+2,H/5+row*(H*4/5)/5+5,(col+1)*W/10-2,H/5+(row+1)*(H*4/5)/5-5};FillRect(dc,&k,cell);DrawTextW(dc,hs::addressKeys[i],-1,&k,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
 }else{
  const wchar_t* labels[]={L"Back",L"Forward",L"Refresh",L"Address",L"Recenter",L"Layout",L"Live toggle",L"Stop VR"};
  for(int i=0;i<8;i++){int col=i%4,row=i/4;RECT r{col*W/4+5,row*H/2+10,(col+1)*W/4-5,(row+1)*H/2-10};FillRect(dc,&r,cell);DrawTextW(dc,labels[i],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
 }
 GdiFlush();std::vector<uint32_t> out((uint32_t*)bits,(uint32_t*)bits+W*H);for(auto& px:out)px|=0xff000000;
 SelectObject(dc,oldfont);SelectObject(dc,old);DeleteObject(cell);DeleteObject(font);DeleteObject(bmp);DeleteDC(dc);return out;
}
struct App{
 fs::path dir;XrInstance instance=XR_NULL_HANDLE;XrSession session=XR_NULL_HANDLE;XrSpace space=XR_NULL_HANDLE;XrActionSet actions=XR_NULL_HANDLE;XrAction next=XR_NULL_HANDLE,prev=XR_NULL_HANDLE,select=XR_NULL_HANDLE,aim=XR_NULL_HANDLE,analogTrigger=XR_NULL_HANDLE,move=XR_NULL_HANDLE;hs::StickStep stick;XrSpace aimSpace=XR_NULL_HANDLE;bool selectPressed=false,analogHeld=false;std::string sceneToken;int columns=0;std::string documentIdentity;uint64_t selectionId=0;XrSystemId system=XR_NULL_SYSTEM_ID;ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;std::vector<Card> cards;Card chrome;bool keyboard=false;std::wstring address;int current=0;bool running=false;int64_t format=0;uint32_t maxLayers=5;std::string runtime;fs::file_time_type stamp{};
 explicit App(fs::path d):dir(std::move(d)){}
 ~App(){if(chrome.chain)xrDestroySwapchain(chrome.chain);for(auto& c:cards)if(c.chain)xrDestroySwapchain(c.chain);if(aimSpace)xrDestroySpace(aimSpace);if(space)xrDestroySpace(space);if(session)xrDestroySession(session);if(actions)xrDestroyActionSet(actions);if(instance)xrDestroyInstance(instance);}
 XrPath path(const char* s){XrPath p;check(xrStringToPath(instance,s,&p),"xrStringToPath");return p;}
 void init(){const char* ext=XR_KHR_D3D11_ENABLE_EXTENSION_NAME;XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};strcpy_s(ci.applicationInfo.applicationName,"HyperSpace");strcpy_s(ci.applicationInfo.engineName,"Firefox Spatial Bridge");ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);ci.enabledExtensionCount=1;ci.enabledExtensionNames=&ext;check(xrCreateInstance(&ci,&instance),"xrCreateInstance (install/select OpenXR runtime)");XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};check(xrGetInstanceProperties(instance,&ip),"xrGetInstanceProperties");runtime=ip.runtimeName;
 XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};si.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;while(true){XrResult r=xrGetSystem(instance,&si,&system);if(r==XR_ERROR_FORM_FACTOR_UNAVAILABLE){status(dir,runtime+": waiting for headset");std::this_thread::sleep_for(std::chrono::seconds(2));continue;}check(r,"xrGetSystem");break;}XrSystemProperties sp{XR_TYPE_SYSTEM_PROPERTIES};check(xrGetSystemProperties(instance,system,&sp),"xrGetSystemProperties");maxLayers=std::min(5u,sp.graphicsProperties.maxLayerCount);if(!maxLayers)throw std::runtime_error("No composition layers available");status(dir,runtime+": headset detected: "+sp.systemName);
 PFN_xrGetD3D11GraphicsRequirementsKHR req=nullptr;check(xrGetInstanceProcAddr(instance,"xrGetD3D11GraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&req)),"D3D11 requirements function");XrGraphicsRequirementsD3D11KHR gr{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};check(req(instance,system,&gr),"D3D11 requirements");ComPtr<IDXGIFactory1> factory;hr(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"DXGI factory");ComPtr<IDXGIAdapter1> adapter;for(UINT i=0;factory->EnumAdapters1(i,&adapter)==S_OK;i++){DXGI_ADAPTER_DESC1 d{};adapter->GetDesc1(&d);if(!memcmp(&d.AdapterLuid,&gr.adapterLuid,sizeof(LUID)))break;adapter.Reset();}if(!adapter)throw std::runtime_error("OpenXR GPU not found");D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};D3D_FEATURE_LEVEL actual;hr(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,2,D3D11_SDK_VERSION,&device,&actual,&context),"D3D11CreateDevice");if(actual<gr.minFeatureLevel)throw std::runtime_error("GPU feature level too low");XrGraphicsBindingD3D11KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};binding.device=device.Get();XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO};sc.next=&binding;sc.systemId=system;check(xrCreateSession(instance,&sc,&session),"xrCreateSession");XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};rs.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;rs.poseInReferenceSpace.orientation.w=1;check(xrCreateReferenceSpace(session,&rs,&space),"xrCreateReferenceSpace");uint32_t n=0;check(xrEnumerateSwapchainFormats(session,0,&n,nullptr),"formats");std::vector<int64_t> formats(n);check(xrEnumerateSwapchainFormats(session,n,&n,formats.data()),"formats");for(auto f:{DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_R8G8B8A8_UNORM})if(std::find(formats.begin(),formats.end(),f)!=formats.end()){format=f;break;}if(!format)throw std::runtime_error("No compatible RGBA swapchain");setupActions();reload();}
 void setupActions(){XrActionSetCreateInfo a{XR_TYPE_ACTION_SET_CREATE_INFO};strcpy_s(a.actionSetName,"spatial_navigation");strcpy_s(a.localizedActionSetName,"Spatial navigation");check(xrCreateActionSet(instance,&a,&actions),"action set");auto make=[&](XrAction& out,const char* name,const char* label){XrActionCreateInfo i{XR_TYPE_ACTION_CREATE_INFO};i.actionType=XR_ACTION_TYPE_BOOLEAN_INPUT;strcpy_s(i.actionName,name);strcpy_s(i.localizedActionName,label);check(xrCreateAction(actions,&i,&out),"action");};make(prev,"previous","Previous panel");make(next,"next","Next panel");make(select,"select_link","Select link");XrActionCreateInfo tr{XR_TYPE_ACTION_CREATE_INFO};tr.actionType=XR_ACTION_TYPE_FLOAT_INPUT;strcpy_s(tr.actionName,"analog_select");strcpy_s(tr.localizedActionName,"Analog select trigger");check(xrCreateAction(actions,&tr,&analogTrigger),"analog trigger");XrActionCreateInfo mv{XR_TYPE_ACTION_CREATE_INFO};mv.actionType=XR_ACTION_TYPE_VECTOR2F_INPUT;strcpy_s(mv.actionName,"move_grid");strcpy_s(mv.localizedActionName,"Move spatial view");check(xrCreateAction(actions,&mv,&move),"move action");XrActionCreateInfo pose{XR_TYPE_ACTION_CREATE_INFO};pose.actionType=XR_ACTION_TYPE_POSE_INPUT;strcpy_s(pose.actionName,"right_aim");strcpy_s(pose.localizedActionName,"Right controller aim");check(xrCreateAction(actions,&pose,&aim),"aim action");auto bind=[&](const char* profile,const char* left,const char* right,const char* trigger,bool analog=false,const char* axis=nullptr){std::vector<XrActionSuggestedBinding> b={{prev,path(left)},{analog?analogTrigger:select,path(trigger)},{aim,path("/user/hand/right/input/aim/pose")}};if(right)b.push_back({next,path(right)});if(axis)b.push_back({move,path(axis)});XrInteractionProfileSuggestedBinding s{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};s.interactionProfile=path(profile);s.countSuggestedBindings=(uint32_t)b.size();s.suggestedBindings=b.data();const XrResult suggested=xrSuggestInteractionProfileBindings(instance,&s);if(XR_FAILED(suggested)){std::cerr<<"Binding suggestion rejected: "<<profile<<" ("<<suggested<<")\n";}};bind("/interaction_profiles/khr/simple_controller","/user/hand/left/input/select/click",nullptr,"/user/hand/right/input/select/click");bind("/interaction_profiles/oculus/touch_controller","/user/hand/left/input/x/click","/user/hand/right/input/a/click","/user/hand/right/input/trigger/value",true,"/user/hand/left/input/thumbstick");bind("/interaction_profiles/valve/index_controller","/user/hand/left/input/a/click","/user/hand/right/input/a/click","/user/hand/right/input/trigger/value",true,"/user/hand/left/input/thumbstick");bind("/interaction_profiles/htc/vive_controller","/user/hand/left/input/menu/click","/user/hand/right/input/menu/click","/user/hand/right/input/trigger/click",false,"/user/hand/left/input/trackpad");XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};at.countActionSets=1;at.actionSets=&actions;check(xrAttachSessionActionSets(session,&at),"attach actions");XrActionSpaceCreateInfo ai{XR_TYPE_ACTION_SPACE_CREATE_INFO};ai.action=aim;ai.poseInActionSpace.orientation.w=1;check(xrCreateActionSpace(session,&ai,&aimSpace),"aim space");}
 void reload(){std::error_code ec;auto time=fs::last_write_time(dir/L"scene.txt",ec);if(ec||time==stamp)return;std::string token,identity;int cols=0;auto updated=readScene(dir,token,cols,identity);if(updated.empty())return;for(auto& c:cards)if(c.chain)xrDestroySwapchain(c.chain);cards=std::move(updated);sceneToken=token;columns=cols;current=identity==documentIdentity?std::clamp(current,0,(int)cards.size()-1):0;documentIdentity=identity;stamp=time;}
 void texture(int i){auto& c=i==hs::ChromeIndex?chrome:cards.at(i);if(c.chain)return;XrSwapchainCreateInfo s{XR_TYPE_SWAPCHAIN_CREATE_INFO};s.createFlags=XR_SWAPCHAIN_CREATE_STATIC_IMAGE_BIT;s.usageFlags=XR_SWAPCHAIN_USAGE_SAMPLED_BIT|XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;s.format=format;s.sampleCount=1;s.width=W;s.height=H;s.faceCount=1;s.arraySize=1;s.mipCount=1;check(xrCreateSwapchain(session,&s,&c.chain),"create card swapchain");uint32_t n=0;check(xrEnumerateSwapchainImages(c.chain,0,&n,nullptr),"images");std::vector<XrSwapchainImageD3D11KHR> images(n,{XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});check(xrEnumerateSwapchainImages(c.chain,n,&n,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())),"images");uint32_t idx;XrSwapchainImageAcquireInfo a{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};check(xrAcquireSwapchainImage(c.chain,&a,&idx),"acquire");XrSwapchainImageWaitInfo w{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};w.timeout=XR_INFINITE_DURATION;check(xrWaitSwapchainImage(c.chain,&w),"wait image");auto px=i==hs::ChromeIndex?paintChrome(keyboard,address):paint(c,i,(int)cards.size());if(format==DXGI_FORMAT_R8G8B8A8_UNORM||format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)for(auto& p:px)p=(p&0xff00ff00)|((p&0xff)<<16)|((p>>16)&0xff);context->UpdateSubresource(images[idx].texture,0,nullptr,px.data(),W*4,0);context->Flush();XrSwapchainImageReleaseInfo r{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};check(xrReleaseSwapchainImage(c.chain,&r),"release");}
 void input(){selectPressed=false;XrActiveActionSet active{actions,XR_NULL_PATH};XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;if(xrSyncActions(session,&sync)!=XR_SUCCESS)return;auto pressed=[&](XrAction a){XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};g.action=a;XrActionStateBoolean b{XR_TYPE_ACTION_STATE_BOOLEAN};return XR_SUCCEEDED(xrGetActionStateBoolean(session,&g,&b))&&b.isActive&&b.changedSinceLastSync&&b.currentState;};if(pressed(prev))current=std::max(0,current-1);if(pressed(next)&&!cards.empty())current=std::min((int)cards.size()-1,current+1);selectPressed=pressed(select);XrActionStateGetInfo tg{XR_TYPE_ACTION_STATE_GET_INFO};tg.action=analogTrigger;XrActionStateFloat val{XR_TYPE_ACTION_STATE_FLOAT};if(XR_SUCCEEDED(xrGetActionStateFloat(session,&tg,&val))&&val.isActive){if(val.currentState>=.75f&&!analogHeld){analogHeld=true;selectPressed=true;}else if(val.currentState<.35f)analogHeld=false;}else analogHeld=false;XrActionStateGetInfo mg{XR_TYPE_ACTION_STATE_GET_INFO};mg.action=move;XrActionStateVector2f mv{XR_TYPE_ACTION_STATE_VECTOR2F};if(XR_SUCCEEDED(xrGetActionStateVector2f(session,&mg,&mv))&&mv.isActive){int step=stick.update(mv.currentState.x,mv.currentState.y);if(step)current=hs::navigateCard((int)cards.size(),current,columns,step==1?1:step==2?-1:0,step==3?-1:step==4?1:0);}else stick.held=false;}
 void pick(XrTime time){if(!selectPressed||sceneToken.empty()||!aimSpace)return;XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};if(XR_FAILED(xrLocateSpace(aimSpace,space,time,&loc))||(loc.locationFlags&(XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))!=(XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))return;const auto& p=loc.pose.position;const auto& q=loc.pose.orientation;const auto d=hs::rotate({q.x,q.y,q.z,q.w},{0,0,-1});float nearest=1000;int chosen=-1;hs::Hit hit{};
 if(maxLayers>1){auto h=hs::intersectQuad({p.x,p.y,p.z},d,keyboard?hs::KeyboardCenter:hs::ChromeCenter,keyboard?hs::KeyboardWidth:hs::ChromeWidth,keyboard?hs::KeyboardHeight:hs::ChromeHeight);
 if(h){nearest=h->distance;chosen=hs::ChromeIndex;hit=*h;}}
 for(int i:hs::visibleCards((int)cards.size(),current,columns,hs::contentLayerLimit(maxLayers))){if(i>=16||cards[i].raster.empty())continue;auto h=hs::intersectQuad({p.x,p.y,p.z},d,hs::cardCenter(i,current,columns),1.1f,1.5f);if(h&&h->distance<nearest){nearest=h->distance;chosen=i;hit=*h;}}if(chosen<0)return;
 if(keyboard&&chosen!=hs::ChromeIndex)return; // Modal address entry; no click-through.
 if(chosen==hs::ChromeIndex){
  if(keyboard){
   auto result=hs::editAddress(address,hs::keyboardCell(hit.u,hit.v));
   if(result==hs::EditResult::Submit){
    auto tmp=dir/L"address.tmp",dest=dir/L"address.txt";
    {std::ofstream f(tmp,std::ios::trunc);f<<sceneToken<<' '<<(GetTickCount64()*1000+(++selectionId%1000))<<' ';for(auto ch:address)f<<static_cast<char>(ch);if(!f)return;}
    if(!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return;
    address.clear();keyboard=false;
   }else if(result==hs::EditResult::Cancel)keyboard=false;
   if(result!=hs::EditResult::None&&chrome.chain){xrDestroySwapchain(chrome.chain);chrome.chain=XR_NULL_HANDLE;}
   return;
  }
  if(hit.u>=.75f&&hit.v<.5f){keyboard=true;address.clear();if(chrome.chain){xrDestroySwapchain(chrome.chain);chrome.chain=XR_NULL_HANDLE;}return;}
  if(hit.u<.25f&&hit.v>=.5f)current=0;
 }
 auto tmp=dir/L"selection.tmp",dest=dir/L"selection.txt";{std::ofstream f(tmp,std::ios::trunc);f.imbue(std::locale::classic());f<<sceneToken<<' '<<(GetTickCount64()*1000+(++selectionId%1000))<<' '<<chosen<<' '<<std::fixed<<std::setprecision(6)<<hit.u<<' '<<hit.v;if(!f)return;}MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH); }
 void loop(){bool done=false;while(!done){XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};while(xrPollEvent(instance,&e)==XR_SUCCESS){if(e.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){auto* s=reinterpret_cast<XrEventDataSessionStateChanged*>(&e);if(s->state==XR_SESSION_STATE_READY){XrSessionBeginInfo b{XR_TYPE_SESSION_BEGIN_INFO};b.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;check(xrBeginSession(session,&b),"begin session");running=true;status(dir,runtime+": stereo spatial session active");}else if(s->state==XR_SESSION_STATE_STOPPING){check(xrEndSession(session),"end session");running=false;status(dir,runtime+": session stopped");}else if(s->state==XR_SESSION_STATE_EXITING||s->state==XR_SESSION_STATE_LOSS_PENDING)done=true;}else if(e.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)done=true;e={XR_TYPE_EVENT_DATA_BUFFER};}if(done)break;if(!running){std::this_thread::sleep_for(std::chrono::milliseconds(50));continue;}reload();input();XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};XrFrameState frame{XR_TYPE_FRAME_STATE};check(xrWaitFrame(session,&wi,&frame),"wait frame");XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO};check(xrBeginFrame(session,&bi),"begin frame");std::vector<XrCompositionLayerQuad> quads;quads.reserve(maxLayers);if(frame.shouldRender&&!cards.empty()){pick(frame.predictedDisplayTime);for(int i:hs::visibleCards((int)cards.size(),current,columns,hs::contentLayerLimit(maxLayers))){texture(i);XrCompositionLayerQuad q{XR_TYPE_COMPOSITION_LAYER_QUAD};q.space=space;q.eyeVisibility=XR_EYE_VISIBILITY_BOTH;q.subImage.swapchain=cards[i].chain;q.subImage.imageRect.extent={W,H};q.pose.orientation.w=1;auto center=hs::cardCenter(i,current,columns);q.pose.position={center.x,center.y,center.z};q.size={1.1f,1.5f};quads.push_back(q);}
 if(maxLayers>1){texture(hs::ChromeIndex);XrCompositionLayerQuad q{XR_TYPE_COMPOSITION_LAYER_QUAD};q.space=space;q.eyeVisibility=XR_EYE_VISIBILITY_BOTH;q.subImage.swapchain=chrome.chain;q.subImage.imageRect.extent={W,H};q.pose.orientation.w=1;auto center=keyboard?hs::KeyboardCenter:hs::ChromeCenter;q.pose.position={center.x,center.y,center.z};q.size={keyboard?hs::KeyboardWidth:hs::ChromeWidth,keyboard?hs::KeyboardHeight:hs::ChromeHeight};quads.push_back(q);}
 }std::vector<const XrCompositionLayerBaseHeader*> ptr;for(auto& q:quads)ptr.push_back(reinterpret_cast<const XrCompositionLayerBaseHeader*>(&q));XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=frame.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;end.layerCount=(uint32_t)ptr.size();end.layers=ptr.data();check(xrEndFrame(session,&end),"end frame"); // Retain only neighboring textures to bound GPU memory.
 const auto visible=hs::visibleCards((int)cards.size(),current,columns,hs::contentLayerLimit(maxLayers));
 for(int i=0;i<(int)cards.size();i++)if(std::find(visible.begin(),visible.end(),i)==visible.end()&&cards[i].chain){xrDestroySwapchain(cards[i].chain);cards[i].chain=XR_NULL_HANDLE;}
 }status(dir,runtime+": session exited");}
};
int wmain(int argc,wchar_t** argv){if(argc!=2)return 2;
 if(std::wstring(argv[1])==L"--self-test"){
  // A hardware-independent executable/loader linkage smoke test. No runtime activation.
  uint32_t count=0;XrResult result=xrEnumerateApiLayerProperties(0,&count,nullptr);
  auto hit=hs::intersectQuad({0,0,0},{0,0,-1},{0,0,-2.1f},1.1f,1.5f);
  if(!hit||std::abs(hit->u-.5f)>1e-5f||hs::navigateCard(9,4,3,0,1)!=7)return 3;
  std::cout<<"HyperSpace native smoke test passed; loader enumeration result="<<result<<" layers="<<count<<" (no headset session tested)\n";return 0;
 }
 fs::path dir(argv[1]);try{App app(dir);app.init();app.loop();return 0;}catch(const std::exception& e){status(dir,std::string("OpenXR: ")+e.what());return 1;}}
