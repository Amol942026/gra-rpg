// Optional CPU-only path for large, straight-alpha PNG atlases.
// Keep Windows declarations separate from raylib's Win32 names.
#if defined(_WIN32) && defined(EMBERFALL_WIC_PNG)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <utility>

extern "C" void* MemAlloc(unsigned int);
extern "C" void MemFree(void*);

namespace startup_images {
namespace {
struct Apartment {
 HRESULT status=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 ~Apartment(){if(SUCCEEDED(status))CoUninitialize();}
};

template<class T> struct Com {
 T* p=nullptr;
 T* operator->()const{return p;}
 ~Com(){if(p)p->Release();}
};
}

// Use the system PNG codec only. No scaling, colour conversion or premultiplication.
// Failure or an unfamiliar layout goes through the normal decoder on the main thread.
void* readRgbaPNG(const char* path,int& w,int& h) noexcept {
 wchar_t file[MAX_PATH];
 if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,file,MAX_PATH))return nullptr;
 Apartment com;
 if(FAILED(com.status))return nullptr;
 Com<IWICImagingFactory> factory;
 Com<IWICStream> stream;
 Com<IWICBitmapDecoder> png;
 Com<IWICBitmapFrameDecode> frame;
 if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
                            IID_IWICImagingFactory,reinterpret_cast<void**>(&factory.p)))||
    FAILED(factory->CreateStream(&stream.p))||
    FAILED(stream->InitializeFromFilename(file,GENERIC_READ))||
    FAILED(CoCreateInstance(CLSID_WICPngDecoder,nullptr,CLSCTX_INPROC_SERVER,
                            IID_IWICBitmapDecoder,reinterpret_cast<void**>(&png.p)))||
    FAILED(png->Initialize(stream.p,WICDecodeMetadataCacheOnDemand))||
    FAILED(png->GetFrame(0,&frame.p)))return nullptr;
 UINT x=0,y=0;
 WICPixelFormatGUID type{};
 if(FAILED(frame->GetSize(&x,&y))||!x||!y||x>2048||y>2048||
    FAILED(frame->GetPixelFormat(&type)))return nullptr;
 const bool bgra=type==GUID_WICPixelFormat32bppBGRA;
 if(!bgra&&type!=GUID_WICPixelFormat32bppRGBA)return nullptr;
 auto* bytes=static_cast<BYTE*>(MemAlloc(4*x*y));
 if(!bytes)return nullptr;
 if(FAILED(frame->CopyPixels(nullptr,4*x,4*x*y,bytes))){
  MemFree(bytes);
  return nullptr;
 }
 if(bgra)for(UINT i=0;i<4*x*y;i+=4)std::swap(bytes[i],bytes[i+2]);
 w=int(x);h=int(y);
 return bytes;
}
}
#endif
