#pragma once
#include <vidui/vidui.h>
#include <array>
#include <cstddef>
namespace vidui {
struct InputEvent { uint32_t type;float x,y; };
/* Single-thread queue. Collapse consecutive move events only. Never drop
   press/release/tab/enter: if full, caller must drain then retry. */
template<size_t Capacity=256>
class InputQueue {
    static_assert(Capacity>0);
    std::array<InputEvent,Capacity> buf_{};size_t head_{},len_{};
public:
    bool push(InputEvent e) noexcept {
        if(e.type==VUI_EVENT_MOVE&&len_){auto& last=buf_[(head_+len_-1)%Capacity];if(last.type==VUI_EVENT_MOVE){last=e;return true;}}
        if(len_==Capacity)return false;
        buf_[(head_+len_)%Capacity]=e;++len_;return true;
    }
    bool pop(InputEvent& e) noexcept{if(!len_)return false;e=buf_[head_];head_=(head_+1)%Capacity;--len_;return true;}
    size_t size()const noexcept{return len_;}
};
}
