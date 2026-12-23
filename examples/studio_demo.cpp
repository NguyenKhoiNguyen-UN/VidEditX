#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <vidui/vidui.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#include <chrono>
#include <filesystem>
#include <unordered_map>

namespace {
const vui_api* api=vui_get_api(VUI_ABI_VERSION);
vui_context* scene{};vui_renderer* renderer{};
float scale=1.f;bool playing=false,dirty=true;int active_clip=0,active_tab=1;
float playhead=735.f;vui_id play_id{},head_id{},preview_id{},time_id{},track_bg{},status_id{};
std::array<vui_id,6> tabs{};std::array<vui_id,6> media{};std::unordered_map<vui_id,vui_style> styles;
std::string image_path;
vui_color color(unsigned h,float a=1){return {float((h>>16)&255)/255,float((h>>8)&255)/255,float(h&255)/255,a};}
constexpr unsigned bg=0x0f1115, panel=0x191c22,raised=0x22262d,border=0x30343c,muted=0xa0a8b4, white=0xf7f8f4,accent=0xc8f56e,selected=0x2d3c26,blue=0x88aaf1,purple=0xb49bef,orange=0xeba875;
vui_id node(float x,float y,float w,float h,unsigned fill=0,unsigned edge=0,const char* t=nullptr,float font=13,unsigned fg=white,bool clickable=false,vui_id parent=0){
    vui_style s{};s.rect={x,y,w,h};s.background=color(fill,fill?1.f:0.f);s.foreground=color(fg);s.border=color(edge,edge?1.f:0.f);s.border_width=edge?1.f:0.f;s.font_size=font;s.padding=t?8.f:0.f;s.flags=VUI_CLIP|(clickable?VUI_CLICKABLE:0);auto id=api->add(scene,parent,&s);if(id){styles[id]=s;if(t)api->text(scene,id,t);}return id;
}
void label(float x,float y,float w,float h,const char* t,float size=13,unsigned c=white){node(x,y,w,h,0,0,t,size,c);}
void update_style(vui_id id,unsigned fill,unsigned edge,unsigned textColor){auto& s=styles.at(id);s.background=color(fill);s.border=color(edge,edge?1.f:0.f);s.border_width=edge?1.f:0.f;s.foreground=color(textColor);api->style(scene,id,&s);}
void setrect(vui_id id,vui_rect r){auto& s=styles.at(id);s.rect=r;api->style(scene,id,&s);}
vui_rect crop(int variant){
    static constexpr int idx[]={0,1,2,5,3,4};int i=idx[variant%6];return {float(i%3)*557.33f+1,float(i/3)*470.5f+110,555,312};
}
void photo(vui_id id,int variant){api->image(scene,id,image_path.c_str(),crop(variant));}
void titlebar(float x,float y,float w,const char* t){node(x,y,w,38,raised);node(x+12,y+13,3,12,accent);label(x+16,y,w-25,38,t,14);}
void line(float x,float y,float w,float h,unsigned c=border){node(x,y,w,h,c);}
void button(float x,float y,float w,float h,const char*t,bool primary=false){node(x,y,w,h,primary?accent:raised,border,t,12,primary?bg:white,false);}
void build(){
    node(0,0,1600,900,bg);node(0,0,1600,53,0x111318);line(0,52,1600,1);
    label(12,8,140,36,"VidEditX",21,accent);label(159,8,290,36,"File     Edit     View     Window     Help",12,muted);
    label(700,4,250,24,"Coastal Passage",15);label(700,26,250,20,"Sequence 01  /  UI SHOWCASE",11,muted);
    label(1215,9,175,34,"VidUI 0.1.0  /  Demo",12,muted);button(1394,10,113,32,"Export",true);
    node(0,53,1600,42,0x1a1d23);line(0,94,1600,1);const char* tab_names[]={"Media","Edit","Motion","Color","Audio","Deliver"};
    for(int i=0;i<6;++i)tabs[i]=node(77+i*116,58,108,31,i==active_tab?selected:raised,0,tab_names[i],13,i==active_tab?accent:muted,true);
    label(1435,58,150,32,"Layout  /  16:9",12,muted);
    node(0,95,60,780,0x12151a);const char* side[]={"Media","Bins","FX","Audio","Scopes"};
    for(int i=0;i<5;++i)node(6,108+i*66,48,43,i==0?selected:0x15181d,0,side[i],10,i==0?accent:muted);
    label(5,825,55,30,"Settings",10,muted);
    node(60,95,300,460,panel);titlebar(60,95,300,"Project media");
    node(72,144,276,32,0x111419,border,"Search media",12,muted);label(74,185,250,27,"ALL CLIPS   /   6",11,muted);
    const char* names[]={"A001_C018","A001_C024","A001_C036","Drone_014","Forest_03","Harbor"};
    for(int i=0;i<6;++i){float x=72+float(i%2)*144,y=217+float(i/2)*105;media[i]=node(x,y,132,70,raised,i==0?accent:border,nullptr,13,white,true);photo(media[i],i);label(x-7,y+70,143,28,names[i],11,white);}
    label(68,531,270,21,"6 media items  /  Demo assets",10,muted);
    node(360,95,920,460,0x0b0d10);titlebar(360,95,920,"PROGRAM  /  Sequence 01");
    preview_id=node(476,131,688,387,0x111419,border);photo(preview_id,0);
    node(360,518,920,37,raised);time_id=node(370,518,191,37,raised,0,"00:00:08:18",15,accent);
    label(564,518,120,37,"/ 00:00:24:00",11,muted);play_id=node(803,521,39,30,selected,border,"Play",12,accent,true);label(757,520,45,31,"Prev",12,muted);label(843,520,45,31,"Next",12,muted);label(1135,518,137,37,"FIT /  1/2  /  16:9",11,muted);
    node(1280,95,320,460,panel);titlebar(1280,95,320,"Inspector");label(1292,143,295,28,"Video         Audio         Speed",13,accent);line(1280,172,320,1);
    const char* fl[]={"Position X","Position Y","Scale","Rotation","Blend mode","Opacity","Crop"};
    const char* fv[]={"960 px","540 px","100 %","0.0 deg","Normal","100 %","0 px"};
    titlebar(1280,181,320,"Transform");
    for(int i=0;i<7;++i){float y=223.f+i*43;label(1290,y,133,27,fl[i],12,muted);node(1435,y,151,27,0x111419,border,fv[i],12);}
    node(60,555,1540,320,panel);titlebar(60,555,1540,"Timeline");label(154,556,170,37,"Sequence 01",12,muted);label(390,556,210,37,"Select   /   Edit   /   Snap",12,accent);label(1405,556,178,37,"Zoom   ---------",12,muted);
    node(60,594,204,26,raised);label(69,594,160,26,"TRACKS",10,muted);
    track_bg=node(264,594,1336,280,0x171b21,0,nullptr,12,white,true);
    for(int i=0;i<13;++i){float x=264+i*107.6f;line(x,594,1,280);char t[16];sprintf_s(t,"00:%02d",i*2);label(x+2,594,65,25,t,10,muted);}
    const char* track[]={"V3    Titles / graphics","V2    B-roll","V1    Main footage","A1    Location audio","A2    Music bed"};
    for(int i=0;i<5;++i){float y=620+i*50.8f;node(60,y,204,50,0x1a1e24,border,track[i],12);line(264,y,1336,1);}
    auto clip=[](float x,float y,float w,unsigned tint,unsigned dark,const char*t,int v){node(x,y,w,43,dark,tint);line(x,y,w,3,tint);label(x+1,y+1,w-2,15,t,10);if(v>=0){int n=std::max(1,int(w/70));for(int j=0;j<n;++j){auto q=node(x+4+j*(w-8)/n,y+17,(w-8)/n-2,24,dark);photo(q,v);}}else if(v==-1){for(int j=0;j<int(w/3);++j){float a=7.f+6.f*std::abs(std::sin(float(j)*.39f)*std::sin(float(j)*.13f));line(x+3+j*3,y+30-a/2,1,a,tint);}}};
    clip(342,624,225,purple,0x473b5a,"Opening title",-2);clip(1001,624,250,purple,0x473b5a,"End card",-2);clip(524,675,228,blue,0x354162,"Drone_014",3);clip(940,675,258,blue,0x354162,"Forest_03",4);
    clip(265,726,516,accent,0x34482e,"A001_C018",0);clip(783,726,381,accent,0x34482e,"A001_C024",1);clip(1166,726,331,accent,0x34482e,"A001_C036",2);
    clip(265,777,1233,accent,0x34482e,"Location audio",-1);clip(356,828,1121,orange,0x58442f,"Ambient score",-1);
    head_id=node(playhead,594,2,280,accent);
    node(0,875,1600,25,0x12151a);status_id=node(8,875,1100,25,0x12151a,0,"Ready  /  VidUI showcase; no media engine is loaded",10,muted);label(1430,875,162,25,"VidUI 0.1.0",10,muted);
}
void change_time(float x){playhead=std::clamp(x,264.f,1555.f);setrect(head_id,{playhead,594,2,280});int frames=int((playhead-264)/1291*24*24);char buf[32];sprintf_s(buf,"00:00:%02d:%02d",frames/24,frames%24);api->text(scene,time_id,buf);dirty=true;}
void action(vui_id id,float x,float y){
    if(id==play_id){playing=!playing;api->text(scene,play_id,playing?"Stop":"Play");dirty=true;}
    for(int i=0;i<6;++i){if(id==tabs[i]){active_tab=i;for(int j=0;j<6;++j)update_style(tabs[j],j==i?selected:raised,0,j==i?accent:muted);std::string msg="Workspace selected: "+std::to_string(i+1)+" / visual showcase only";api->text(scene,status_id,msg.c_str());dirty=true;}
        if(id==media[i]){active_clip=i;for(int j=0;j<6;++j)update_style(media[j],raised,j==i?accent:border,white);photo(preview_id,i);dirty=true;}}
    if(id==track_bg||(x>=264&&y>=594&&y<875))change_time(x);
}
void resize(HWND hwnd,uint32_t w,uint32_t h){if(!renderer||!w||!h)return;scale=std::min(w/1600.f,h/900.f);scale=std::max(.5f,scale);api->viewport(scene,w/scale,h/scale);if(api->renderer_resize(renderer,w,h)!=VUI_OK){api->renderer_destroy(renderer);renderer=api->renderer_create(hwnd,w,h);}if(renderer)api->renderer_set_dpi(renderer,scale*96.f);dirty=true;}
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_SIZE: if(wp!=SIZE_MINIMIZED)resize(hwnd,LOWORD(lp),HIWORD(lp));return 0;
    case WM_GETMINMAXINFO: {auto p=reinterpret_cast<MINMAXINFO*>(lp);p->ptMinTrackSize={900,540};return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(hwnd,&ps);EndPaint(hwnd,&ps);dirty=true;return 0;}
    case WM_LBUTTONDOWN:if(scene){SetCapture(hwnd);api->event(scene,VUI_EVENT_DOWN,GET_X_LPARAM(lp)/scale,GET_Y_LPARAM(lp)/scale);dirty=true;}return 0;
    case WM_LBUTTONUP:if(scene){float x=GET_X_LPARAM(lp)/scale,y=GET_Y_LPARAM(lp)/scale;auto id=api->event(scene,VUI_EVENT_UP,x,y);ReleaseCapture();action(id,x,y);dirty=true;}return 0;
    case WM_CAPTURECHANGED:if(scene)api->event(scene,VUI_EVENT_CANCEL,0,0);return 0;
    case WM_KEYDOWN:if(scene){if(wp==VK_TAB){api->event(scene,VUI_EVENT_TAB,0,0);dirty=true;}else if(wp==VK_RETURN){action(api->event(scene,VUI_EVENT_ENTER,0,0),-1,-1);dirty=true;}else if(wp==VK_SPACE){action(play_id,-1,-1);}}return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }return DefWindowProcW(hwnd,msg,wp,lp);
}
std::string utf8(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);if(n<=0)return {};std::string out(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,out.data(),n,nullptr,nullptr);out.pop_back();return out;}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR command,int show){
    if(!api)return 2;scene=api->create();if(!scene)return 3;
    wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,32768);if(n&&n<32768)image_path=utf8((std::filesystem::path(path).parent_path()/L"assets"/L"coast.jpg").wstring());
    build();WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"VidUIShowcase";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
    bool smoke=wcsstr(command,L"--smoke")!=nullptr;RECT client{0,0,1280,720};AdjustWindowRect(&client,WS_OVERLAPPEDWINDOW,FALSE);HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"VidUI 0.1.0 - Native framework showcase",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,client.right-client.left,client.bottom-client.top,nullptr,nullptr,inst,nullptr);
    if(!hwnd){api->destroy(scene);return 4;}GetClientRect(hwnd,&client);renderer=api->renderer_create(hwnd,client.right,client.bottom);if(!renderer){DestroyWindow(hwnd);api->destroy(scene);if(!smoke)MessageBoxW(nullptr,L"Unable to initialize D3D11 renderer.",L"VidUI",MB_ICONERROR);return 5;}
    resize(hwnd,client.right,client.bottom);ShowWindow(hwnd,smoke?SW_HIDE:show);if(smoke){int r=renderer?api->renderer_present(renderer,scene):VUI_FAILED;api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return r==VUI_OK?0:6;}
    MSG msg{};auto last=std::chrono::steady_clock::now();bool running=true;int exit_code=0;
    while(running){while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){running=false;break;}TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(playing){change_time(playhead+std::min(dt,.1f)*1291/24);if(playhead>=1555){playing=false;api->text(scene,play_id,"Play");}}
        if(dirty&&!IsIconic(hwnd)){if(!renderer||api->renderer_present(renderer,scene)!=VUI_OK){exit_code=7;break;}dirty=false;}
        if(playing)MsgWaitForMultipleObjectsEx(0,nullptr,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);else MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    if(renderer)api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return exit_code;
}
