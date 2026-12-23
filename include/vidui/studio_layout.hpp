#pragma once
#include <algorithm>
#include <vidui/vidui.h>

namespace vidui::studio {
// All dimensions are logical pixels. The host supplies the client size,
// not the monitor size. Chrome and sidebars stay bounded as the viewer grows.
struct Layout {
    float w=1366,h=728,rail=48,title=42,workspaces=36,status=22;
    float left=236,right=258,timeline=276,track=176,viewer_bar=38;
    float top() const {return title+workspaces;}
    float bottom() const {return h-status;}
    float split() const {return bottom()-timeline;}
    float viewer_x() const {return rail+left;}
    float viewer_w() const {return w-viewer_x()-right;}
    float timeline_x() const {return rail+track;}
    float timeline_w() const {return w-timeline_x();}
    float time_end() const {return w-12;}
    float tab_w() const {return w<1250?88:94;}
    float tab_x(int i) const {return rail+12+i*(tab_w()+6);}
    float export_x() const {return w-208;}
    float project_x() const {return w*.5f-100;}
    float project_w() const {return 200;}
    float rail_y(int i) const {return top()+9+i*54;}
    float controls_x() const {return viewer_x()+viewer_w()/2-54;}
    static Layout make(float width,float height){
        Layout a;
        a.w=std::max(width,1.f);a.h=std::max(height,1.f);
        a.left=std::clamp(width*.173f,188.f,272.f);
        a.right=std::clamp(width*.189f,214.f,310.f);
        a.timeline=std::clamp((height-a.top()-a.status)*.40f,196.f,350.f);
        a.track=width<1150?152:176;
        return a;
    }
    // Legacy mockup workspaces map only the body, not common title/nav/status.
    vui_rect legacy(vui_rect r) const {
        const float sx=(w-rail)/1540.f,sy=(bottom()-top())/780.f;
        return {rail+(r.x-60)*sx,top()+(r.y-95)*sy,r.w*sx,r.h*sy};
    }
};
}
