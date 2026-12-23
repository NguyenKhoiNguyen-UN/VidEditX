#include <vidui/vidui.h>
#include <vidui/algorithms.hpp>
#include <vidui/input_queue.hpp>
#include <vidui/vidui.hpp>
#include <vidui/icons.hpp>
#include <vidui/studio_layout.hpp>
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL: "<<#x<<" line "<<__LINE__<<'\n';std::exit(1);}}while(false)
int main(){
    auto a=vui_get_api(VUI_ABI_VERSION);CHECK(a&&a->struct_size==sizeof(vui_api));CHECK(vui_get_api(99)==nullptr);CHECK(std::strcmp(a->version,"0.1.0")==0);
    auto c=a->create();CHECK(c);CHECK(a->viewport(c,100,100)==VUI_OK);
    vui_style root{};root.rect={0,0,100,60};root.flags=VUI_CLIP;root.layout=VUI_ROW;root.gap=4;root.padding=2;root.background={1,1,1,1};
    auto r=a->add(c,0,&root);CHECK(r);
    vui_style child{};child.rect={0,0,20,0};child.flags=VUI_CLICKABLE;child.background={.5f,.5f,.5f,1};child.foreground={1,1,1,1};child.font_size=14;
    auto x=a->add(c,r,&child);child.flex=1;auto y=a->add(c,r,&child);CHECK(x&&y);
    CHECK(a->text(c,y,"UTF-8: \xc3\xa9")==VUI_OK);CHECK(a->build(c)==VUI_OK);
    CHECK(a->hit_test(c,5,5)==x);CHECK(a->hit_test(c,55,5)==y);CHECK(a->hit_test(c,55,70)==0);
    vui_stats s{};CHECK(a->stats(c,&s)==VUI_OK);auto passes=s.layout_passes;CHECK(a->build(c)==VUI_OK&&a->stats(c,&s)==VUI_OK&&s.layout_passes==passes);
    CHECK(a->event(c,VUI_EVENT_DOWN,5,5)==0);CHECK(a->event(c,VUI_EVENT_UP,55,5)==0);
    a->event(c,VUI_EVENT_DOWN,5,5);CHECK(a->event(c,VUI_EVENT_UP,5,5)==x);a->event(c,VUI_EVENT_TAB,0,0);CHECK(a->focus(c)==y);CHECK(a->event(c,VUI_EVENT_ENTER,0,0)==y);
    CHECK(a->animate(c,x,{0,0,40,0},1)==VUI_OK);CHECK(a->tick(c,0.5f)==VUI_OK);CHECK(a->build(c)==VUI_OK);CHECK(a->hit_test(c,28,5)==x);
    CHECK(a->tick(c,.5f)==VUI_OK);CHECK(a->build(c)==VUI_OK);CHECK(a->hit_test(c,40,5)==x);CHECK(a->hit_test(c,55,5)==y);
    root.flags|=VUI_DISABLED;CHECK(a->style(c,r,&root)==VUI_OK);CHECK(a->hit_test(c,5,5)==0);root.flags&=~VUI_DISABLED;CHECK(a->style(c,r,&root)==VUI_OK);
    CHECK(a->remove(c,r)==VUI_OK);CHECK(a->build(c)==VUI_OK);CHECK(a->command_count(c)==0);CHECK(a->stats(c,&s)==VUI_OK&&s.nodes==0);
    CHECK(a->remove(c,r)==VUI_INVALID);CHECK(a->viewport(c,-1,2)==VUI_INVALID);CHECK(a->build(nullptr)==VUI_INVALID);
    // Compact timeline labels: horizontal padding must not collapse a 15px line.
    vui_style compact{};compact.rect={0,0,80,15};compact.padding=8;compact.font_size=10;compact.foreground={1,1,1,1};compact.flags=VUI_CLICKABLE|VUI_CLIP;
    auto compact_id=a->add(c,0,&compact);CHECK(compact_id);CHECK(a->text(c,compact_id,"Clip name")==VUI_OK);CHECK(a->build(c)==VUI_OK);
    bool found=false;for(size_t i=0;i<a->command_count(c);++i){vui_command cmd{};CHECK(a->command(c,i,&cmd)==VUI_OK);if(cmd.type==VUI_DRAW_TEXT){found=true;CHECK(cmd.rect.h>=14.f);}}
    CHECK(found);
    compact.flags|=VUI_TEXT_CENTER|VUI_TEXT_BOLD;
    CHECK(a->style(c,compact_id,&compact)==VUI_OK);CHECK(a->build(c)==VUI_OK);
    found=false;for(size_t i=0;i<a->command_count(c);++i){vui_command cmd{};CHECK(a->command(c,i,&cmd)==VUI_OK);if(cmd.type==VUI_DRAW_TEXT){found=true;CHECK(cmd.source.x==1&&cmd.source.y==1);}}
    CHECK(found);
    size_t before=a->command_count(c);a->event(c,VUI_EVENT_DOWN,4,4);CHECK(a->build(c)==VUI_OK);CHECK(a->command_count(c)==before);
    a->event(c,VUI_EVENT_TAB,0,0);CHECK(a->build(c)==VUI_OK);CHECK(a->command_count(c)==before+1);
    for(uint32_t icon=1;icon<VUI_ICON_COUNT;++icon){CHECK(!vidui::icon_path(icon).empty());for(auto pt:vidui::icon_path(icon))CHECK((pt.x==-1&&pt.y==-1)||(pt.x>=0&&pt.x<=20&&pt.y>=0&&pt.y<=20));}
    CHECK(a->set_icon(c,compact_id,VUI_ICON_EXPORT)==VUI_OK);CHECK(a->build(c)==VUI_OK);
    bool icon_found=false;for(size_t i=0;i<a->command_count(c);++i){vui_command cmd{};CHECK(a->command(c,i,&cmd)==VUI_OK);if(cmd.type==VUI_DRAW_ICON){icon_found=true;CHECK(cmd.source.x==static_cast<float>(VUI_ICON_EXPORT));}}
    CHECK(icon_found);CHECK(a->set_icon(c,compact_id,VUI_ICON_COUNT)==VUI_INVALID);CHECK(a->set_icon(c,compact_id,VUI_ICON_NONE)==VUI_OK);
    a->destroy(c);
    auto range=vidui::visible_rows(100000,1000,480,24);CHECK(range.begin==39&&range.end==64);CHECK(vidui::visible_rows(10,999,30,10).end==10);
    vidui::IntervalIndex idx;idx.rebuild({{0,20,1},{5,8,2},{20,40,3},{3,3,4}});std::vector<uint32_t> out;idx.query(7,9,out);CHECK(out.size()==2&&out[0]==1&&out[1]==2);idx.query(20,21,out);CHECK(out.size()==1&&out[0]==3);
    vidui::InputQueue<3> q;vidui::InputEvent ev{};CHECK(q.push({VUI_EVENT_MOVE,1,1}));CHECK(q.push({VUI_EVENT_MOVE,2,3}));CHECK(q.size()==1);
    CHECK(q.push({VUI_EVENT_DOWN,2,3}));CHECK(q.push({VUI_EVENT_UP,2,3}));CHECK(!q.push({VUI_EVENT_TAB,0,0}));CHECK(q.pop(ev)&&ev.x==2&&ev.type==VUI_EVENT_MOVE);CHECK(q.pop(ev)&&ev.type==VUI_EVENT_DOWN);
    vidui::Context wrapped;CHECK(wrapped.add(0,vidui::button({0,0,20,20}),"Button")!=0);
    for(auto size: {std::pair{1366.f,728.f},std::pair{1366.f,768.f},std::pair{1280.f,720.f},std::pair{1152.f,640.f},std::pair{1920.f,1040.f}}){
        auto l=vidui::studio::Layout::make(size.first,size.second);
        CHECK(l.title==42&&l.workspaces==36&&l.status==22);
        CHECK(l.viewer_w()>500&&l.split()>l.top()+280);
        CHECK(l.timeline_x()>l.rail&&l.time_end()>l.timeline_x());
        CHECK(l.tab_x(5)+l.tab_w()<l.w-149);
        CHECK(l.project_x()>=365&&l.project_x()+l.project_w()<l.export_x()-116);
        CHECK(l.rail_y(4)+46<l.bottom()-42);
        CHECK(l.controls_x()>=l.viewer_x()+123&&l.controls_x()+108<=l.w-l.right-84);
        auto mapped=l.legacy({60,95,1540,780});
        CHECK(std::abs(mapped.x-l.rail)<.01f&&std::abs(mapped.y-l.top())<.01f);
        CHECK(std::abs(mapped.x+mapped.w-l.w)<.01f&&std::abs(mapped.y+mapped.h-l.bottom())<.01f);
    }
    std::cout<<"PASS: ABI, tree, flex, clipping, input, animation, cache, intervals, virtualization\n";
}
