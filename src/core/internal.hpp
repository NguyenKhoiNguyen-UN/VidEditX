#pragma once
#include <vidui/vidui.h>
#include <vidui/algorithms.hpp>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <memory>
struct Node {
    vui_id parent{}; std::vector<vui_id> children; vui_style style{};
    vui_rect absolute{},clip{},source{}; std::string text,image;
    uint32_t icon{};
    bool live=true, interactive=false;
};
struct Animation {vui_id id;vui_rect from,to;float elapsed,duration;};
struct vui_context {
    std::vector<Node> nodes{Node{}};
    std::vector<vui_command> commands;
    std::vector<vui_id> hits;
    std::vector<Animation> animations;
    vui_rect viewport{0,0,1,1};
    vui_id pressed{},focused{};
    bool focus_visible=false;
    bool dirty=true;
    vui_stats stats{};
};
inline bool valid(const vui_context* c,vui_id i){ return c&&i>0&&i<c->nodes.size()&&c->nodes[i].live; }
inline bool finite(vui_rect r){return std::isfinite(r.x)&&std::isfinite(r.y)&&std::isfinite(r.w)&&std::isfinite(r.h)&&r.w>=0&&r.h>=0;}
inline vui_rect intersect(vui_rect a,vui_rect b){float l=std::max(a.x,b.x),t=std::max(a.y,b.y),r=std::min(a.x+a.w,b.x+b.w),d=std::min(a.y+a.h,b.y+b.h);return {l,t,std::max(0.f,r-l),std::max(0.f,d-t)};}
inline bool inside(vui_rect r,float x,float y){return x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
inline bool empty(vui_rect r){return r.w<=0||r.h<=0;}
inline void invalidate(vui_context* c){c->dirty=true;++c->stats.revision;}
vui_renderer* native_create(void*,uint32_t,uint32_t);
void native_destroy(vui_renderer*);
int native_resize(vui_renderer*,uint32_t,uint32_t);
int native_present(vui_renderer*,vui_context*);
int native_dpi(vui_renderer*,float);
uint32_t native_hardware(const vui_renderer*);
int build_scene(vui_context*);
