/* Test-only render-loopback witness. Retain spectral metrics, never audio data.
 * Observe the default render endpoint; recognize 500Hz then 1000Hz windows.
 * This is an endpoint witness, not proof of physical speakers or process isolation.
 */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include <ks.h>
#include <ksmedia.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/* C bindings for UUIDs declared by the SDK's mmdeviceapi/audioclient IDL. */
static const GUID enumerator_class={0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID enumerator_iid={0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID client_iid={0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID capture_iid={0xc8adbd64,0xe71e,0x48a0,{0xa4,0xde,0x18,0x5c,0x39,0x5c,0xd3,0x17}};
static const GUID pcm_format={STATIC_KSDATAFORMAT_SUBTYPE_PCM};
static const GUID float_format={STATIC_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT};

static double sample(const BYTE *p, WORD bits, BOOL floating)
{
    if (floating) { float v; memcpy(&v,p,4); return v; }
    if (bits==16) { short v; memcpy(&v,p,2); return v/32768.0; }
    if (bits==32) { LONG v; memcpy(&v,p,4); return v/2147483648.0; }
    return 0;
}

int wmain(int argc, wchar_t **argv)
{
    IMMDeviceEnumerator *enumerator=NULL;
    IMMDevice *device=NULL;
    IAudioClient *client=NULL;
    IAudioCaptureClient *capture=NULL;
    WAVEFORMATEX *format=NULL;
    HRESULT hr;
    BOOL floating=FALSE, started=FALSE, initialized=FALSE;
    UINT32 frames=0, packet=0;
    DWORD flags=0;
    BYTE *data=NULL;
    ULONGLONG deadline;
    unsigned n=0, window=0, phase=0, consecutive=0, accepted[2]={0,0};
    double energy=0, re[2]={0,0}, im[2]={0,0};
    double coeff[42], q1[42]={0}, q2[42]={0};
    FILE *ready=NULL;
    int result=1;
    if(argc!=2) return 2;
    hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    if(FAILED(hr)) goto done;
    initialized=TRUE;
    hr=CoCreateInstance(&enumerator_class,NULL,CLSCTX_ALL,
                       &enumerator_iid,(void **)&enumerator);
    if(FAILED(hr)) goto done;
    hr=IMMDeviceEnumerator_GetDefaultAudioEndpoint(enumerator,eRender,eConsole,&device);
    if(FAILED(hr)) goto done;
    hr=IMMDevice_Activate(device,&client_iid,CLSCTX_ALL,NULL,(void **)&client);
    if(FAILED(hr)) goto done;
    hr=IAudioClient_GetMixFormat(client,&format);
    if(FAILED(hr)) goto done;
    floating=format->wFormatTag==WAVE_FORMAT_IEEE_FLOAT;
    if(format->wFormatTag==WAVE_FORMAT_EXTENSIBLE && format->cbSize>=22) {
        WAVEFORMATEXTENSIBLE *ext=(WAVEFORMATEXTENSIBLE *)format;
        floating=IsEqualGUID(&ext->SubFormat,&float_format);
        if(!floating && !IsEqualGUID(&ext->SubFormat,&pcm_format)) {
            hr=E_NOTIMPL; goto done;
        }
    } else if(!floating && format->wFormatTag!=WAVE_FORMAT_PCM) {
        hr=E_NOTIMPL; goto done;
    }
    if(!format->nChannels || format->nSamplesPerSec<8000 ||
       (floating && format->wBitsPerSample!=32) ||
       (!floating && format->wBitsPerSample!=16 && format->wBitsPerSample!=32)) {
        hr=E_NOTIMPL; goto done;
    }
    window=format->nSamplesPerSec/10;
    for(unsigned j=0;j<42;j++) {
        double hz=j<21?480+2*j:960+4*(j-21);
        coeff[j]=2*cos(6.283185307179586*hz/format->nSamplesPerSec);
    }
    hr=IAudioClient_Initialize(client,AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK,1000000,0,format,NULL);
    if(FAILED(hr)) goto done;
    hr=IAudioClient_GetService(client,&capture_iid,(void **)&capture);
    if(FAILED(hr)) goto done;
    hr=IAudioClient_Start(client);
    if(FAILED(hr)) goto done;
    started=TRUE;
    if(_wfopen_s(&ready,argv[1],L"wb") || !ready) { hr=E_FAIL; goto done; }
    fprintf(ready,"ready rate=%lu channels=%u bits=%u\n",
            format->nSamplesPerSec,format->nChannels,format->wBitsPerSample);
    fclose(ready); ready=NULL;
    deadline=GetTickCount64()+50000;
    while(GetTickCount64()<deadline) {
        hr=IAudioCaptureClient_GetNextPacketSize(capture,&packet);
        if(FAILED(hr)) goto done;
        if(!packet) { Sleep(5); continue; }
        hr=IAudioCaptureClient_GetBuffer(capture,&data,&frames,&flags,NULL,NULL);
        if(FAILED(hr)) goto done;
        for(UINT32 f=0;f<frames;f++) {
            double v=0;
            if(!(flags&AUDCLNT_BUFFERFLAGS_SILENT))
                for(unsigned c=0;c<format->nChannels;c++)
                    v+=sample(data+f*format->nBlockAlign+c*(format->wBitsPerSample/8),
                              format->wBitsPerSample,floating)/format->nChannels;
            energy+=v*v;
            for(unsigned j=0;j<42;j++) {
                double q=v+coeff[j]*q1[j]-q2[j];
                q2[j]=q1[j]; q1[j]=q;
            }
            for(unsigned k=0;k<2;k++) {
                double a=6.283185307179586*(k?1000:500)*n/format->nSamplesPerSec;
                re[k]+=v*cos(a); im[k]+=v*sin(a);
            }
            if(++n==window) {
                double power[2], rms=sqrt(energy/n);
                for(unsigned k=0;k<2;k++) power[k]=2*(re[k]*re[k]+im[k]*im[k])/(n*n);
                printf("audio-window tick=%llu rms=%.6f power500=%.6f power1000=%.6f\n",(unsigned long long)GetTickCount64(),rms,power[0],power[1]); fflush(stdout);
                {
                    double peak[2]={0,0}; unsigned peakHz[2]={0,0};
                    for(unsigned j=0;j<42;j++) {
                        double g=2*(q1[j]*q1[j]+q2[j]*q2[j]-coeff[j]*q1[j]*q2[j])/(n*n);
                        unsigned band=j/21;
                        if(g>peak[band]) {peak[band]=g; peakHz[band]=j<21?480+2*j:960+4*(j-21);}
                        q1[j]=q2[j]=0;
                    }
                    printf("audio-peaks tick=%llu hz500=%u power500=%.6f hz1000=%u power1000=%.6f\n",
                           (unsigned long long)GetTickCount64(),peakHz[0],peak[0],peakHz[1],peak[1]);
                }
                if(phase<2 && rms>0.001 && power[phase]>0.4*energy/n &&
                   power[phase]>4*power[1-phase]) {
                    if(++consecutive>=2) { accepted[phase]=consecutive; phase++; consecutive=0; }
                } else consecutive=0;
                n=0; energy=0; re[0]=re[1]=im[0]=im[1]=0;
            }
        }
        hr=IAudioCaptureClient_ReleaseBuffer(capture,frames);
        if(FAILED(hr)) goto done;
    }
    result=phase==2?0:1;
done:
    printf("audio-output result=%s hresult=0x%08lx tones=%u first-windows=%u second-windows=%u\n",
           result==0?"PASS":"FAIL",(unsigned long)hr,phase,accepted[0],accepted[1]);
    if(ready) fclose(ready);
    if(started) IAudioClient_Stop(client);
    if(capture) IAudioCaptureClient_Release(capture);
    if(client) IAudioClient_Release(client);
    if(device) IMMDevice_Release(device);
    if(enumerator) IMMDeviceEnumerator_Release(enumerator);
    if(format) CoTaskMemFree(format);
    if(initialized) CoUninitialize();
    return result;
}
