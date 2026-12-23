#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <d2d1_1helper.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include "../core/internal.hpp"
#include <vidui/icons.hpp>
#include <array>
#include <unordered_map>
#include <stdexcept>
#include <cstring>
using Microsoft::WRL::ComPtr;
namespace {
void check(HRESULT h){if(FAILED(h))throw std::runtime_error("graphics call failed");}
std::wstring wide(const char* t){if(!t||!*t)return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,t,-1,nullptr,0);if(n<=0)return L"\uFFFD";std::wstring s(static_cast<size_t>(n),L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,t,-1,s.data(),n);s.pop_back();return s;}
D2D1_RECT_F dr(vui_rect r){return D2D1::RectF(r.x,r.y,r.x+r.w,r.y+r.h);}
D2D1_COLOR_F dc(vui_color c){return D2D1::ColorF(std::clamp(c.r,0.f,1.f),std::clamp(c.g,0.f,1.f),std::clamp(c.b,0.f,1.f),std::clamp(c.a,0.f,1.f));}
struct Vertex{float x,y,r,g,b,a;};
constexpr size_t vertex_cap=6*4096;
struct CachedImage{ComPtr<ID2D1Bitmap1> bitmap;uint64_t bytes{};};
}
struct vui_renderer {
    HWND hwnd{};uint32_t width{},height{};float dpi=96.f;bool hardware=true,com_initialized=false;
    ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID3D11RenderTargetView> rtv;ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> il;ComPtr<ID3D11Buffer> vb;ComPtr<ID3D11BlendState> blend;ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID2D1Factory1> d2factory;ComPtr<ID2D1Device> d2device;ComPtr<ID2D1DeviceContext> d2;ComPtr<ID2D1Bitmap1> target;
    ComPtr<ID2D1SolidColorBrush> brush;ComPtr<IDWriteFactory> dw;ComPtr<IWICImagingFactory> wic;
    std::unordered_map<int,ComPtr<IDWriteTextFormat>> formats;
    std::unordered_map<std::wstring,ComPtr<IDWriteTextLayout>> layouts;
    std::array<ComPtr<ID2D1PathGeometry>,VUI_ICON_COUNT> icon_cache{};
    std::unordered_map<std::wstring,CachedImage> images;uint64_t image_bytes{};
    std::vector<Vertex> vertices;bool drawing2d=false;
    ~vui_renderer(){if(drawing2d&&d2)d2->EndDraw();if(ctx)ctx->ClearState();images.clear();for(auto& icon:icon_cache)icon.Reset();layouts.clear();formats.clear();wic.Reset();dw.Reset();brush.Reset();target.Reset();d2.Reset();d2device.Reset();d2factory.Reset();rtv.Reset();swap.Reset();ctx.Reset();dev.Reset();if(com_initialized)CoUninitialize();}
    void setup(HWND window,uint32_t w,uint32_t h){
        hwnd=window;width=w;height=h;vertices.reserve(vertex_cap);
        HRESULT cr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);com_initialized=SUCCEEDED(cr);if(FAILED(cr)&&cr!=RPC_E_CHANGED_MODE)check(cr);
        D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0},result{};
        auto make=[&](D3D_DRIVER_TYPE t){return D3D11CreateDevice(nullptr,t,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,3,D3D11_SDK_VERSION,dev.ReleaseAndGetAddressOf(),&result,ctx.ReleaseAndGetAddressOf());};
        if(FAILED(make(D3D_DRIVER_TYPE_HARDWARE))){hardware=false;check(make(D3D_DRIVER_TYPE_WARP));}
        ComPtr<IDXGIDevice> dx;check(dev.As(&dx));ComPtr<IDXGIAdapter> adapter;check(dx->GetAdapter(&adapter));ComPtr<IDXGIFactory2> factory;check(adapter->GetParent(IID_PPV_ARGS(&factory)));
        DXGI_SWAP_CHAIN_DESC1 desc{};desc.Width=w;desc.Height=h;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
        check(factory->CreateSwapChainForHwnd(dev.Get(),hwnd,&desc,nullptr,nullptr,&swap));factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
        D2D1_FACTORY_OPTIONS opts{};check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,__uuidof(ID2D1Factory1),&opts,reinterpret_cast<void**>(d2factory.GetAddressOf())));
        check(d2factory->CreateDevice(dx.Get(),&d2device));check(d2device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&d2));check(d2->CreateSolidColorBrush(D2D1::ColorF(1,1,1,1),&brush));
        check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.GetAddressOf())));
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
        const char* shader=R"(struct V{float2 p:POSITION;float4 c:COLOR;};struct P{float4 p:SV_POSITION;float4 c:COLOR;};P vert(V i){P o;o.p=float4(i.p,0,1);o.c=i.c;return o;}float4 frag(P i):SV_TARGET{return i.c;})";
        ComPtr<ID3DBlob> a,b,err;check(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"vert","vs_4_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&a,&err));
        check(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"frag","ps_4_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&b,&err));
        check(dev->CreateVertexShader(a->GetBufferPointer(),a->GetBufferSize(),nullptr,&vs));check(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC in[]={{"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0}};
        check(dev->CreateInputLayout(in,2,a->GetBufferPointer(),a->GetBufferSize(),&il));
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=static_cast<UINT>(vertex_cap*sizeof(Vertex));bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;check(dev->CreateBuffer(&bd,nullptr,&vb));
        D3D11_BLEND_DESC bl{};auto& rt=bl.RenderTarget[0];rt.BlendEnable=TRUE;rt.SrcBlend=D3D11_BLEND_SRC_ALPHA;rt.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;rt.BlendOp=D3D11_BLEND_OP_ADD;rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;check(dev->CreateBlendState(&bl,&blend));
        D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=TRUE;check(dev->CreateRasterizerState(&rs,&raster));
        targets();
    }
    void targets(){
        ComPtr<ID3D11Texture2D> back;check(swap->GetBuffer(0,IID_PPV_ARGS(&back)));check(dev->CreateRenderTargetView(back.Get(),nullptr,&rtv));ComPtr<IDXGISurface> surf;check(back.As(&surf));
        auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET|D2D1_BITMAP_OPTIONS_CANNOT_DRAW,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),dpi,dpi);
        check(d2->CreateBitmapFromDxgiSurface(surf.Get(),&props,&target));d2->SetTarget(target.Get());d2->SetDpi(dpi,dpi);
    }
    void end2d(){if(drawing2d){drawing2d=false;check(d2->EndDraw());}}
    void flush(){
        if(vertices.empty())return;end2d();D3D11_MAPPED_SUBRESOURCE map{};check(ctx->Map(vb.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));memcpy(map.pData,vertices.data(),vertices.size()*sizeof(Vertex));ctx->Unmap(vb.Get(),0);
        ID3D11RenderTargetView* rt=rtv.Get();ctx->OMSetRenderTargets(1,&rt,nullptr);ctx->OMSetBlendState(blend.Get(),nullptr,0xffffffff);ctx->RSSetState(raster.Get());D3D11_VIEWPORT viewport{0,0,static_cast<float>(width),static_cast<float>(height),0,1};ctx->RSSetViewports(1,&viewport);
        UINT stride=sizeof(Vertex),offset=0;ID3D11Buffer* buf=vb.Get();ctx->IASetVertexBuffers(0,1,&buf,&stride,&offset);ctx->IASetInputLayout(il.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);ctx->Draw(static_cast<UINT>(vertices.size()),0);vertices.clear();
    }
    void solid(vui_rect r,vui_color c){
        if(empty(r))return;end2d();if(vertices.size()+6>vertex_cap)flush();
        const float sx=dpi/96.f*2.f/width,sy=dpi/96.f*2.f/height;
        auto v=[&](float x,float y){return Vertex{x*sx-1,1-y*sy,c.r,c.g,c.b,c.a};};
        auto a=v(r.x,r.y),b=v(r.x+r.w,r.y),d=v(r.x,r.y+r.h),e=v(r.x+r.w,r.y+r.h);
        vertices.insert(vertices.end(),{a,b,d,d,b,e});
    }
    void begin2d(){flush();if(!drawing2d){ctx->OMSetRenderTargets(0,nullptr,nullptr);d2->BeginDraw();drawing2d=true;}}
    IDWriteTextLayout* layout(const vui_command& c){
        auto str=wide(c.text);const bool centered=c.source.x!=0,bold=c.source.y!=0;int k=std::clamp(static_cast<int>(c.font_size*8+.5f),8,1024);
        const int format_key=k*4+(centered?1:0)+(bold?2:0);
        std::wstring key=std::to_wstring(format_key)+L":"+std::to_wstring(c.rect.w)+L":"+std::to_wstring(c.rect.h)+L":"+str;
        auto it=layouts.find(key);if(it!=layouts.end())return it->second.Get();
        if(layouts.size()>=512)layouts.clear();
        auto& f=formats[format_key];if(!f){check(dw->CreateTextFormat(L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,k/8.f,L"en-US",&f));f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);f->SetTextAlignment(centered?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING);}
        ComPtr<IDWriteTextLayout> l;check(dw->CreateTextLayout(str.c_str(),static_cast<UINT32>(str.size()),f.Get(),std::max(1.f,c.rect.w),std::max(1.f,c.rect.h),&l));auto ptr=l.Get();layouts.emplace(std::move(key),std::move(l));return ptr;
    }
    ID2D1Bitmap1* bitmap(const char* file){
        auto path=wide(file);auto it=images.find(path);if(it!=images.end())return it->second.bitmap.Get();
        ComPtr<IWICBitmapDecoder> decoder;if(FAILED(wic->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder)))return nullptr;
        ComPtr<IWICBitmapFrameDecode> frame;if(FAILED(decoder->GetFrame(0,&frame)))return nullptr;UINT w=0,h=0;if(FAILED(frame->GetSize(&w,&h)))return nullptr;uint64_t bytes=static_cast<uint64_t>(w)*h*4;
        constexpr uint64_t cap=64ull*1024*1024;if(!w||!h||bytes>cap)return nullptr;if(image_bytes+bytes>cap||images.size()>=64){images.clear();image_bytes=0;}
        ComPtr<IWICFormatConverter> cv;check(wic->CreateFormatConverter(&cv));check(cv->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        CachedImage result{};auto prop=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
        check(d2->CreateBitmapFromWicBitmap(cv.Get(),&prop,&result.bitmap));result.bytes=bytes;auto ptr=result.bitmap.Get();image_bytes+=bytes;images.emplace(std::move(path),std::move(result));return ptr;
    }
    ID2D1PathGeometry* icon_geometry(uint32_t id){
        if(id==VUI_ICON_NONE||id>=VUI_ICON_COUNT)return nullptr;
        auto& result=icon_cache[id];if(result)return result.Get();
        auto path=vidui::icon_path(id);if(path.empty())return nullptr;
        ComPtr<ID2D1PathGeometry> geometry;check(static_cast<ID2D1Factory*>(d2factory.Get())->CreatePathGeometry(&geometry));
        ComPtr<ID2D1GeometrySink> sink;check(geometry->Open(&sink));bool in_figure=false;const bool filled=id==VUI_ICON_LOGO;
        for(auto point:path){
            if(point.x<0){if(in_figure)sink->EndFigure(filled?D2D1_FIGURE_END_CLOSED:D2D1_FIGURE_END_OPEN);in_figure=false;continue;}
            auto p=D2D1::Point2F(point.x,point.y);
            if(!in_figure){sink->BeginFigure(p,filled?D2D1_FIGURE_BEGIN_FILLED:D2D1_FIGURE_BEGIN_HOLLOW);in_figure=true;}else sink->AddLine(p);
        }
        if(in_figure)sink->EndFigure(filled?D2D1_FIGURE_END_CLOSED:D2D1_FIGURE_END_OPEN);check(sink->Close());
        result=std::move(geometry);return result.Get();
    }
    void draw_icon(const vui_command& c){
        auto geometry=icon_geometry(static_cast<uint32_t>(c.source.x));if(!geometry)return;
        float size=std::min(c.rect.w,c.rect.h),factor=size/20.f;
        D2D1_MATRIX_3X2_F previous{};d2->GetTransform(&previous);
        auto transform=D2D1::Matrix3x2F::Scale(factor,factor)*
            D2D1::Matrix3x2F::Translation(c.rect.x+(c.rect.w-size)*.5f,c.rect.y+(c.rect.h-size)*.5f);
        d2->SetTransform(transform);brush->SetColor(dc(c.color));if(static_cast<uint32_t>(c.source.x)==VUI_ICON_LOGO)d2->FillGeometry(geometry,brush.Get());else d2->DrawGeometry(geometry,brush.Get(),1.5f);d2->SetTransform(previous);
    }
    void frame(vui_context* scene){
        check(build_scene(scene)==VUI_OK?S_OK:E_FAIL);float clear[]={.06f,.067f,.08f,1};ctx->ClearRenderTargetView(rtv.Get(),clear);
        for(const auto& c:scene->commands){
            if(c.type==VUI_DRAW_RECT){solid(intersect(c.rect,c.clip),c.color);continue;}
            begin2d();auto clip=dr(c.clip);d2->PushAxisAlignedClip(clip,D2D1_ANTIALIAS_MODE_ALIASED);
            try{if(c.type==VUI_DRAW_TEXT){brush->SetColor(dc(c.color));d2->DrawTextLayout(D2D1::Point2F(c.rect.x,c.rect.y),layout(c),brush.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);}
                else if(c.type==VUI_DRAW_ICON){draw_icon(c);}
                else if(c.type==VUI_DRAW_IMAGE){if(auto bmp=bitmap(c.text)){auto dest=dr(c.rect),source=dr(c.source);d2->DrawBitmap(bmp,&dest,1.f,D2D1_INTERPOLATION_MODE_LINEAR,empty(c.source)?nullptr:&source,nullptr);}}
            }catch(...){d2->PopAxisAlignedClip();end2d();throw;}
            d2->PopAxisAlignedClip();
        }
        flush();end2d();check(swap->Present(1,0));
    }
};
vui_renderer* native_create(void* w,uint32_t width,uint32_t height){if(!w||!width||!height)return nullptr;try{auto r=std::make_unique<vui_renderer>();r->setup(static_cast<HWND>(w),width,height);return r.release();}catch(...){return nullptr;}}
void native_destroy(vui_renderer* r){delete r;}
int native_resize(vui_renderer* r,uint32_t w,uint32_t h){if(!r||!w||!h)return VUI_INVALID;try{r->end2d();r->ctx->OMSetRenderTargets(0,nullptr,nullptr);r->d2->SetTarget(nullptr);r->target.Reset();r->rtv.Reset();r->ctx->ClearState();r->ctx->Flush();check(r->swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));r->width=w;r->height=h;r->targets();return VUI_OK;}catch(...){return VUI_FAILED;}}
int native_present(vui_renderer*r,vui_context*c){if(!r||!c)return VUI_INVALID;try{r->frame(c);return VUI_OK;}catch(...){r->vertices.clear();return VUI_FAILED;}}
int native_dpi(vui_renderer*r,float d){if(!r||!std::isfinite(d)||d<48||d>768)return VUI_INVALID;r->dpi=d;r->d2->SetDpi(d,d);return VUI_OK;}
uint32_t native_hardware(const vui_renderer*r){return r&&r->hardware?1u:0u;}
