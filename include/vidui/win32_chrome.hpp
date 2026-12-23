#pragma once
#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <algorithm>
#include <vidui/vidui.h>

namespace vidui::win32 {
// Host-side native window chrome. The app draws the titlebar and its buttons;
// Windows continues to provide the system move/size/maximize behavior.
inline constexpr DWORD chrome_style =
    WS_POPUP | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
inline void prefer_square_corner(HWND hwnd) noexcept {
    // DWMWA_WINDOW_CORNER_PREFERENCE (33), DWMWCP_DONOTROUND (1).
    // Unsupported Windows versions return an HRESULT; no mandatory dependency.
    const DWORD no_rounding=1;
    DwmSetWindowAttribute(hwnd,33,&no_rounding,sizeof(no_rounding));
}
inline LRESULT hit_test(HWND hwnd,LPARAM screen_pos,float scale_x,float scale_y,
                        vui_rect draggable) noexcept {
    POINT p{GET_X_LPARAM(screen_pos),GET_Y_LPARAM(screen_pos)};
    ScreenToClient(hwnd,&p);RECT r{};GetClientRect(hwnd,&r);
    if(!IsZoomed(hwnd)){
        int edge=(std::max)(5,GetSystemMetrics(SM_CXSIZEFRAME)+GetSystemMetrics(SM_CXPADDEDBORDER));
        bool left=p.x<edge,right=p.x>=r.right-edge,top=p.y<edge,bottom=p.y>=r.bottom-edge;
        if(top&&left)return HTTOPLEFT;
        if(top&&right)return HTTOPRIGHT;
        if(bottom&&left)return HTBOTTOMLEFT;
        if(bottom&&right)return HTBOTTOMRIGHT;
        if(left)return HTLEFT;
        if(right)return HTRIGHT;
        if(top)return HTTOP;
        if(bottom)return HTBOTTOM;
    }
    if(scale_x>0&&scale_y>0){
        const float x=p.x/scale_x,y=p.y/scale_y;
        if(x>=draggable.x&&x<draggable.x+draggable.w&&y>=draggable.y&&y<draggable.y+draggable.h)return HTCAPTION;
    }
    return HTCLIENT;
}
inline void minmax(HWND hwnd,MINMAXINFO& info,LONG min_width,LONG min_height) noexcept {
    info.ptMinTrackSize={min_width,min_height};
    MONITORINFO mi{};mi.cbSize=sizeof(mi);
    if(GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mi)){
        info.ptMaxPosition={mi.rcWork.left-mi.rcMonitor.left,mi.rcWork.top-mi.rcMonitor.top};
        info.ptMaxSize={mi.rcWork.right-mi.rcWork.left,mi.rcWork.bottom-mi.rcWork.top};
    }
}
}
#endif
