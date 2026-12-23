#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <vidui/vidui.h>
#include <vidui/win32_chrome.hpp>
#include <vidui/studio_layout.hpp>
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
vidui::studio::Layout layout;bool legacy=false;bool playing=false,dirty=true;int active_clip=0,active_tab=1;
float playhead=735.f;vui_id play_id{},head_id{},preview_id{},time_id{},track_bg{},status_id{};
std::array<vui_id,6> tabs{};std::array<vui_id,5> rail_buttons{};std::array<vui_id,6> media{};std::unordered_map<vui_id,vui_style> styles;
std::string image_path;
std::unordered_map<vui_id,int> image_variants;
vui_id export_id{},min_id{},max_id{},close_id{},max_icon_id{},play_icon_id{};
HWND host_window{};
vui_id hover_chrome_id{},hover_nav_id{};bool tracking_mouse=false;
void apply_style(vui_id id){api->style(scene,id,&styles.at(id));}
void refresh_view();
vui_color color(unsigned h,float a=1){return {float((h>>16)&255)/255,float((h>>8)&255)/255,float(h&255)/255,a};}
constexpr unsigned bg=0x0f1115, panel=0x191c22,raised=0x22262d,border=0x30343c,muted=0xa0a8b4, white=0xf7f8f4,accent=0xc8f56e,selected=0x2d3c26,blue=0x88aaf1,purple=0xb49bef,orange=0xeba875;
vui_id node(float x,float y,float w,float h,unsigned fill=0,unsigned edge=0,const char* t=nullptr,float font=13,unsigned fg=white,bool clickable=false,vui_id parent=0){
    vui_style s{};s.rect={x,y,w,h};s.background=color(fill,fill?1.f:0.f);s.foreground=color(fg);s.border=color(edge,edge?1.f:0.f);s.border_width=edge?1.f:0.f;s.font_size=t?std::max(font+1.f,12.f):font;s.padding=t?std::min(4.f,std::max(1.f,w/8.f)):0.f;s.flags=VUI_CLIP|(clickable?VUI_CLICKABLE:0);if(legacy){s.rect=layout.legacy(s.rect);s.font_size=t?std::min(s.font_size,14.f):s.font_size;s.padding=std::min(s.padding,4.f);} auto id=api->add(scene,parent,&s);if(id){styles[id]=s;if(t)api->text(scene,id,t);}return id;
}
void label(float x,float y,float w,float h,const char* t,float size=13,unsigned c=white){node(x,y,w,h,0,0,t,size,c);}
void styled_label(float x,float y,float w,float h,const char* text,float size,unsigned fg,bool center=false,bool bold=false){
    auto id=node(x,y,w,h,0,0,text,size,fg);if(!id)return;
    auto& st=styles.at(id);st.font_size=size;st.padding=0;
    if(center)st.flags|=VUI_TEXT_CENTER;if(bold)st.flags|=VUI_TEXT_BOLD;apply_style(id);
}
constexpr int rail_workspaces[]={1,0,2,4,3};
vui_id icon_node(float x,float y,float size,uint32_t glyph,unsigned fg=muted){
    auto id=node(x,y,size,size,0,0,nullptr,13,fg);if(id){auto r=styles.at(id).rect;const float d=std::min(r.w,r.h);styles.at(id).rect={r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d};apply_style(id);api->set_icon(scene,id,glyph);}return id;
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
    api->image(scene,id,image_path.c_str(),crop(variant,styles.at(id).rect));
}
void titlebar(float x,float y,float w,const char* t){node(x,y,w,38,raised);node(x+12,y+13,3,12,accent);label(x+16,y,w-25,38,t,14);}
void line(float x,float y,float w,float h,unsigned c=border){node(x,y,w,h,c);}
void button(float x,float y,float w,float h,const char*t,bool primary=false){node(x,y,w,h,primary?accent:raised,border,t,12,primary?bg:white,false);}
void workspace_media();
void workspace_motion();
void workspace_color();
void workspace_audio();
void workspace_deliver();
void compact_title(float x,float y,float w,const char* text){
    node(x,y,w,32,raised);line(x+9,y+10,3,12,accent);label(x+15,y,w-22,32,text,13);
}
void build(){
    legacy=false;
    const auto& l=layout;const float W=l.w,H=l.h,R=l.rail,T=l.top(),B=l.bottom();
    node(0,0,W,H,bg);node(0,0,W,l.title,0x111318);line(0,l.title-1,W,1);
    icon_node(14,6,30,VUI_ICON_LOGO,accent);styled_label(46,0,85,l.title,"VidEditX",15,white,false,true);
    line(133,10,1,l.title-20,border);
    const char* menus[]={"File","Edit","View","Window","Help"};
    const float widths[]={39,39,43,60,40};
    float mx=143;for(int i=0;i<5;++i){styled_label(mx,0,widths[i],l.title,menus[i],12,muted,true);mx+=widths[i];}
    const float ex=l.export_x();
    styled_label(l.project_x(),3,l.project_w(),20,"Coastal Passage",14,white,true,true);
    styled_label(l.project_x(),23,l.project_w(),15,"Sequence 01",10,muted,true);
    if(W>=1270){node(ex-116,19,5,5,accent);styled_label(ex-105,0,96,l.title,"Demo ready",11,muted);}
    export_id=node(ex,6,98,30,accent,0,nullptr,12,bg,true);icon_node(ex+10,13,17,VUI_ICON_EXPORT,bg);styled_label(ex+35,6,58,30,"Export",12,bg,false,true);
    line(W-106,9,1,l.title-18,border);
    min_id=icon_button(W-102,0,34,l.title,VUI_ICON_MINIMIZE,0x111318,muted);
    max_id=icon_button(W-68,0,34,l.title,host_window&&IsZoomed(host_window)?VUI_ICON_RESTORE:VUI_ICON_MAXIMIZE,0x111318,muted,true,&max_icon_id);
    close_id=icon_button(W-34,0,34,l.title,VUI_ICON_CLOSE,0x111318,muted);
    node(0,l.title,W,l.workspaces,0x1a1d23);line(0,T-1,W,1);
    node(0,l.title,R,l.workspaces,0x14171c);line(R-1,l.title,1,l.workspaces,border);
    const char* tab_names[]={"Media","Edit","Motion","Color","Audio","Deliver"};
    const uint32_t tab_icons[]={VUI_ICON_MEDIA,VUI_ICON_EDIT,VUI_ICON_MOTION,VUI_ICON_COLOR,VUI_ICON_AUDIO,VUI_ICON_EXPORT};
    icon_node((R-18)/2,l.title+9,18,VUI_ICON_HOME,muted);
    for(int i=0;i<6;++i){float x=l.tab_x(i),tw=l.tab_w();bool sel=i==active_tab;unsigned fg=sel?accent:muted;
        tabs[i]=node(x,l.title+4,tw,28,sel?0x2b3425:0x1a1d23,0,nullptr,13,fg,true);
        icon_node(x+10,l.title+10,16,tab_icons[i],fg);styled_label(x+32,l.title+4,tw-34,28,tab_names[i],12,sel?white:muted,false,sel);
        if(sel)line(x,l.title+32,tw,2,accent);
    }
    styled_label(W-148,l.title+3,60,30,"Layout",11,muted,true);line(W-85,l.title+8,1,20,border);icon_node(W-76,l.title+10,16,VUI_ICON_GRID);icon_node(W-50,l.title+10,16,VUI_ICON_SLIDERS);icon_node(W-24,l.title+10,16,VUI_ICON_EXPAND);
    node(0,T,R,B-T,0x12151a);line(R-1,T,1,B-T,border);
    const char* side[]={"Media","Bins","Effects","Audio","Scopes"};
    const uint32_t rail_icons[]={VUI_ICON_MEDIA,VUI_ICON_FOLDER,VUI_ICON_MOTION,VUI_ICON_AUDIO,VUI_ICON_COLOR};
    for(int i=0;i<5;++i){float y=l.rail_y(i);bool sel=active_tab==rail_workspaces[i];unsigned fg=sel?accent:muted;
        rail_buttons[i]=node(4,y,R-8,46,sel?0x293526:0x12151a,0,nullptr,12,fg,true);
        if(sel)line(4,y,2,46,accent);
        icon_node((R-18)/2,y+5,18,rail_icons[i],fg);styled_label(2,y+25,R-4,17,side[i],10,fg,true,sel);
    }
    icon_node((R-18)/2,B-42,18,VUI_ICON_SETTINGS);styled_label(1,B-22,R-2,17,"Settings",10,muted,true);
    if(active_tab!=1){
        legacy=true;
        switch(active_tab){case 0:workspace_media();break;case 2:workspace_motion();break;case 3:workspace_color();break;case 4:workspace_audio();break;case 5:workspace_deliver();break;}
        legacy=false;
    }else{
        const float S=l.split(), X=l.viewer_x(), V=l.viewer_w(), I=W-l.right;
        const float tx=l.timeline_x(),tw=l.timeline_w();
        node(R,T,l.left,S-T,panel);compact_title(R,T,l.left,"Project media");icon_node(X-26,T+8,16,VUI_ICON_PLUS);
        node(R+10,T+41,l.left-20,29,0x111419,border);icon_node(R+18,T+48,15,VUI_ICON_SEARCH);label(R+39,T+41,l.left-53,29,"Search media",12,muted);
        label(R+7,T+75,l.left-65,24,"ALL CLIPS / 6",11,muted);icon_node(X-48,T+79,16,VUI_ICON_GRID,accent);icon_node(X-25,T+79,16,VUI_ICON_LIST);
        const char* names[]={"A001_C018","A001_C024","A001_C036","Drone_014","Forest_03","Harbor"};
        float cw=(l.left-30)/2,ch=std::max(20.f,std::min(cw*9/16,(S-T-125)/3-23));
        for(int i=0;i<6;++i){float x=R+10+(i%2)*(cw+10),y=T+101+(i/2)*(ch+25);media[i]=node(x,y,cw,ch,raised,i==active_clip?accent:border,nullptr,13,white,true);photo(media[i],i);label(x-3,y+ch,cw+5,23,names[i],10);}
        label(R+7,S-22,l.left-14,22,"6 media items",10,muted);
        node(X,T,V,S-T,0x0b0d10);compact_title(X,T,V,"PROGRAM / Sequence 01");
        const float bar=S-l.viewer_bar,available=bar-(T+32);
        const float pw=std::min(V-20,available*16/9),ph=pw*9/16;
        preview_id=node(X+(V-pw)/2,T+32+(available-ph)/2,pw,ph,0x111419,border);photo(preview_id,active_clip);
        node(X,bar,V,l.viewer_bar,raised);
        time_id=node(X+8,bar,115,l.viewer_bar,raised,0,"00:00:08:18",14,accent);
        if(V>=625)label(X+124,bar,103,l.viewer_bar,"/ 00:00:24:00",10,muted);
        const float cx=l.controls_x();
        icon_button(cx,bar+3,32,32,VUI_ICON_PREV,raised,muted,false);
        play_id=icon_button(cx+37,bar+3,34,32,VUI_ICON_PLAY,selected,accent,true,&play_icon_id);
        icon_button(cx+76,bar+3,32,32,VUI_ICON_NEXT,raised,muted,false);
        icon_button(I-84,bar+3,26,32,VUI_ICON_VOLUME,raised,muted,false);
        icon_button(I-56,bar+3,26,32,VUI_ICON_MONITOR,raised,muted,false);
        icon_button(I-28,bar+3,26,32,VUI_ICON_EXPAND,raised,muted,false);
        node(I,T,l.right,S-T,panel);compact_title(I,T,l.right,"Inspector");icon_node(W-25,T+8,16,VUI_ICON_MORE);
        for(int i=0;i<3;++i)label(I+6+i*71,T+34,70,27,i==0?"Video":i==1?"Audio":"Speed",12,i==0?accent:muted);
        line(I,T+62,l.right,1);compact_title(I,T+65,l.right,"Transform");
        const char* fl[]={"Position X","Position Y","Scale","Rotation","Blend mode","Opacity","Crop"};
        const char* fv[]={"960 px","540 px","100 %","0.0 deg","Normal","100 %","0 px"};
        const float rh=std::min(35.f,(S-T-106)/7);
        for(int i=0;i<7;++i){float y=T+101+i*rh;label(I+6,y,l.right*.48f-5,rh,fl[i],11,muted);node(I+l.right*.5f,y+2,l.right*.5f-10,rh-4,0x111419,border,fv[i],11);}
        node(R,S,W-R,B-S,panel);compact_title(R,S,W-R,"Timeline");
        label(R+88,S,98,32,"Sequence 01",10,muted);
        const uint32_t tools[]={VUI_ICON_CURSOR,VUI_ICON_RAZOR,VUI_ICON_SNAP,VUI_ICON_UNDO,VUI_ICON_REDO};
        for(int i=0;i<5;++i)icon_button(R+192+i*32,S+2,30,28,tools[i],i==0||i==2?selected:raised,i==0||i==2?accent:muted,false);
        label(W-145,S,135,32,"Zoom   --------",11,muted);
        const float ruler=S+32, rows=ruler+24,rh2=(B-rows)/5;
        node(R,ruler,l.track,24,raised);label(R+7,ruler,l.track-12,24,"TRACKS",10,muted);
        track_bg=node(tx,ruler,tw,B-ruler,0x171b21,0,nullptr,12,white,true);
        auto xpos=[&](float t){return tx+t*(l.time_end()-tx)/24;};
        for(int i=0;i<=12;++i){float x=xpos(i*2.f);line(x,ruler,1,B-ruler);char text[16];sprintf_s(text,"00:%02d",i*2);if(i<12)label(x+2,ruler,48,24,text,10,muted);}
        const char* track[]={"V3  Titles","V2  B-roll","V1  Main footage","A1  Location audio","A2  Music bed"};
        for(int i=0;i<5;++i){float y=rows+i*rh2;node(R,y,l.track,rh2,0x1a1e24,border);label(R+7,y,l.track-49,rh2,track[i],10);icon_node(tx-40,y+(rh2-15)/2,15,i<3?VUI_ICON_EYE:VUI_ICON_VOLUME);icon_node(tx-19,y+(rh2-15)/2,15,VUI_ICON_LOCK);line(tx,y,tw,1);}
        auto clip=[&](float start,float end,int row,unsigned tint,unsigned dark,const char* text,int v){
            float x=xpos(start),w=xpos(end)-x,y=rows+row*rh2+3,h=rh2-6;
            node(x,y,w,h,dark,tint);line(x,y,w,2,tint);label(x+1,y+1,w-2,std::min(19.f,h),text,10);
            if(v>=0&&h>24){int n=std::max(1,int(w/61));for(int j=0;j<n;++j){auto q=node(x+3+j*(w-6)/n,y+19,(w-6)/n-2,h-21,dark);photo(q,v);}}
            else if(v==-1&&h>20){for(int j=0;j<int((w-6)/3);++j){float a=std::min(h-19,5.f+9.f*std::abs(std::sin(j*.39f)*std::sin(j*.13f)));line(x+3+j*3,y+18+(h-18-a)/2,1,a,tint);}}
        };
        clip(1.45f,5.6f,0,purple,0x473b5a,"Opening title",-2);clip(13.7f,18.3f,0,purple,0x473b5a,"End card",-2);
        clip(4.8f,9.0f,1,blue,0x354162,"Drone_014",3);clip(12.6f,17.4f,1,blue,0x354162,"Forest_03",4);
        clip(0,9.6f,2,accent,0x34482e,"A001_C018",0);clip(9.65f,16.7f,2,accent,0x34482e,"A001_C024",1);clip(16.75f,22.9f,2,accent,0x34482e,"A001_C036",2);
        clip(0,22.9f,3,accent,0x34482e,"Location audio",-1);clip(1.7f,22.6f,4,orange,0x58442f,"Ambient score",-1);
        head_id=node(tx+(playhead-264)/1291*(l.time_end()-tx),ruler,2,B-ruler,accent);
    }
    node(0,B,W,l.status,0x12151a);status_id=node(6,B,W-170,l.status,0x12151a,0,"Ready / VidUI showcase; media engine not loaded",10,muted);label(W-126,B,120,l.status,"VidUI 0.1.0",10,muted);
}
void change_time(float x){if(!head_id||!time_id)return;playhead=std::clamp(x,264.f,1555.f);float tx=layout.timeline_x(),ruler=layout.split()+32;setrect(head_id,{tx+(playhead-264)/1291*(layout.time_end()-tx),ruler,2,layout.bottom()-ruler});int frames=int((playhead-264)/1291*24*24);char buf[32];sprintf_s(buf,"00:00:%02d:%02d",frames/24,frames%24);api->text(scene,time_id,buf);dirty=true;}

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
    label(x+8,y+h-37,155,37,"00:00:08:18",13,accent);
    label(x+w-145,y+h-37,135,37,"FIT /  1/2  /  16:9",11,muted);
    icon_button(x+w/2-55,y+h-34,32,30,VUI_ICON_PREV,raised,muted,false);icon_button(x+w/2-16,y+h-34,32,30,VUI_ICON_PLAY,selected,accent,false);icon_button(x+w/2+23,y+h-34,32,30,VUI_ICON_NEXT,raised,muted,false);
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
    styles.clear();image_variants.clear();tabs.fill(0);rail_buttons.fill(0);media.fill(0);play_id=head_id=preview_id=time_id=track_bg=status_id=export_id=min_id=max_id=close_id=max_icon_id=play_icon_id=hover_chrome_id=hover_nav_id=0;
    api->viewport(scene,layout.w,layout.h);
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
    for(int i=0;i<5;++i)if(id&&id==rail_buttons[i]){if(active_tab!=rail_workspaces[i]){active_tab=rail_workspaces[i];refresh_view();}return;}
    for(int i=0;i<6;++i){
        if(id&&id==tabs[i]){if(active_tab!=i){active_tab=i;refresh_view();}return;}
        if(id&&id==media[i]){active_clip=i;for(int j=0;j<6;++j)if(media[j])update_style(media[j],raised,j==i?accent:border,white);if(preview_id)photo(preview_id,i);dirty=true;return;}
    }
    if(active_tab==1&&x>=layout.timeline_x()&&y>=layout.split()+32&&y<layout.bottom())change_time(264+(x-layout.timeline_x())/(layout.time_end()-layout.timeline_x())*1291);
}
void resize(HWND hwnd,uint32_t w,uint32_t h){if(!renderer||!w||!h)return;
    const bool changed=layout.w!=float(w)||layout.h!=float(h);
    if(changed){const bool was_playing=playing;layout=vidui::studio::Layout::make(float(w),float(h));refresh_view();playing=was_playing&&play_id;if(playing)api->set_icon(scene,play_icon_id,VUI_ICON_PAUSE);}
    if(api->renderer_resize(renderer,w,h)!=VUI_OK){api->renderer_destroy(renderer);renderer=api->renderer_create(hwnd,w,h);}
    if(renderer)api->renderer_set_dpi(renderer,96.f);if(scene&&max_icon_id)api->set_icon(scene,max_icon_id,IsZoomed(hwnd)?VUI_ICON_RESTORE:VUI_ICON_MAXIMIZE);dirty=true;
}
void update_chrome_hover(vui_id id){
    if(!scene)return;
    auto nav_fill=[&](vui_id item,bool hover)->unsigned{
        for(int i=0;i<6;++i)if(item==tabs[i])return i==active_tab?0x2b3425:hover?0x252a32:0x1a1d23;
        for(int i=0;i<5;++i)if(item==rail_buttons[i])return active_tab==rail_workspaces[i]?0x293526:hover?0x22262d:0x12151a;
        return 0;
    };
    vui_id next=id&&nav_fill(id,false)?id:0;
    if(next!=hover_nav_id){
        if(hover_nav_id){styles.at(hover_nav_id).background=color(nav_fill(hover_nav_id,false));apply_style(hover_nav_id);}
        hover_nav_id=next;if(next){styles.at(next).background=color(nav_fill(next,true));apply_style(next);}dirty=true;
    }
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
        return vidui::win32::hit_test(hwnd,lp,1.f,1.f,{365,0,std::max(0.f,layout.export_x()-125-365),layout.title});
    case WM_SIZE: if(wp!=SIZE_MINIMIZED)resize(hwnd,LOWORD(lp),HIWORD(lp));return 0;
    case WM_GETMINMAXINFO:vidui::win32::minmax(hwnd,*reinterpret_cast<MINMAXINFO*>(lp),1152,640);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(hwnd,&ps);EndPaint(hwnd,&ps);dirty=true;return 0;}
    case WM_MOUSEMOVE:
        if(!tracking_mouse){TRACKMOUSEEVENT t{static_cast<DWORD>(sizeof(TRACKMOUSEEVENT)),TME_LEAVE,hwnd,0};tracking_mouse=TrackMouseEvent(&t)!=0;}
        if(scene)update_chrome_hover(api->hit_test(scene,GET_X_LPARAM(lp),GET_Y_LPARAM(lp)));
        return 0;
    case WM_MOUSELEAVE:tracking_mouse=false;update_chrome_hover(0);return 0;
    case WM_NCMOUSEMOVE:update_chrome_hover(0);return DefWindowProcW(hwnd,msg,wp,lp);
    case WM_LBUTTONDOWN:if(scene){SetCapture(hwnd);api->event(scene,VUI_EVENT_DOWN,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));dirty=true;}return 0;
    case WM_LBUTTONUP:if(scene){float x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);auto id=api->event(scene,VUI_EVENT_UP,x,y);ReleaseCapture();action(id,x,y);dirty=true;}return 0;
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
    WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"VidUIShowcase";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
    bool smoke=wcsstr(command,L"--smoke")!=nullptr;RECT client{0,0,1280,720};const DWORD window_style=vidui::win32::chrome_style;
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"VidUI 0.1.0 - Native framework showcase",window_style,0,0,1280,720,nullptr,nullptr,inst,nullptr);
    if(!hwnd){api->destroy(scene);return 4;}// Windows 11 supports a square-corner preference (ignore on older OS).
    vidui::win32::prefer_square_corner(hwnd);
    if(!smoke){MONITORINFO mi{};mi.cbSize=sizeof(mi);if(GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mi)){int ww=std::min(1280L,mi.rcWork.right-mi.rcWork.left),hh=std::min(720L,mi.rcWork.bottom-mi.rcWork.top);SetWindowPos(hwnd,nullptr,mi.rcWork.left+(mi.rcWork.right-mi.rcWork.left-ww)/2,mi.rcWork.top+(mi.rcWork.bottom-mi.rcWork.top-hh)/2,ww,hh,SWP_NOZORDER|SWP_NOACTIVATE);}}
    GetClientRect(hwnd,&client);renderer=api->renderer_create(hwnd,client.right,client.bottom);if(!renderer){DestroyWindow(hwnd);api->destroy(scene);if(!smoke)MessageBoxW(nullptr,L"Unable to initialize D3D11 renderer.",L"VidUI",MB_ICONERROR);return 5;}
    layout=vidui::studio::Layout::make(float(client.right),float(client.bottom));refresh_view();resize(hwnd,client.right,client.bottom);ShowWindow(hwnd,smoke?SW_HIDE:(show==SW_SHOWMINIMIZED?show:SW_MAXIMIZE));if(smoke){int r=renderer?api->renderer_present(renderer,scene):VUI_FAILED;api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return r==VUI_OK?0:6;}
    MSG msg{};auto last=std::chrono::steady_clock::now();bool running=true;int exit_code=0;
    while(running){while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){running=false;break;}TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(playing&&head_id){change_time(playhead+std::min(dt,.1f)*1291/24);if(playhead>=1555){playing=false;if(play_icon_id)api->set_icon(scene,play_icon_id,VUI_ICON_PLAY);}}
        if(dirty&&!IsIconic(hwnd)){if(!renderer||api->renderer_present(renderer,scene)!=VUI_OK){exit_code=7;break;}dirty=false;}
        if(playing)MsgWaitForMultipleObjectsEx(0,nullptr,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);else MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    if(renderer)api->renderer_destroy(renderer);DestroyWindow(hwnd);api->destroy(scene);return exit_code;
}
