#ifndef VIDUI_H
#define VIDUI_H

#include <stddef.h>
#include <stdint.h>
#ifdef _WIN32
# ifdef VUI_BUILD_DLL
#  define VUI_API __declspec(dllexport)
# elif defined(VUI_USE_DLL)
#  define VUI_API __declspec(dllimport)
# else
#  define VUI_API
# endif
#else
# define VUI_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define VUI_ABI_VERSION 1u
#define VUI_VERSION "0.1.0"
typedef struct vui_context vui_context;
typedef struct vui_renderer vui_renderer;
typedef uint32_t vui_id;
typedef struct vui_rect { float x,y,w,h; } vui_rect;
typedef struct vui_color { float r,g,b,a; } vui_color;
enum { VUI_OK=0,VUI_INVALID=1,VUI_UNSUPPORTED=2,VUI_FAILED=3 };
enum { VUI_ABSOLUTE=0,VUI_ROW=1,VUI_COLUMN=2 };
enum { VUI_HIDDEN=1u, VUI_DISABLED=2u, VUI_CLICKABLE=4u, VUI_CLIP=8u };
enum { VUI_DRAW_RECT=0,VUI_DRAW_TEXT=1,VUI_DRAW_IMAGE=2 };
enum { VUI_EVENT_MOVE=0,VUI_EVENT_DOWN=1,VUI_EVENT_UP=2,VUI_EVENT_CANCEL=3,VUI_EVENT_TAB=4,VUI_EVENT_ENTER=5 };
typedef struct vui_style {
    vui_rect rect;
    vui_color background, foreground, border;
    float border_width, font_size, padding, gap, flex;
    uint32_t layout, flags;
} vui_style;
typedef struct vui_command {
    uint32_t type;
    vui_rect rect, clip, source;
    vui_color color;
    float font_size;
    const char* text;
} vui_command;
typedef struct vui_stats {
    uint32_t nodes, visible, commands, layout_passes, paint_passes;
    uint64_t revision;
} vui_stats;

/* All memory belongs to the module owning it. Strings are UTF-8, copied on set.
   command() text pointers are borrowed until the next mutation/build/destroy.
   Single owner/UI thread applies to all calls for a context and its renderer. */
typedef struct vui_api {
    uint32_t abi_version, struct_size;
    const char* version;
    vui_context* (*create)(void);
    void (*destroy)(vui_context*);
    vui_id (*add)(vui_context*,vui_id,const vui_style*);
    int (*remove)(vui_context*,vui_id);
    int (*style)(vui_context*,vui_id,const vui_style*);
    int (*text)(vui_context*,vui_id,const char*);
    int (*image)(vui_context*,vui_id,const char*,vui_rect);
    int (*viewport)(vui_context*,float,float);
    int (*build)(vui_context*);
    size_t (*command_count)(const vui_context*);
    int (*command)(const vui_context*,size_t,vui_command*);
    vui_id (*hit_test)(vui_context*,float,float);
    vui_id (*event)(vui_context*,uint32_t,float,float);
    vui_id (*focus)(const vui_context*);
    int (*animate)(vui_context*,vui_id,vui_rect,float);
    int (*tick)(vui_context*,float);
    int (*stats)(const vui_context*,vui_stats*);
    vui_renderer* (*renderer_create)(void* hwnd, uint32_t width,uint32_t height);
    void (*renderer_destroy)(vui_renderer*);
    int (*renderer_resize)(vui_renderer*,uint32_t,uint32_t);
    int (*renderer_present)(vui_renderer*,vui_context*);
    int (*renderer_set_dpi)(vui_renderer*,float);
    uint32_t (*renderer_hardware)(const vui_renderer*);
} vui_api;
VUI_API const vui_api* vui_get_api(uint32_t abi_version);
#ifdef __cplusplus
}
#endif
#endif
