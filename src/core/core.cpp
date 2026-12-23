#include "internal.hpp"
#include <new>
#include <cstring>
#include <limits>
namespace {
template<class F> int guarded(F f) noexcept {try{return f();}catch(...){return VUI_FAILED;}}
bool color_valid(vui_color c){return std::isfinite(c.r)&&std::isfinite(c.g)&&std::isfinite(c.b)&&std::isfinite(c.a);}
bool style_valid(const vui_style* s){return s&&finite(s->rect)&&color_valid(s->background)&&color_valid(s->foreground)&&color_valid(s->border)&&std::isfinite(s->padding)&&s->padding>=0&&std::isfinite(s->gap)&&s->gap>=0&&std::isfinite(s->flex)&&s->flex>=0&&std::isfinite(s->font_size)&&s->font_size>=0&&std::isfinite(s->border_width)&&s->border_width>=0&&s->layout<=VUI_COLUMN;}
void emit(vui_context& c,uint32_t type,vui_rect r,vui_rect clip,vui_color color,float size=0,const char* text=nullptr,vui_rect src={}){
    if(empty(intersect(r,clip))||color.a<=0)return;
    c.commands.push_back({type,r,clip,src,color,size,text});
}
struct Visit{vui_id id;vui_rect r,clip;bool enabled;};
void paint(vui_context& c,Visit v,std::vector<Visit>& work){
    auto& n=c.nodes[v.id]; if(!n.live||(n.style.flags&VUI_HIDDEN))return;
    auto r=v.r; n.absolute=r;n.clip=v.clip;
    bool enabled=v.enabled&&!(n.style.flags&VUI_DISABLED);
    n.interactive=enabled&&(n.style.flags&VUI_CLICKABLE);
    auto vis=intersect(r,v.clip);
    if(!empty(vis)){
        ++c.stats.visible;if(n.interactive)c.hits.push_back(v.id);
        emit(c,VUI_DRAW_RECT,r,v.clip,n.style.background);
        if(!n.image.empty())emit(c,VUI_DRAW_IMAGE,r,v.clip,{1,1,1,1},0,n.image.c_str(),n.source);
        if(n.icon!=VUI_ICON_NONE)emit(c,VUI_DRAW_ICON,r,v.clip,n.style.foreground,0,nullptr,{static_cast<float>(n.icon),0,0,0});
        if(!n.text.empty()){
            const float font=std::max(1.f,n.style.font_size);
            const float px=std::min(n.style.padding,std::max(0.f,(r.w-1.f)*.5f));
            // Compact labels retain enough vertical room for the glyph line.
            const float py=std::min(n.style.padding,std::max(0.f,(r.h-font*1.4f)*.5f));
            emit(c,VUI_DRAW_TEXT,{r.x+px,r.y+py,std::max(0.f,r.w-2*px),std::max(0.f,r.h-2*py)},intersect(r,v.clip),n.style.foreground,font,n.text.c_str(),{(n.style.flags&VUI_TEXT_CENTER)?1.f:0.f,(n.style.flags&VUI_TEXT_BOLD)?1.f:0.f,0,0});
        }
        float b=std::min(n.style.border_width,std::min(r.w,r.h)/2);
        if(b>0){auto col=n.style.border;emit(c,0,{r.x,r.y,r.w,b},v.clip,col);emit(c,0,{r.x,r.y+r.h-b,r.w,b},v.clip,col);emit(c,0,{r.x,r.y+b,b,std::max(0.f,r.h-2*b)},v.clip,col);emit(c,0,{r.x+r.w-b,r.y+b,b,std::max(0.f,r.h-2*b)},v.clip,col);}
        if(c.focus_visible&&c.focused==v.id){emit(c,0,{r.x,r.y,r.w,2},v.clip,{.78f,.96f,.43f,1});}
    }
    auto clip=(n.style.flags&VUI_CLIP)?vis:v.clip;if(empty(clip))return;
    auto p=n.style.padding,g=n.style.gap;auto inner=vui_rect{r.x+p,r.y+p,std::max(0.f,r.w-2*p),std::max(0.f,r.h-2*p)};
    bool row=n.style.layout==VUI_ROW, column=n.style.layout==VUI_COLUMN;
    float fixed=0,flex=0;size_t count=0;
    if(row||column)for(auto id:n.children){auto& ch=c.nodes[id];if(!ch.live||(ch.style.flags&VUI_HIDDEN))continue;++count;if(ch.style.flex>0)flex+=ch.style.flex;else fixed+=row?ch.style.rect.w:ch.style.rect.h;}
    float avail=std::max(0.f,(row?inner.w:inner.h)-fixed-(count>0?static_cast<float>(count-1)*g:0));
    // Append children in order, reverse interval for DFS (paint order).
    auto first=work.size();float pos=row?inner.x:inner.y;
    for(auto id:n.children){auto& ch=c.nodes[id];if(!ch.live||(ch.style.flags&VUI_HIDDEN))continue;auto a=ch.style.rect;
        if(row){a={pos,inner.y,a.w,a.h>0?std::min(a.h,inner.h):inner.h};if(ch.style.flex>0&&flex>0)a.w=avail*ch.style.flex/flex;pos+=a.w+g;}
        else if(column){a={inner.x,pos,a.w>0?std::min(a.w,inner.w):inner.w,a.h};if(ch.style.flex>0&&flex>0)a.h=avail*ch.style.flex/flex;pos+=a.h+g;}
        else {a.x+=inner.x;a.y+=inner.y;}
        work.push_back({id,a,clip,enabled});
    }
    std::reverse(work.begin()+static_cast<std::ptrdiff_t>(first),work.end());
}
vui_context* create() noexcept{try{auto c=std::make_unique<vui_context>();c->nodes[0].live=false;return c.release();}catch(...){return nullptr;}}
void destroy(vui_context* c) noexcept{delete c;}
vui_id add(vui_context* c,vui_id parent,const vui_style* s) noexcept{
    if(!c||!style_valid(s)||(parent&&!valid(c,parent))||c->nodes.size()>=std::numeric_limits<vui_id>::max())return 0;
    try{invalidate(c);auto id=static_cast<vui_id>(c->nodes.size());c->nodes.emplace_back();c->nodes.back().parent=parent;c->nodes.back().style=*s;
        try{c->nodes[parent].children.push_back(id);}catch(...){c->nodes.pop_back();throw;}++c->stats.nodes;return id;
    }catch(...){return 0;}
}
int remove(vui_context* c,vui_id id) noexcept{return guarded([&]{
    if(!valid(c,id))return VUI_INVALID;
    std::vector<vui_id> work{id};for(size_t i=0;i<work.size();++i){auto& n=c->nodes[work[i]];for(auto child:n.children)work.push_back(child);}
    auto p=c->nodes[id].parent;std::erase(c->nodes[p].children,id);
    for(auto i:work){if(c->nodes[i].live){c->nodes[i]=Node{};c->nodes[i].live=false;--c->stats.nodes;}}
    std::erase_if(c->animations,[&](auto a){return !valid(c,a.id);});if(!valid(c,c->focused))c->focused=0;if(!valid(c,c->pressed))c->pressed=0;invalidate(c);return VUI_OK;
});}
int style(vui_context*c,vui_id i,const vui_style*s) noexcept{return guarded([&]{if(!valid(c,i)||!style_valid(s))return VUI_INVALID;c->nodes[i].style=*s;invalidate(c);return VUI_OK;});}
int text(vui_context*c,vui_id i,const char*t) noexcept{return guarded([&]{if(!valid(c,i)||!t)return VUI_INVALID;auto& n=c->nodes[i];if(n.text!=t){n.text=t;invalidate(c);}return VUI_OK;});}
int image(vui_context*c,vui_id i,const char*t,vui_rect s) noexcept{return guarded([&]{if(!valid(c,i)||!t||!finite(s))return VUI_INVALID;c->nodes[i].image=t;c->nodes[i].source=s;invalidate(c);return VUI_OK;});}
int viewport(vui_context*c,float w,float h) noexcept{if(!c||!finite({0,0,w,h})||w<=0||h<=0)return VUI_INVALID;if(c->viewport.w!=w||c->viewport.h!=h){c->viewport={0,0,w,h};invalidate(c);}return VUI_OK;}
size_t command_count(const vui_context*c) noexcept{return c&&!c->dirty?c->commands.size():0;}
int command(const vui_context*c,size_t i,vui_command*out) noexcept{if(!c||c->dirty||!out||i>=c->commands.size())return VUI_INVALID;*out=c->commands[i];return VUI_OK;}
vui_id hit(vui_context*c,float x,float y) noexcept{if(build_scene(c)!=VUI_OK)return 0;for(auto it=c->hits.rbegin();it!=c->hits.rend();++it){auto& n=c->nodes[*it];if(inside(n.absolute,x,y)&&inside(n.clip,x,y))return *it;}return 0;}
vui_id event(vui_context*c,uint32_t e,float x,float y) noexcept{
    if(!c||build_scene(c)!=VUI_OK)return 0;
    auto h=hit(c,x,y);
    if(e==VUI_EVENT_MOVE)return h;
    if(e==VUI_EVENT_DOWN){c->pressed=h;c->focused=h;c->focus_visible=false;invalidate(c);}
    if(e==VUI_EVENT_UP){auto p=c->pressed;c->pressed=0;return p&&p==h?p:0;}
    if(e==VUI_EVENT_CANCEL)c->pressed=0;
    if(e==VUI_EVENT_TAB){c->focus_visible=true;auto& a=c->hits;if(a.empty())c->focused=0;else{auto it=std::find(a.begin(),a.end(),c->focused);c->focused=it==a.end()||++it==a.end()?a.front():*it;}invalidate(c);}
    if(e==VUI_EVENT_ENTER&&std::find(c->hits.begin(),c->hits.end(),c->focused)!=c->hits.end())return c->focused;
    return 0;
}
vui_id focus(const vui_context*c) noexcept{return c?c->focused:0;}
int animate(vui_context*c,vui_id id,vui_rect r,float seconds) noexcept{return guarded([&]{if(!valid(c,id)||!finite(r)||!std::isfinite(seconds)||seconds<=0)return VUI_INVALID;std::erase_if(c->animations,[&](auto a){return a.id==id;});c->animations.push_back({id,c->nodes[id].style.rect,r,0,seconds});return VUI_OK;});}
int tick(vui_context*c,float delta) noexcept{if(!c||!std::isfinite(delta)||delta<0)return VUI_INVALID;for(auto& a:c->animations){if(!valid(c,a.id))continue;a.elapsed=std::min(a.duration,a.elapsed+delta);float t=vidui::ease(a.elapsed/a.duration);auto f=[t](float x,float y){return x+(y-x)*t;};c->nodes[a.id].style.rect={f(a.from.x,a.to.x),f(a.from.y,a.to.y),f(a.from.w,a.to.w),f(a.from.h,a.to.h)};invalidate(c);}std::erase_if(c->animations,[&](auto a){return !valid(c,a.id)||a.elapsed>=a.duration;});return VUI_OK;}
int set_icon(vui_context*c,vui_id id,uint32_t icon) noexcept{if(!valid(c,id)||icon>=VUI_ICON_COUNT)return VUI_INVALID;if(c->nodes[id].icon!=icon){c->nodes[id].icon=icon;invalidate(c);}return VUI_OK;}
int stats(const vui_context*c,vui_stats*s) noexcept{if(!c||!s)return VUI_INVALID;*s=c->stats;return VUI_OK;}
}
int build_scene(vui_context* c){return guarded([&]{if(!c)return VUI_INVALID;if(!c->dirty)return VUI_OK;c->commands.clear();c->hits.clear();c->stats.visible=0;std::vector<Visit> work;work.reserve(64);
    auto& roots=c->nodes[0].children;for(auto it=roots.rbegin();it!=roots.rend();++it)work.push_back({*it,c->nodes[*it].style.rect,c->viewport,true});
    while(!work.empty()){auto v=work.back();work.pop_back();paint(*c,v,work);}
    c->stats.commands=static_cast<uint32_t>(c->commands.size());++c->stats.layout_passes;++c->stats.paint_passes;c->dirty=false;return VUI_OK;
});}
extern "C" VUI_API const vui_api* vui_get_api(uint32_t v){
    static const vui_api api{VUI_ABI_VERSION,sizeof(vui_api),VUI_VERSION,create,destroy,add,remove,style,text,image,viewport,build_scene,command_count,command,hit,event,focus,animate,tick,stats,native_create,native_destroy,native_resize,native_present,native_dpi,native_hardware,set_icon};
    return v==VUI_ABI_VERSION?&api:nullptr;
}
