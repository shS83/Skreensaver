#include "WindowsHost.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <windows.h>
#include <wincodec.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

static void require(HRESULT hr,const char* operation){
 if(FAILED(hr))throw std::runtime_error(std::string(operation)+" failed ("+std::to_string(hr)+")");
}
WindowsApartment::WindowsApartment(){
 HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(hr!=RPC_E_CHANGED_MODE)require(hr,"COM initialization");
 active=SUCCEEDED(hr);
}
WindowsApartment::~WindowsApartment(){if(active)CoUninitialize();}

std::filesystem::path windowsPlayerDirectory(){
 std::wstring path(32768,0);
 auto n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
 if(!n||n>=path.size())throw std::runtime_error("Cannot locate Phosphene resources");
 path.resize(n);
 return std::filesystem::path(path).parent_path();
}

std::vector<unsigned char> windowsImage(const std::string& path,int& w,int& h){
 ComPtr<IWICImagingFactory> factory;
 require(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS(factory.GetAddressOf())),"WIC");
 ComPtr<IWICBitmapDecoder> decoder;
 require(factory->CreateDecoderFromFilename(std::filesystem::path(path).c_str(),nullptr,GENERIC_READ,
          WICDecodeMetadataCacheOnDemand,&decoder),"Open texture");
 ComPtr<IWICBitmapFrameDecode> frame;
 require(decoder->GetFrame(0,&frame),"Decode texture");
 UINT width=0,height=0;
 require(frame->GetSize(&width,&height),"Texture size");
 if(!width||!height||width>8192||height>8192)throw std::runtime_error("Invalid texture size");
 ComPtr<IWICFormatConverter> converter;
 require(factory->CreateFormatConverter(&converter),"Texture converter");
 require(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
         nullptr,0,WICBitmapPaletteTypeCustom),"Convert texture");
 w=int(width);h=int(height);
 std::vector<unsigned char> pixels(width*height*4);
 require(converter->CopyPixels(nullptr,width*4,UINT(pixels.size()),pixels.data()),"Read texture");
 return pixels;
}

struct Monitor::Capture {
 ComPtr<IAudioClient> client;
 ComPtr<IAudioCaptureClient> stream;
 unsigned channels=0;
 bool floating=false;
 ~Capture(){if(client)client->Stop();}
};

void Monitor::open(const std::string&){
 auto c=std::make_shared<Capture>();
 ComPtr<IMMDeviceEnumerator> devices;
 require(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,
                          IID_PPV_ARGS(devices.GetAddressOf())),"WASAPI enumerator");
 ComPtr<IMMDevice> device;
 require(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device),"Default audio output");
 require(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,
         reinterpret_cast<void**>(c->client.GetAddressOf())),"WASAPI client");
 WAVEFORMATEX* raw=nullptr;
 require(c->client->GetMixFormat(&raw),"Audio mix format");
 std::unique_ptr<WAVEFORMATEX,decltype(&CoTaskMemFree)> format(raw,CoTaskMemFree);
 c->channels=raw->nChannels;
 DWORD type=raw->wFormatTag;
 if(type==WAVE_FORMAT_EXTENSIBLE && raw->cbSize>=sizeof(WAVEFORMATEXTENSIBLE)-sizeof(WAVEFORMATEX))
  type=reinterpret_cast<WAVEFORMATEXTENSIBLE*>(raw)->SubFormat.Data1;
 c->floating=type==WAVE_FORMAT_IEEE_FLOAT && raw->wBitsPerSample==32;
 if(!c->channels||(!c->floating && !(type==WAVE_FORMAT_PCM && raw->wBitsPerSample==16)))
  throw std::runtime_error("Unsupported WASAPI output format");
 require(c->client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_LOOPBACK,
         1000000,0,raw,nullptr),"WASAPI loopback");
 require(c->client->GetService(IID_PPV_ARGS(c->stream.GetAddressOf())),"Capture stream");
 require(c->client->Start(),"Start audio");
 capture=std::move(c);
}

void Monitor::poll(std::array<float,4096>& dst,float gain,double dt){
 auto& c=*capture;
 idle+=dt;
 for(int packet=0;packet<64;++packet){
  UINT32 count=0;
  require(c.stream->GetNextPacketSize(&count),"Audio packet");
  if(!count)break;
  BYTE* bytes=nullptr;DWORD flags=0;
  require(c.stream->GetBuffer(&bytes,&count,&flags,nullptr,nullptr),"Audio buffer");
  for(UINT32 i=0;i<count;++i){
   for(unsigned ch=0;ch<2;++ch){
    size_t index=i*c.channels+std::min(ch,c.channels-1);
    float v=0;
    if(bytes && !(flags&AUDCLNT_BUFFERFLAGS_SILENT))
     v=c.floating?reinterpret_cast<const float*>(bytes)[index]:reinterpret_cast<const short*>(bytes)[index]/32768.f;
    v=std::isfinite(v)?std::clamp(v*gain,-1.f,1.f):0.f;
    stereo[ch][pos]=v;
    peak=std::max(peak,std::abs(v));
   }
   history[pos]=.5f*(stereo[0][pos]+stereo[1][pos]);
   pos=(pos+1)%history.size();
  }
  idle=0;
  require(c.stream->ReleaseBuffer(count),"Release audio buffer");
 }
 if(idle>.25){history.fill(0);stereo={};}
 std::rotate_copy(history.begin(),history.begin()+pos,history.end(),dst.begin());
}
