#pragma once
#include <vidui/vidui.h>
#include <stdexcept>
#include <utility>
namespace vidui {
/* Optional ergonomic header-only C++ client; DLL boundary remains the C ABI. */
constexpr vui_color rgb(unsigned c,float opacity=1.f) noexcept {
    return {float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f,opacity};
}
inline vui_style panel(vui_rect r,unsigned fill=0x191c22,uint32_t layout=VUI_ABSOLUTE,float padding=0,float gap=0) noexcept {
    vui_style s{};s.rect=r;s.background=rgb(fill);s.foreground=rgb(0xf7f8f4);s.font_size=13;s.layout=layout;s.padding=padding;s.gap=gap;s.flags=VUI_CLIP;return s;
}
inline vui_style button(vui_rect r,bool primary=false) noexcept {
    auto s=panel(r,primary?0xc8f56e:0x22262d,VUI_ABSOLUTE,8);
    s.foreground=rgb(primary?0x0f1115:0xf7f8f4);s.border=rgb(0x30343c);s.border_width=1;s.flags|=VUI_CLICKABLE;return s;
}
class Context {
    const vui_api* api_{};vui_context* handle_{};
public:
    explicit Context(const vui_api* api=vui_get_api(VUI_ABI_VERSION)): api_(api) {
        if(!api_||api_->abi_version!=VUI_ABI_VERSION||api_->struct_size<sizeof(vui_api)||!(handle_=api_->create()))throw std::runtime_error("VidUI ABI/context unavailable");
    }
    ~Context(){if(handle_)api_->destroy(handle_);}
    Context(const Context&)=delete;Context& operator=(const Context&)=delete;
    Context(Context&& o) noexcept:api_(o.api_),handle_(std::exchange(o.handle_,nullptr)){}
    Context& operator=(Context&& o) noexcept{if(this!=&o){if(handle_)api_->destroy(handle_);api_=o.api_;handle_=std::exchange(o.handle_,nullptr);}return *this;}
    [[nodiscard]] vui_context* get() const noexcept{return handle_;}
    [[nodiscard]] const vui_api* api()const noexcept{return api_;}
    vui_id add(vui_id parent,vui_style s,const char* text=nullptr) {
        auto n=api_->add(handle_,parent,&s);if(!n)throw std::runtime_error("VidUI node creation failed");
        if(text&&api_->text(handle_,n,text)!=VUI_OK){api_->remove(handle_,n);throw std::runtime_error("VidUI text failed");}return n;
    }
};
}
