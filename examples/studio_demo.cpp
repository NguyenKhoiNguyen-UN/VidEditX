#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <vidui/vidui.h>
#include <vidui/win32_chrome.hpp>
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
float scale=1.f, layout_x=1.f, layout_y=1.f;bool playing=false,dirty=true;int active_clip=0,active_tab=1;
float playhead=735.f;vui_id play_id{},head_id{},preview_id{},time_id{},track_bg{},status_id{};
std::array<vui_id,6> tabs{};std::array<vui_id,6> media{};std::unordered_map<vui_id,vui_style> styles;
std::string image_path;
std::unordered_map<vui_id,int> image_variants;
vui_id export_id{},min_id{},max_id{},close_id{},max_icon_id{},play_icon_id{};
HWND host_window{};
vui_id hover_chrome_id{};bool tracking_mouse=false;
vui_rect mapped(vui_rect r){return {r.x*layout_x,r.y*layout_y,r.w*layout_x,r.h*layout_y};}
vui_style mapped_style(vui_style s){s.rect=mapped(s.rect);return s;}
void apply_style(vui_id id){auto s=mapped_style(styles.at(id));api->style(scene,id,&s);}
void refresh_view();
vui_color color(unsigned h,float a=1){return {float((h>>16)&255)/255,float((h>>8)&255)/255,float(h&255)/255,a};}
constexpr unsigned bg=0x0f1115, panel=0x191c22,raised=0x22262d,border=0x30343c,muted=0xa0a8b4, white=0xf7f8f4,accent=0xc8f56e,selected=0x2d3c26,blue=0x88aaf1,purple=0xb49bef,orange=0xeba875;
vui_id node(float x,float y,float w,float h,unsigned fill=0,unsigned edge=0,const char* t=nullptr,float font=13,unsigned fg=white,bool clickable=false,vui_id parent=0){
    vui_style s{};s.rect={x,y,w,h};s.background=color(fill,fill?1.f:0.f);s.foreground=color(fg);s.border=color(edge,edge?1.f:0.f);s.border_width=edge?1.f:0.f;s.font_size=t?std::max(font+1.f,12.f):font;s.padding=t?std::min(6.f,std::max(1.f,w/8.f)):0.f;s.flags=VUI_CLIP|(clickable?VUI_CLICKABLE:0);auto transformed=mapped_style(s);auto id=api->add(scene,parent,&transformed);if(id){styles[id]=s;if(t)api->text(scene,id,t);}return id;
}
void label(float x,float y,float w,float h,const char* t,float size=13,unsigned c=white){node(x,y,w,h,0,0,t,size,c);}
vui_id icon_node(float x,float y,float size,uint32_t glyph,unsigned fg=muted){
    auto id=node(x,y,size,size,0,0,nullptr,13,fg);if(id)api->set_icon(scene,id,glyph);return id;
}
vui_id icon_button(float x,float y,float w,float h,uint32_t glyph,unsigned fill,unsigned fg,bool clickable=true,vui_id* child=nullptr){
    auto id=node(x,y,w,h,fill,0,nullptr,13,fg,clickable);
    auto p=icon_node(x+(w-17)/2,y+(h-17)/2,17,glyph,fg);
    if(child)*child=p;return id;
}
void update_style(vui_id id,unsigned fill,unsigned edge,unsigned textColor){auto& s=styles.at(id);s.background=color(fill);s.border=color(edge,edge?1.f:0.f);s.border_width=edge?1.f:0.f;s.foreground=color(textColor);apply_style(id);}
void setrect(vui_id id,vui_rect r){auto& s=styles.at(id);s.rect=r;apply_style(id);}
vui_rect crop(int variant,vui_rect dest){
    static constexpr int idx[]={0,1,2,5,3,4};
    int i=idx[variant%6];float tw=555.f,th=468.f;
    float ratio=dest.h>0?dest.w/dest.h:16.f/9.f;
    float w=std::min(tw,th*ratio),h=std::min(th,tw/ratio);
    return {float(i%3)*557.33f+1+(tw-w)*.5f,float(i/3)*470.5f+1+(th-h)*(variant==0?.83f:.5f),w,h};
}
void photo(vui_id id,int variant){
    if(!id)return;
    image_variants[id]=variant;
    api->image(scene,id,image_path.c_str(),crop(variant,mapped(styles.at(id).rect)));
}
void titlebar(float x,float y,float w,const char* t){node(x,y,w,38,raised);node(x+12,y+13,3,12,accent);label(x+16,y,w-25,38,t,14);}
void line(float x,float y,float w,float h,unsigned c=border){node(x,y,w,h,c);}
void button(float x,float y,float w,float h,const char*t,bool primary=false){node(x,y,w,h,primary?accent:raised,border,t,12,primary?bg:white,false);}
void workspace_media();
void workspace_motion();
void workspace_color();
void workspace_audio();
void workspace_deliver();
void build(){
    node(0,0,1600,900,bg);node(0,0,1600,53,0x111318);line(0,52,1600,1);
    icon_node(16,12,29,VUI_ICON_LOGO,accent);label(51,8,103,36,"VidEditX",18,white);label(159,8,290,36,"File     Edit     View     Window     Help",12,muted);
    label(700,4,250,24,"Coastal Passage",15);label(700,26,250,20,"Sequence 01  /  UI SHOWCASE",11,muted);
    node(1234,24,5,5,accent);label(1246,9,136,34,"Demo ready",12,muted);
    export_id=node(1388,10,116,33,accent,0,nullptr,12,bg,true);icon_node(1399,17,18,VUI_ICON_EXPORT,bg);label(1423,10,77,33,"Export",13,bg);
    min_id=icon_button(1510,7,29,40,VUI_ICON_MINIMIZE,0x111318,muted);
    max_id=icon_button(1540,7,29,40,host_window&&IsZoomed(host_window)?VUI_ICON_RESTORE:VUI_ICON_MAXIMIZE,0x111318,muted,true,&max_icon_id);
    close_id=icon_button(1570,7,29,40,VUI_ICON_CLOSE,0x111318,muted);
    node(0,53,1600,42,0x1a1d23);line(0,94,1600,1);const char* tab_names[]={"Media","Edit","Motion","Color","Audio","Deliver"};
    const uint32_t tab_icons[]={VUI_ICON_MEDIA,VUI_ICON_EDIT,VUI_ICON_MOTION,VUI_ICON_COLOR,VUI_ICON_AUDIO,VUI_ICON_EXPORT};
    icon_node(20,65,20,VUI_ICON_HOME,muted);
    for(int i=0;i<6;++i){float x=77+i*116.f;unsigned fg=i==active_tab?accent:muted;
        tabs[i]=node(x,58,108,31,i==active_tab?selected:0x1a1d23,0,nullptr,13,fg,true);
        icon_node(x+10,65,17,tab_icons[i],fg);label(x+32,58,74,31,tab_names[i],13,fg);
        if(i==active_tab)line(x,88,108,2,accent);
    }
    label(1425,58,56,32,"Layout",11,muted);icon_node(1482,65,18,VUI_ICON_GRID);icon_node(1516,65,18,VUI_ICON_SLIDERS);icon_node(1550,65,18,VUI_ICON_EXPAND);
    node(0,95,60,780,0x12151a);const char* side[]={"Media","Bins","FX","Audio","Scopes"};
    const uint32_t rail_icons[]={VUI_ICON_MEDIA,VUI_ICON_FOLDER,VUI_ICON_MOTION,VUI_ICON_AUDIO,VUI_ICON_COLOR};
    for(int i=0;i<5;++i){float y=108+i*66.f;bool sel=(active_tab==0&&i==1)||(active_tab==1&&i==0)||(active_tab==2&&i==2)||(active_tab==3&&i==4)||(active_tab==4&&i==3);
        unsigned fg=sel?accent:muted;node(6,y,48,51,sel?selected:0x15181d);icon_node(20,y+6,20,rail_icons[i],fg);label(6,y+27,48,21,side[i],10,fg);}
    icon_node(20,816,20,VUI_ICON_SETTINGS);label(5,839,55,23,"Settings",10,muted);
    if(active_tab!=1){
        switch(active_tab){case 0:workspace_media();break;case 2:workspace_motion();break;case 3:workspace_color();break;case 4:workspace_audio();break;case 5:workspace_deliver();break;}
        node(0,875,1600,25,0x12151a);status_id=node(8,875,1100,25,0x12151a,0,"Ready  /  VidUI visual showcase; media engine not loaded",10,muted);label(1430,875,162,25,"VidUI 0.1.0",10,muted);return;
    }
    node(60,95,300,460,panel);titlebar(60,95,300,"Project media");icon_node(329,105,18,VUI_ICON_PLUS);
    node(72,144,276,32,0x111419,border);icon_node(82,151,17,VUI_ICON_SEARCH);label(107,144,231,32,"Search media",12,muted);label(74,185,180,27,"ALL CLIPS   /   6",11,muted);icon_node(307,190,16,VUI_ICON_GRID,accent);icon_node(331,190,16,VUI_ICON_LIST);
    const char* names[]={"A001_C018","A001_C024","A001_C036","Drone_014","Forest_03","Harbor"};
    for(int i=0;i<6;++i){float x=72+float(i%2)*144,y=217+float(i/2)*105;media[i]=node(x,y,132,70,raised,i==active_clip?accent:border,nullptr,13,white,true);photo(media[i],i);label(x-7,y+70,143,28,names[i],11,white);}
    label(68,531,270,21,"6 media items  /  Demo assets",10,muted);
    node(360,95,920,460,0x0b0d10);titlebar(360,95,920,"PROGRAM  /  Sequence 01");
    preview_id=node(476,131,688,387,0x111419,border);photo(preview_id,active_clip);
    node(360,518,920,37,raised);time_id=node(370,518,191,37,raised,0,"00:00:08:18",15,accent);
    label(564,518,120,37,"/ 00:00:24:00",11,muted);icon_node(770,526,20,VUI_ICON_PREV);play_id=icon_button(803,521,39,30,VUI_ICON_PLAY,selected,accent,true,&play_icon_id);icon_node(858,526,20,VUI_ICON_NEXT);icon_node(1190,526,18,VUI_ICON_VOLUME);icon_node(1220,526,18,VUI_ICON_MONITOR);icon_node(1250,526,18,VUI_ICON_EXPAND);
    node(1280,95,320,460,panel);titlebar(1280,95,320,"Inspector");icon_node(1571,105,17,VUI_ICON_MORE);label(1292,143,295,28,"Video         Audio         Speed",13,accent);line(1280,172,320,1);
    const char* fl[]={"Position X","Position Y","Scale","Rotation","Blend mode","Opacity","Crop"};
    const char* fv[]={"960 px","540 px","100 %","0.0 deg","Normal","100 %","0 px"};
    titlebar(1280,181,320,"Transform");
    for(int i=0;i<7;++i){float y=223.f+i*43;label(1290,y,133,27,fl[i],12,muted);node(1435,y,151,27,0x111419,border,fv[i],12);}
    node(60,555,1540,320,panel);titlebar(60,555,1540,"Timeline");label(154,556,170,37,"Sequence 01",12,muted);icon_node(304,566,18,VUI_ICON_CURSOR,accent);icon_node(339,566,18,VUI_ICON_RAZOR);icon_node(374,566,18,VUI_ICON_SNAP,accent);icon_node(414,566,18,VUI_ICON_UNDO);icon_node(449,566,18,VUI_ICON_REDO);label(1405,556,178,37,"Zoom   ---------",12,muted);
    node(60,594,204,26,raised);label(69,594,160,26,"TRACKS",10,muted);
    track_bg=node(264,594,1336,280,0x171b21,0,nullptr,12,white,true);
    for(int i=0;i<13;++i){float x=264+i*107.6f;line(x,594,1,280);char t[16];sprintf_s(t,"00:%02d",i*2);label(x+2,594,65,25,t,10,muted);}
    const char* track[]={"V3    Titles / graphics","V2    B-roll","V1    Main footage","A1    Location audio","A2    Music bed"};
    for(int i=0;i<5;++i){float y=620+i*50.8f;node(60,y,204,50,0x1a1e24,border);label(69,y,158,50,track[i],12);icon_node(226,y+17,15,i<3?VUI_ICON_EYE:VUI_ICON_VOLUME);icon_node(246,y+17,15,VUI_ICON_LOCK);line(264,y,1336,1);}
    auto clip=[](float x,float y,float w,unsigned tint,unsigned dark,const char*t,int v){node(x,y,w,43,dark,tint);line(x,y,w,3,tint);label(x+1,y+1,w-2,18,t,10);if(v>=0){int n=std::max(1,int(w/70));for(int j=0;j<n;++j){auto q=node(x+4+j*(w-8)/n,y+19,(w-8)/n-2,22,dark);photo(q,v);}}else if(v==-1){for(int j=0;j<int(w/3);++j){float a=7.f+6.f*std::abs(std::sin(float(j)*.39f)*std::sin(float(j)*.13f));line(x+3+j*3,y+30-a/2,1,a,tint);}}};
    clip(342,624,225,purple,0x473b5a,"Opening title",-2);clip(1001,624,250,purple,0x473b5a,"End card",-2);clip(524,675,228,blue,0x354162,"Drone_014",3);clip(940,675,258,blue,0x354162,"Forest_03",4);
    clip(265,726,516,accent,0x34482e,"A001_C018",0);clip(783,726,381,accent,0x34482e,"A001_C024",1);clip(1166,726,331,accent,0x34482e,"A001_C036",2);
    clip(265,777,1233,accent,0x34482e,"Location audio",-1);clip(356,828,1121,orange,0x58442f,"Ambient score",-1);
    head_id=node(playhead,594,2,280,accent);
    node(0,875,1600,25,0x12151a);status_id=node(8,875,1100,25,0x12151a,0,"Ready  /  VidUI showcase; no media engine is loaded",10,muted);label(1430,875,162,25,"VidUI 0.1.0",10,muted);
}
void change_time(float x){if(!head_id||!time_id)return;playhead=std::clamp(x,264.f,1555.f);setrect(head_id,{playhead,594,2,280});int frames=int((playhead-264)/1291*24*24);char buf[32];sprintf_s(buf,"00:00:%02d:%02d",frames/24,frames%24);api->text(scene,time_id,buf);dirty=true;}

