#pragma once


#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <wincodec.h>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <vector>
#include "interface.hpp"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

namespace desktop {
template<typename T> struct Com {
    T* ptr=nullptr;
    Com()=default;
    Com(const Com&)=delete;
    Com& operator=(const Com&)=delete;
    ~Com(){reset();}
    void reset(){if(ptr){ptr->Release();ptr=nullptr;}}
    T** out(){reset();return &ptr;}
    T* operator->()const{return ptr;}
    explicit operator bool()const{return ptr!=nullptr;}
};
static HRESULT lastResult=S_OK;
static const char* lastStep="start";
#define DX(call) do {lastResult=(call);if(FAILED(lastResult)){lastStep=#call;return false;}}while(0)
struct Bytes { void* data; DWORD size; };
static Bytes resource(int id) {
    HRSRC info=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!info)return {nullptr,0};
    return {LockResource(LoadResource(nullptr,info)),SizeofResource(nullptr,info)};
}
static ImFont* font(int id,float size,const char* label) {
    auto data=resource(id);if(!data.data)return nullptr;
    ImFontConfig cfg{};
    cfg.FontDataOwnedByAtlas=false;
    cfg.OversampleH=2;cfg.OversampleV=1;
    cfg.RasterizerDensity=1.6f;
    cfg.RasterizerMultiply=1.045f;
    std::snprintf(cfg.Name,sizeof(cfg.Name),"%s",label);
    static const ImWchar range[]={0x0020,0x024f,0x0370,0x052f,0};
    return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(data.data,int(data.size),size,&cfg,range);
}
struct Renderer {
    Com<ID3D11Device> device;
    Com<ID3D11DeviceContext> context;
    Com<IWICImagingFactory> wic;
    Com<IDXGISwapChain1> swap;
    Com<IDCompositionDevice> composition;
    Com<IDCompositionTarget> destination;
    Com<IDCompositionVisual> surface;
    Com<ID3D11Texture2D> view,readable;
    Com<ID3D11RenderTargetView> rtv;
    Com<ID3D11ShaderResourceView> atlas,avatar,light;
    HWND hwnd=nullptr;
    unsigned width=0,height=0;
    HDC dibDC=nullptr;
    HBITMAP dib=nullptr;
    HGDIOBJ oldDib=nullptr;
    void* bits=nullptr;
    bool software=false;
    ~Renderer(){releaseTarget();}
    void releaseTarget(){
        if(context)context->OMSetRenderTargets(0,nullptr,nullptr);
        view.reset();rtv.reset();readable.reset();
        if(dibDC&&oldDib)SelectObject(dibDC,oldDib);
        if(dib)DeleteObject(dib);
        if(dibDC)DeleteDC(dibDC);
        bits=nullptr;dib=nullptr;oldDib=nullptr;dibDC=nullptr;
    }
    bool init(bool offline) {
        DX(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
            __uuidof(IWICImagingFactory),reinterpret_cast<void**>(wic.out())));
        D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
        auto make=[&](D3D_DRIVER_TYPE driver){
            return D3D11CreateDevice(nullptr,driver,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,3,
                D3D11_SDK_VERSION,device.out(),nullptr,context.out());
        };
        if(offline||FAILED(make(D3D_DRIVER_TYPE_HARDWARE))){
            software=true;
            DX(make(D3D_DRIVER_TYPE_WARP));
        }
        return true;
    }
    bool image(Com<ID3D11ShaderResourceView>& output,unsigned w,unsigned h,const void* pixels,bool mipmaps) {
        D3D11_TEXTURE2D_DESC desc{}; desc.Width=w;desc.Height=h;
        desc.MipLevels=mipmaps?0:1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|(mipmaps?D3D11_BIND_RENDER_TARGET:0);
        desc.MiscFlags=mipmaps?D3D11_RESOURCE_MISC_GENERATE_MIPS:0;
        Com<ID3D11Texture2D> texture;
        DX(device->CreateTexture2D(&desc,nullptr,texture.out()));
        context->UpdateSubresource(texture.ptr,0,nullptr,pixels,w*4,0);
        DX(device->CreateShaderResourceView(texture.ptr,nullptr,output.out()));
        if(mipmaps)context->GenerateMips(output.ptr);
        return true;
    }
    bool decode(int id,Com<ID3D11ShaderResourceView>& texture){
        return decodeBytes(resource(id),texture);
    }
    bool decodeBytes(Bytes data,Com<ID3D11ShaderResourceView>& texture){
        if(!data.data||data.size>2*1024*1024){lastStep="invalid PNG resource";return false;}
        Com<IWICStream> stream;Com<IWICBitmapDecoder> decoder;
        Com<IWICBitmapFrameDecode> frame;Com<IWICFormatConverter> cv;
        DX(wic->CreateStream(stream.out()));
        DX(stream->InitializeFromMemory(static_cast<BYTE*>(data.data),data.size));
        DX(wic->CreateDecoderFromStream(stream.ptr,nullptr,WICDecodeMetadataCacheOnLoad,decoder.out()));
        DX(decoder->GetFrame(0,frame.out()));
        DX(wic->CreateFormatConverter(cv.out()));
        DX(cv->Initialize(frame.ptr,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        UINT w=0,h=0;DX(cv->GetSize(&w,&h));
        if(!w||!h||w>4096||h>4096)return false;
        std::vector<BYTE> pixels(w*h*4);
        DX(cv->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data()));
        return image(texture,w,h,pixels.data(),true);
    }
    bool load(xyz::Resources& r) {
        if(!decode(110,atlas))return false;
        std::vector<ImU32> glow(256*256);
        for(int i=0;i<256*256;i++) {
            float x=((i%256)-127.5f)/127.5f,y=((i/256)-127.5f)/127.5f;
            float t=x*x+y*y;
            float a=std::max(0.f,(std::exp(-3.94f*t)-.0195f)*1.02f);
            glow[i]=IM_COL32(255,255,255,int(a*255+.5f));
        }
        if(!image(light,256,256,glow.data(),false))return false;
        r.people=ImTextureID(uintptr_t(atlas.ptr));r.portrait=0;
        r.bloom=ImTextureID(uintptr_t(light.ptr));
        r.regular=font(101,21,"Poppins Regular");r.medium=font(102,21,"Poppins Medium");
        r.semibold=font(103,22,"Poppins SemiBold");r.bold=font(104,29,"Poppins Bold");
        return r.regular&&r.medium&&r.semibold&&r.bold&&ImGui::GetIO().Fonts->Build();
    }
    bool makeSurface(unsigned w,unsigned h) {
        Com<IDXGIDevice> dg;Com<IDXGIAdapter> adapter;Com<IDXGIFactory2> factory;
        DX(device->QueryInterface(__uuidof(IDXGIDevice),reinterpret_cast<void**>(dg.out())));
        DX(dg->GetAdapter(adapter.out()));
        DX(adapter->GetParent(__uuidof(IDXGIFactory2),reinterpret_cast<void**>(factory.out())));
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=w;desc.Height=h;desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount=2;desc.Scaling=DXGI_SCALING_STRETCH;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
        DX(factory->CreateSwapChainForComposition(device.ptr,&desc,nullptr,swap.out()));
        DX(DCompositionCreateDevice(dg.ptr,__uuidof(IDCompositionDevice),reinterpret_cast<void**>(composition.out())));
        DX(composition->CreateTargetForHwnd(hwnd,FALSE,destination.out()));
        DX(composition->CreateVisual(surface.out()));
        DX(surface->SetContent(swap.ptr));
        DX(destination->SetRoot(surface.ptr));
        DX(composition->Commit());
        return true;
    }
    bool connect(HWND target,unsigned w,unsigned h) {
        hwnd=target;
        if(target&&!makeSurface(w,h)) {
            
            surface.reset();destination.reset();composition.reset();swap.reset();
            auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
            SetWindowLongPtrW(hwnd,GWL_EXSTYLE,(ex&~WS_EX_NOREDIRECTIONBITMAP)|WS_EX_LAYERED);
        }
        return resize(w,h);
    }
    bool resize(unsigned w,unsigned h) {
        if(!w||!h)return false;
        releaseTarget();
        if(swap){
            if(width)DX(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
            DX(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(view.out())));
        } else {
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width=w;desc.Height=h;desc.ArraySize=1;desc.MipLevels=1;desc.SampleDesc.Count=1;
            desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.Usage=D3D11_USAGE_DEFAULT;
            desc.BindFlags=D3D11_BIND_RENDER_TARGET;
            DX(device->CreateTexture2D(&desc,nullptr,view.out()));
            desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.Usage=D3D11_USAGE_STAGING;
            DX(device->CreateTexture2D(&desc,nullptr,readable.out()));
            if(hwnd) {
                BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
                info.bmiHeader.biWidth=LONG(w);info.bmiHeader.biHeight=-LONG(h);
                info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
                dibDC=CreateCompatibleDC(nullptr);
                dib=CreateDIBSection(dibDC,&info,DIB_RGB_COLORS,&bits,nullptr,0);
                if(!dibDC||!dib||!bits){lastStep="Layered bitmap";return false;}
                oldDib=SelectObject(dibDC,dib);
            }
        }
        width=w;height=h;
        DX(device->CreateRenderTargetView(view.ptr,nullptr,rtv.out()));
        return true;
    }
    void render(bool solid) {
        static const FLOAT clear[]={0,0,0,0};
        static const FLOAT backing[]={.104f,.12f,.16f,1};
        context->OMSetRenderTargets(1,&rtv.ptr,nullptr);
        context->ClearRenderTargetView(rtv.ptr,solid?backing:clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
    bool read(void* bytes) {
        if(!readable||!bytes)return false;
        D3D11_MAPPED_SUBRESOURCE data{};
        context->CopyResource(readable.ptr,view.ptr);
        DX(context->Map(readable.ptr,0,D3D11_MAP_READ,0,&data));
        for(unsigned y=0;y<height;y++)
            std::memcpy(static_cast<BYTE*>(bytes)+y*width*4,static_cast<const BYTE*>(data.pData)+y*data.RowPitch,width*4);
        context->Unmap(readable.ptr,0);
        return true;
    }
    bool present() {
        if(swap){DX(swap->Present(1,0));return true;}
        if(!read(bits))return false;
        RECT r;GetWindowRect(hwnd,&r);
        SIZE size{LONG(width),LONG(height)}; POINT origin{r.left,r.top}, zero{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(hwnd,nullptr,&origin,&size,dibDC,&zero,0,&blend,ULW_ALPHA)){
            lastStep="UpdateLayeredWindow";lastResult=HRESULT_FROM_WIN32(GetLastError());return false;
        }
        return true;
    }
    bool snapshot(const wchar_t* path,unsigned left,unsigned top,unsigned w,unsigned h) {
        if(left+w>width||top+h>height)return false;
        std::vector<BYTE> bytes(width*height*4);
        if(!read(bytes.data()))return false;
        Com<IWICStream> stream;Com<IWICBitmapEncoder> encoder;
        Com<IWICBitmapFrameEncode> frame;
        DX(wic->CreateStream(stream.out()));
        DX(stream->InitializeFromFilename(path,GENERIC_WRITE));
        DX(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,encoder.out()));
        DX(encoder->Initialize(stream.ptr,WICBitmapEncoderNoCache));
        DX(encoder->CreateNewFrame(frame.out(),nullptr));
        DX(frame->Initialize(nullptr));DX(frame->SetSize(w,h));
        WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
        DX(frame->SetPixelFormat(&format));
        if(!IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA))return false;
        DX(frame->WritePixels(h,width*4,((h-1)*width+w)*4,bytes.data()+(top*width+left)*4));
        DX(frame->Commit());DX(encoder->Commit());
        return true;
    }
};
#undef DX
} 
