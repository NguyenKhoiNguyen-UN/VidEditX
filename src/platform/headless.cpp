#include "../core/internal.hpp"
vui_renderer* native_create(void*,uint32_t,uint32_t){return nullptr;}
void native_destroy(vui_renderer*){}
int native_resize(vui_renderer*,uint32_t,uint32_t){return VUI_UNSUPPORTED;}
int native_present(vui_renderer*,vui_context*){return VUI_UNSUPPORTED;}
int native_dpi(vui_renderer*,float){return VUI_UNSUPPORTED;}
uint32_t native_hardware(const vui_renderer*){return 0;}