void list_item(float x,float y,float w,const char* title,const char* sub=nullptr,bool sel=false){
    node(x,y,w,42,sel?selected:raised,border);
    label(x+5,y+1,w-10,22,title,13,sel?accent:white);
    if(sub)label(x+5,y+22,w-10,18,sub,10,muted);
}
void program(float x,float y,float w,float h,bool transform=false){
    node(x,y,w,h,0x0b0d10);titlebar(x,y,w,"PROGRAM  /  Sequence 01");
    float iw=std::min(w-40,(h-80)*16.f/9.f),ih=iw*9.f/16.f;
    float ix=x+(w-iw)/2,iy=y+40+(h-80-ih)/2;
    preview_id=node(ix,iy,iw,ih,0x111419,border);photo(preview_id,active_clip);
    if(transform){
        float a=ix+35,b=iy+28,c=iw-70,d=ih-56;
        line(a,b,c,1,accent);line(a,b,1,d,accent);line(a,b+d,c,1,accent);line(a+c,b,1,d,accent);
        for(auto px:{a,a+c/2,a+c})for(auto py:{b,b+d})node(px-4,py-4,8,8,accent);
    }
    node(x,y+h-37,w,37,raised);
    label(x+8,y+h-37,190,37,"00:00:08:18",15,accent);
    label(x+w-145,y+h-37,135,37,"FIT /  1/2  /  16:9",11,muted);
    icon_node(x+w/2-45,y+h-29,20,VUI_ICON_PREV);icon_node(x+w/2-5,y+h-29,20,VUI_ICON_PLAY,accent);icon_node(x+w/2+35,y+h-29,20,VUI_ICON_NEXT);
}
void property(float x,float y,float w,const char* title,const char* value){
    label(x+8,y,w*.48f-8,28,title,12,muted);
    node(x+w*.49f,y,w*.51f-12,28,0x111419,border,value,12);
}
void graph_grid(float x,float y,float w,float h,int cols=10,int rows=5){
    node(x,y,w,h,0x111419,border);
    for(int i=1;i<cols;++i)line(x+w*i/cols,y,1,h,border);
    for(int i=1;i<rows;++i)line(x,y+h*i/rows,w,1,border);
}
void curve(float x,float y,float w,float h){
    for(int i=0;i<240;++i){float t=i/239.f,sm=t*t*(3-2*t);node(x+w*t,y+h*(.86f-.7f*sm),std::max(2.f,w/239.f+1),2,accent);}
    for(float t:{0.f,.5f,1.f}){float sm=t*t*(3-2*t);node(x+w*t-3,y+h*(.86f-.7f*sm)-3,7,7,accent);}
}
void workspace_media(){
    node(60,95,254,780,panel);titlebar(60,95,254,"Media bins");
    node(72,144,230,32,0x111419,border,"Search bins",12,muted);
    const char* bins[]={"All media     6","Camera A    3","Drone footage    1","B-roll    1","Audio    1","Sequences    1"};
    for(int i=0;i<6;++i)node(72,194+i*45,230,38,i==0?selected:raised,0,bins[i],13,i==0?accent:muted);
    label(72,502,220,27,"SMART BINS",11,muted);
    for(int i=0;i<3;++i)label(76,540+i*39,220,27,i==0?"Recently imported":i==1?"Used in timeline":"Unused media",12,muted);
    node(314,95,944,780,0x15181d);titlebar(314,95,944,"All media");
    node(1100,101,142,26,accent,border,"Import files",12,bg);
    label(330,142,160,32,"6 media items",13);node(510,143,300,33,0x111419,border,"Search footage and audio",12,muted);
    const char* names[]={"A001_C018","A001_C024","A001_C036","Drone_014","Forest_03","Harbor"};
    for(int i=0;i<6;++i){float x=332+(i%3)*304.f,y=194+(i/3)*244.f;node(x,y,294,230,raised,border);media[i]=node(x+1,y+1,292,153,raised,i==active_clip?accent:border,nullptr,13,white,true);photo(media[i],i);label(x+8,y+161,275,34,names[i],15);label(x+8,y+195,275,27,"Video  /  UHD 4K  /  24p",11,muted);}
    node(332,710,906,122,0x1a201a,0x495a3d);label(350,730,820,34,"Media import area",18);label(350,770,820,30,"Demo assets are bundled; importing media belongs to VidCore.",12,muted);
    node(1258,95,342,780,panel);titlebar(1258,95,342,"Clip details");
    preview_id=node(1272,150,314,176,raised,border);photo(preview_id,active_clip);
    label(1272,340,314,36,"Selected source clip",18);
    const char* l[]={"Resolution","Frame rate","Codec","Color space","Audio"};
    const char* v[]={"3840 x 2160","24 fps","H.264","Rec.709","Stereo"};
    for(int i=0;i<5;++i)property(1272,420+i*44,314,l[i],v[i]);
}
void workspace_motion(){
    node(60,95,300,460,panel);titlebar(60,95,300,"Effects");
    node(72,144,276,32,0x111419,border,"Search effects",12,muted);
    const char* n[]={"Transform","Motion blur","Glow","Gaussian blur","Vignette","Film grain","Chromatic shift"};
    for(int i=0;i<7;++i)list_item(72,201+i*46,276,n[i],i==0?"Position / scale / rotation":"Effect reference",i==0);
    program(360,95,920,460,true);node(1280,95,320,460,panel);titlebar(1280,95,320,"Inspector / Animation");
    const char* l[]={"Easing","Position X","Position Y","Scale","Rotation","Shutter"};
    const char* v[]={"Ease in-out","960 px","540 px","117 %","0.0 deg","180 deg"};
    for(int i=0;i<6;++i)property(1288,150+i*50,304,l[i],v[i]);
    node(60,555,1540,320,panel);titlebar(60,555,1540,"Keyframe editor  /  Transform / Scale");
    const char* params[]={"Position X","Position Y","Scale","Rotation","Opacity"};
    for(int i=0;i<5;++i)node(72,625+i*40,215,33,i==2?selected:raised,border,params[i],12,i==2?accent:white);
    graph_grid(300,625,1274,215,12,6);curve(313,625,1248,215);
    for(int i=0;i<13;++i){char t[24];sprintf_s(t,"%02ds",i*2);label(300+i*106.f,840,42,25,t,10,muted);}
}
void workspace_color(){
    node(60,95,300,460,panel);titlebar(60,95,300,"Grade stack");label(72,150,276,25,"NODE GRAPH",11,muted);
    for(int i=0;i<3;++i)node(76+i*90,198,80,46,i==1?selected:raised,i==1?accent:border,i==0?"Balance":i==1?"Look":"Grain",11);
    label(72,282,276,25,"LOOK PRESETS",11,muted);
    const char* n[]={"Neutral","Warm dusk","Cool coast","Soft contrast"};
    for(int i=0;i<4;++i){float x=72+(i%2)*138.f,y=315+(i/2)*104.f;auto img=node(x,y,132,72,raised,i==1?accent:border);photo(img,active_clip);label(x,y+72,132,23,n[i],11);}
    program(360,95,920,460);
    node(1280,95,320,460,panel);titlebar(1280,95,320,"Video scopes");
    label(1292,150,290,25,"RGB PARADE (synthetic)",11,muted);graph_grid(1298,184,282,150,6,5);
    for(int i=0;i<138;++i){float h=22+34*std::abs(std::sin(i*.17f)+.3f*std::cos(i*.51f));node(1300+i*2,260-h*.5f,1,h,i<46?0xed8a8a:i<92?0x95df78:blue);}
    label(1292,359,290,25,"VECTORSCOPE (synthetic)",11,muted);
    for(int i=0;i<100;++i){float a=i*6.28318f/100;node(1440+58*std::cos(a),452+58*std::sin(a),2,2,muted);}
    line(1382,452,116,1,border);line(1440,394,1,116,border);
    node(60,555,1540,320,panel);titlebar(60,555,1540,"Color correction  /  Primaries");
    for(int k=0;k<4;++k){float cx=150+k*170.f,cy=721;
       const unsigned cc[]={0xe57b72,0xe69b55,0xe5c65d,0x9bd463,0x67d4b1,0x78b8e8,0x9c8ae7,0xdb79cf};
       for(int i=0;i<96;++i){float a=i*6.28318f/96;node(cx+53*std::cos(a)-3,cy+53*std::sin(a)-3,7,7,cc[i/12]);}
       line(cx-42,cy,84,1,border);line(cx,cy-42,1,84,border);node(cx-3,cy-3,6,6,white);
       label(cx-42,cy+64,90,30,k==0?"Lift":k==1?"Gamma":k==2?"Gain":"Offset",13);
    }
    graph_grid(780,642,380,190,5,5);curve(790,642,360,190);
    const char* p[]={"Temperature","Tint","Contrast","Saturation","Exposure","Highlights"};
    for(int i=0;i<6;++i){float y=633+i*37.f;label(1210,y,365,22,p[i],12);line(1214,y+25,360,2,border);line(1214,y+25,180+i*10.f,2,accent);node(1392+i*10.f,y+20,7,10,accent);}
}
void workspace_audio(){
    node(60,95,966,455,panel);titlebar(60,95,966,"Audio timeline  /  Sequence 01");
    const char* names[]={"Location audio","Ambient score","Voice-over","Room tone"};
    const unsigned cols[]={accent,orange,blue,purple};
    for(int i=0;i<4;++i){float y=162+i*93.f;node(60,y,189,91,raised,border,names[i],13);node(249,y,765,91,0x171b21,border);float x=253+(i==2?150.f:0.f),w=i==2?360.f:750.f;
        node(x,y+6,w,81,0x26302a,cols[i]);label(x+4,y+8,w-8,20,names[i],11,cols[i]);for(int j=0;j<int(w/4);++j){float h=7+25*std::abs(std::sin(j*.11f+i)*std::cos(j*.47f));line(x+3+j*4,y+56-h*.5f,1,h,cols[i]);}
    }
    node(60,550,966,325,panel);titlebar(60,550,966,"Channel EQ  /  Location audio");graph_grid(87,610,655,230,9,4);curve(90,610,650,230);
    property(770,631,238,"Frequency","320 Hz");property(770,670,238,"Gain","-2.3 dB");property(770,709,238,"Q","1.20");
    node(1026,95,574,780,panel);titlebar(1026,95,574,"Track mixer");
    const char* tracks[]={"Location","Score","VO","Room","Master"};
    for(int k=0;k<5;++k){float x=1038+k*111.f;node(x,145,106,710,0x14181e,border);line(x,145,106,4,cols[k%4]);label(x+8,151,90,34,tracks[k],13);
       for(int i=0;i<3;++i)node(x+9,211+i*29.f,88,25,raised,border,i==0?"EQ":i==1?"Dynamics":"Limiter",11);
       label(x+9,305,88,27,"PAN",10,muted);line(x+13,340,80,2,muted);node(x+44,335,8,12,cols[k%4]);
       for(int i=0;i<20;++i)for(int c=0;c<2;++c)node(x+13+c*22.f,665-i*14.f,18,10,i<15-k?0x8bd36f:0x30343c);
       line(x+80,384,2,300,muted);node(x+67,430+k*26.f,27,10,cols[k%4]);label(x+12,704,90,32,"-3.0 dB",12);node(x+11,748,38,30,raised,border,"M",12);node(x+56,748,38,30,raised,border,"S",12);
    }
}
void workspace_deliver(){
    node(60,95,500,780,panel);titlebar(60,95,500,"Export settings");
    const char* presets[]={"Master","Social","Archive"};
    for(int i=0;i<3;++i)node(80+i*153.f,178,143,68,i==0?selected:raised,i==0?accent:border,presets[i],14,i==0?accent:white);
    titlebar(60,270,500,"Video");
    const char* l[]={"Format","Codec","Resolution","Frame rate","Rate control","Target bitrate","Color space"};
    const char* v[]={"MP4","H.264","3840 x 2160","24 fps","VBR / 2 pass","48 Mb/s","Rec.709"};
    for(int i=0;i<7;++i)property(80,317+i*39.f,460,l[i],v[i]);
    titlebar(60,602,500,"Audio");property(80,651,460,"Codec","AAC");property(80,690,460,"Sample rate","48 kHz");property(80,729,460,"Bitrate","320 kb/s");
    node(80,806,460,39,raised,border,"Render unavailable / VidCore not loaded",12,muted);
    node(560,95,1040,520,0x111419);titlebar(560,95,1040,"Export preview");
    preview_id=node(680,152,800,450,raised,border);photo(preview_id,active_clip);
    node(560,615,1040,260,panel);titlebar(560,615,1040,"Render queue");
    node(578,667,1004,78,raised,border);label(594,675,945,35,"No render job / this is a VidUI visual showcase",14);label(594,710,945,26,"Video rendering will be supplied by VidCore.",12,muted);
    node(578,775,1004,42,0x111419,border,"Export destination (demo only)",12,muted);
}
void refresh_view(){
    playing=false;
    if(scene)api->destroy(scene);
    scene=api->create();
    if(!scene)return;
    styles.clear();image_variants.clear();tabs.fill(0);media.fill(0);play_id=head_id=preview_id=time_id=track_bg=status_id=export_id=min_id=max_id=close_id=max_icon_id=play_icon_id=hover_chrome_id=0;
    api->viewport(scene,1600.f*layout_x,900.f*layout_y);
    build();
    if(active_tab==1)change_time(playhead);
    dirty=true;
}
void action(vui_id id,float x,float y){
    if(!scene)return;
    if(id&&id==min_id){if(host_window)ShowWindow(host_window,SW_MINIMIZE);return;}
    if(id&&id==max_id){if(host_window)ShowWindow(host_window,IsZoomed(host_window)?SW_RESTORE:SW_MAXIMIZE);return;}
    if(id&&id==close_id){if(host_window)PostMessageW(host_window,WM_CLOSE,0,0);return;}
    if(id&&id==export_id){active_tab=5;refresh_view();return;}
    if(id&&id==play_id){playing=!playing;if(play_icon_id)api->set_icon(scene,play_icon_id,playing?VUI_ICON_PAUSE:VUI_ICON_PLAY);dirty=true;}
    for(int i=0;i<6;++i){
        if(id&&id==tabs[i]){if(active_tab!=i){active_tab=i;refresh_view();}return;}
        if(id&&id==media[i]){active_clip=i;for(int j=0;j<6;++j)if(media[j])update_style(media[j],raised,j==i?accent:border,white);if(preview_id)photo(preview_id,i);dirty=true;return;}
    }
    if(active_tab==1&&((id&&id==track_bg)||(x>=264&&y>=594&&y<875)))change_time(x);
}
void resize(HWND hwnd,uint32_t w,uint32_t h){if(!renderer||!w||!h)return;scale=std::max(.5f,std::min(w/1600.f,h/900.f));layout_x=w/(1600.f*scale);layout_y=h/(900.f*scale);if(scene){api->viewport(scene,w/scale,h/scale);for(auto& entry:styles)apply_style(entry.first);for(const auto& [id,variant]:image_variants)api->image(scene,id,image_path.c_str(),crop(variant,mapped(styles.at(id).rect)));}if(api->renderer_resize(renderer,w,h)!=VUI_OK){api->renderer_destroy(renderer);renderer=api->renderer_create(hwnd,w,h);}if(renderer)api->renderer_set_dpi(renderer,scale*96.f);if(scene&&max_icon_id)api->set_icon(scene,max_icon_id,IsZoomed(hwnd)?VUI_ICON_RESTORE:VUI_ICON_MAXIMIZE);dirty=true;}
void update_chrome_hover(vui_id id){
    if(!scene)return;
    if(id!=min_id&&id!=max_id&&id!=close_id)id=0;
    if(id==hover_chrome_id)return;
    if(hover_chrome_id)update_style(hover_chrome_id,0x111318,0,muted);
    hover_chrome_id=id;
    if(id)update_style(id,id==close_id?0xa83747:raised,0,white);
    dirty=true;
}
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_NCCREATE:host_window=hwnd;return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_NCCALCSIZE: return 0; // render the complete frame in the client area
    case WM_NCHITTEST:
        // Only the center of the header drags; menu/export/window buttons stay client.
        return vidui::win32::hit_test(hwnd,lp,scale*layout_x,scale*layout_y,{450,0,765,53});
    case WM_SIZE: if(wp!=SIZE_MINIMIZED)resize(hwnd,LOWORD(lp),HIWORD(lp));return 0;
    case WM_GETMINMAXINFO:vidui::win32::minmax(hwnd,*reinterpret_cast<MINMAXINFO*>(lp),900,540);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(hwnd,&ps);EndPaint(hwnd,&ps);dirty=true;return 0;}
    case WM_MOUSEMOVE:
        if(!tracking_mouse){TRACKMOUSEEVENT t{static_cast<DWORD>(sizeof(TRACKMOUSEEVENT)),TME_LEAVE,hwnd,0};tracking_mouse=TrackMouseEvent(&t)!=0;}
        if(scene)update_chrome_hover(api->hit_test(scene,GET_X_LPARAM(lp)/scale,GET_Y_LPARAM(lp)/scale));
        return 0;
    case WM_MOUSELEAVE:tracking_mouse=false;update_chrome_hover(0);return 0;
    case WM_NCMOUSEMOVE:update_chrome_hover(0);return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_LBUTTONDOWN:if(scene){SetCapture(hwnd);api->event(scene,VUI_EVENT_DOWN,GET_X_LPARAM(lp)/scale,GET_Y_LPARAM(lp)/scale);dirty=true;}return 0;
    case WM_LBUTTONUP:if(scene){float x=GET_X_LPARAM(lp)/scale,y=GET_Y_LPARAM(lp)/scale;auto id=api->event(scene,VUI_EVENT_UP,x,y);ReleaseCapture();action(id,x/layout_x,y/layout_y);dirty=true;}return 0;
    case WM_CAPTURECHANGED:if(scene)api->event(scene,VUI_EVENT_CANCEL,0,0);return 0;
    case WM_KEYDOWN:if(scene){if(wp==VK_TAB){api->event(scene,VUI_EVENT_TAB,0,0);dirty=true;}else if(wp==VK_RETURN){action(api->event(scene,VUI_EVENT_ENTER,0,0),-1,-1);dirty=true;}else if(wp==VK_SPACE&&play_id){action(play_id,-1,-1);}}return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }return DefWindowProcW(hwnd,msg,wp,lp);
}
std::string utf8(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);if(n<=0)return {};std::string out(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,out.data(),n,nullptr,nullptr);out.pop_back();return out;}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR command,int show){
    if(!api||api->struct_size<sizeof(vui_api)||!api->set_icon)return 2;scene=api->create();if(!scene)return 3;
    wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,32768);if(n&&n<32768)image_path=utf8((std::filesystem::path(path).parent_path()/L"assets"/L"coast.jpg").wstring());
    build();WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"VidUIShowcase";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
    bool smoke=wcsstr(command,L"--smoke")!=nullptr;RECT client{0,0,1280,720};const DWORD window_style=vidui::win32::chrome_style;
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"VidUI 0.1.0 - Native framework showcase",window_style,0,0,1280,720,nullptr,nullptr,inst,nullptr);
    if(!hwnd){api->destroy(scene);return 4;}// Windows 11 supports a square-corner preference (ignore on older OS).
    vidui::win32::prefer_square_corner(hwnd);
    GetClientRect(hwnd,&client);renderer=api->renderer_create(hwnd,client.right,client.bottom);if(!renderer){DestroyWindow(hwnd);api->destroy(scene);if(!smoke)MessageBoxW(nullptr,L"Unable to initialize D3D11 renderer.",L"VidUI",MB_ICONERROR);return 5;}
    resize(hwnd,client.right,client.bottom);ShowWindow(hwnd,smoke?SW_HIDE:show);if(smoke){int r=renderer?api->renderer_present(renderer,scene):VUI_FAILED;api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return r==VUI_OK?0:6;}
    MSG msg{};auto last=std::chrono::steady_clock::now();bool running=true;int exit_code=0;
    while(running){while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){running=false;break;}TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(playing&&head_id){change_time(playhead+std::min(dt,.1f)*1291/24);if(playhead>=1555){playing=false;if(play_icon_id)api->set_icon(scene,play_icon_id,VUI_ICON_PLAY);}}
        if(dirty&&!IsIconic(hwnd)){if(!renderer||api->renderer_present(renderer,scene)!=VUI_OK){exit_code=7;break;}dirty=false;}
        if(playing)MsgWaitForMultipleObjectsEx(0,nullptr,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);else MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    if(renderer)api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return exit_code;
}
