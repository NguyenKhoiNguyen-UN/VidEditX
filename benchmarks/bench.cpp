#include <vidui/vidui.h>
#include <vidui/algorithms.hpp>
#include <chrono>
#include <iostream>
#include <vector>
int main(){
    using clock=std::chrono::steady_clock; auto api=vui_get_api(VUI_ABI_VERSION);if(!api)return 1;
    std::vector<vidui::Interval> items;items.reserve(100000);
    for(uint32_t i=0;i<100000;++i)items.push_back({int64_t(i)*100,int64_t(i)*100+250,i});
    vidui::IntervalIndex idx;auto t=clock::now();idx.rebuild(std::move(items));auto build=std::chrono::duration<double,std::milli>(clock::now()-t).count();
    std::vector<uint32_t> results;size_t total=0;t=clock::now();for(int i=0;i<10000;++i){idx.query(i*900,i*900+4000,results);total+=results.size();}
    auto query=std::chrono::duration<double,std::milli>(clock::now()-t).count();
    auto c=api->create();if(!c)return 2;api->viewport(c,1366,768);vui_style s{};s.background={.2f,.3f,.4f,1};s.flags=VUI_CLIP;
    for(int i=0;i<10000;++i){s.rect={float(i%40)*40,float(i/40)*32,32,25};if(!api->add(c,0,&s))return 3;}
    t=clock::now();if(api->build(c)!=VUI_OK)return 4;auto scene_build=std::chrono::duration<double,std::milli>(clock::now()-t).count();
    t=clock::now();for(int i=0;i<10000;++i)api->build(c);auto cached=std::chrono::duration<double,std::milli>(clock::now()-t).count();vui_stats stats{};api->stats(c,&stats);
    std::cout<<"Interval build (100k): "<<build<<" ms\n10k interval queries: "<<query<<" ms; matches="<<total<<"\nScene build (10k nodes): "<<scene_build<<" ms; visible="<<stats.visible<<" commands="<<stats.commands<<"\n10k clean builds: "<<cached<<" ms; actual passes="<<stats.layout_passes<<"\n";
    api->destroy(c);
}
