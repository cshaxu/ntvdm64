/* Test-only render-loopback witness. Retain spectral metrics, never audio data.
 * Use the default endpoint's mix format. Only the fixture process tree
 * supplies samples so unrelated playback cannot mask or satisfy a tone.
 */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <stdlib.h>
#include <mmreg.h>
#include <mmsystem.h>
#include <ks.h>
#include <ksmedia.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "startup_queue.h"

/* Diagnostic only: locate the dominant band without changing acceptance. */
static void report_spectrum(const double *values, unsigned count, DWORD rate)
{
    double best=0;
    unsigned frequency=0;
    for(unsigned hz=100;hz<=2000;hz+=10) {
        double coefficient=2*cos(6.283185307179586*hz/rate), a=0, b=0;
        for(unsigned i=0;i<count;i++) {
            double next=values[i]+coefficient*a-b;
            b=a; a=next;
        }
        double power=a*a+b*b-coefficient*a*b;
        if(power>best) {best=power;frequency=hz;}
    }
    printf("audio-spectrum peak-hz=%u\n",frequency);
}

/* C bindings for UUIDs declared by the SDK's mmdeviceapi/audioclient IDL. */
static const GUID enumerator_class={0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID enumerator_iid={0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID client_iid={0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID capture_iid={0xc8adbd64,0xe71e,0x48a0,{0xa4,0xde,0x18,0x5c,0x39,0x5c,0xd3,0x17}};
static const GUID pcm_format={STATIC_KSDATAFORMAT_SUBTYPE_PCM};
static const GUID float_format={STATIC_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT};

/* One activation per observer process. The callback has static lifetime. */

typedef IActivateAudioInterfaceCompletionHandler Completion;
static HANDLE activation;

static HRESULT STDMETHODCALLTYPE query(Completion *self, REFIID iid, void **value)
{
    static const GUID callback = {0x41D949AB,0x9862,0x444A,{0x80,0xF6,0xC2,0x61,0x33,0x4D,0xA5,0xEB}};
    if (!IsEqualIID(iid,&IID_IUnknown) && !IsEqualIID(iid,&callback) && !IsEqualIID(iid,&IID_IAgileObject)) {
        *value=NULL;
        return E_NOINTERFACE;
    }
    *value=self;
    return S_OK;
}
static ULONG STDMETHODCALLTYPE lifetime(Completion *self) { (void)self; return 1; }

static HRESULT STDMETHODCALLTYPE complete(Completion *self,IActivateAudioInterfaceAsyncOperation *operation)
{
    (void)self; (void)operation;
    SetEvent(activation);
    return S_OK;
}

static HRESULT process_capture(DWORD pid, IAudioClient **client)
{
    static IActivateAudioInterfaceCompletionHandlerVtbl methods={query,lifetime,lifetime,complete};
    static Completion callback={&methods};
    AUDIOCLIENT_ACTIVATION_PARAMS params={0};
    PROPVARIANT input={0};
    IActivateAudioInterfaceAsyncOperation *operation=NULL;
    IUnknown *object=NULL;
    HRESULT hr,status=E_FAIL;
    params.ActivationType=AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    params.ProcessLoopbackParams.TargetProcessId=pid;
    params.ProcessLoopbackParams.ProcessLoopbackMode=PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
    input.vt=VT_BLOB;
    input.blob.cbSize=sizeof(params);
    input.blob.pBlobData=(BYTE *)&params;
    activation=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!activation) return HRESULT_FROM_WIN32(GetLastError());
    hr=ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK,&client_iid,&input,&callback,&operation);
    if(SUCCEEDED(hr)) {
        /* The caller's existing process deadline covers SDK activation. */
        if(WaitForSingleObject(activation,INFINITE)==WAIT_OBJECT_0)
            hr=IActivateAudioInterfaceAsyncOperation_GetActivateResult(operation,&status,&object);
        else
            hr=HRESULT_FROM_WIN32(GetLastError());
        IActivateAudioInterfaceAsyncOperation_Release(operation);
        if(SUCCEEDED(hr)) hr=status;
        if(SUCCEEDED(hr)) {
            hr=IUnknown_QueryInterface(object,&client_iid,(void **)client);
            IUnknown_Release(object);
        }
    }
    CloseHandle(activation);
    return hr;
}

static double sample(const BYTE *p, WORD bits, BOOL floating)
{
    if (floating) { float v; memcpy(&v,p,4); return v; }
    if (bits==16) { short v; memcpy(&v,p,2); return v/32768.0; }
    if (bits==32) { LONG v; memcpy(&v,p,4); return v/2147483648.0; }
    return 0;
}

/* Same process-only loopback as the tone witness. Keep a 10 ms RMS
 * envelope, never the samples. A quiet passage cannot end observation
 * before the reference duration has elapsed since the first audible bin. */
static HRESULT startup_levels(IAudioCaptureClient *capture, WAVEFORMATEX *format, BOOL floating,
                              UINT32 reference_bins)
{
    ULONGLONG end=GetTickCount64()+160000;
    UINT32 frames, packet, n=0, quiet=0, elapsed=0;
    DWORD flags;
    BYTE *data;
    double energy=0;
    BOOL active=FALSE;
    UINT64 first=0;
    LARGE_INTEGER frequency, readTime;
    QueryPerformanceFrequency(&frequency);
    printf("capture rate=%lu qpc_hz=%lld\n",format->nSamplesPerSec,frequency.QuadPart);
    while(GetTickCount64()<end) {
        queue_sample();
        UINT64 device=0, qpc=0;
        UINT32 zeros=0;
        HRESULT hr=IAudioCaptureClient_GetNextPacketSize(capture,&packet);
        if(FAILED(hr)) return hr;
        if(!packet) { Sleep(4); continue; }
        hr=IAudioCaptureClient_GetBuffer(capture,&data,&frames,&flags,&device,&qpc);
        if(FAILED(hr)) return hr;
        QueryPerformanceCounter(&readTime);
        BOOL broken=active && (flags&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY);
        BOOL silent=(flags&AUDCLNT_BUFFERFLAGS_SILENT)!=0;
        for(UINT32 i=0;!broken && i<frames;i++) {
            double value=silent?0:
                sample(data+i*format->nBlockAlign,format->wBitsPerSample,floating);
            if(!silent && value==0) ++zeros;
            energy+=value*value;
            if(++n==format->nSamplesPerSec/100) {
                double rms=sqrt(energy/n);
                printf("rms %.8f\n",rms);
                if(rms>0.0005) { active=TRUE; quiet=0; }
                else if(active) ++quiet;
                if(active) ++elapsed;
                n=0;
                energy=0;
            }
        }
        hr=IAudioCaptureClient_ReleaseBuffer(capture,frames);
        /* first indexes the same frame stream as the 10 ms RMS windows.
         * Count real first-channel zeros separately from flagged silence. */
        printf("packet first=%llu frames=%u device=%llu qpc100ns=%llu read=%lld flags=0x%lx zero=%u\n",
               first,frames,device,qpc,readTime.QuadPart,flags,zeros);
        if(broken) return E_FAIL;
        if(FAILED(hr)) return hr;
        first+=frames;
        if(quiet>=100 && elapsed>=reference_bins) return S_OK;
    }
    return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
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
    double peak_rms=0, peak_ratio[2]={0,0};
    unsigned audible_windows=0;
    double *values=NULL;
    FILE *ready=NULL;
    HMIDIOUT midi=NULL;
    unsigned midi_step=0;
    ULONGLONG midi_start=0;
    int result=1;
    DWORD pid;
    BOOL control;
    BOOL startup=argc==4 && !wcscmp(argv[2],L"--startup");
    UINT32 bins=0;
    if(startup) {
        wchar_t *end;
        bins=wcstoul(argv[3],&end,10);
        if(!bins || *end) return 2;
    } else if(argc!=3 || !wcscmp(argv[2],L"--startup")) return 2;
    control=!wcscmp(argv[2],L"--midi-control");
    if(control) pid=GetCurrentProcessId();
    else {
        wchar_t *end;
        pid=wcstoul(argv[startup?1:2],&end,10);
        if(!pid || *end) return 2;
    }
    // Buffer the 160 s packet trace locally so pipe backpressure cannot stall capture.
    if(startup) {
        static char trace[4*1024*1024];
        if(setvbuf(stdout,trace,_IOFBF,sizeof trace)) return 2;
    }
    else setvbuf(stdout,NULL,_IONBF,0);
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
    values=CoTaskMemAlloc((size_t)window*sizeof(*values));
    if(!values) {hr=E_OUTOFMEMORY;goto done;}
    IAudioClient_Release(client);
    client=NULL;
    hr=process_capture(pid,&client);
    if(FAILED(hr)) goto done;
    printf("audio-process-tree pid=%lu\n",pid);
    hr=IAudioClient_Initialize(client,AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK,startup?10000000:1000000,0,format,NULL);
    if(FAILED(hr)) goto done;
    hr=IAudioClient_GetService(client,&capture_iid,(void **)&capture);
    if(FAILED(hr)) goto done;
    if(startup) {
        UINT32 capacity;
        hr=IAudioClient_GetBufferSize(client,&capacity);
        if(FAILED(hr)) goto done;
        printf("capture buffer frames=%u\n",capacity);
        if(!SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL)) goto done;
    }
    hr=IAudioClient_Start(client);
    if(FAILED(hr)) goto done;
    started=TRUE;
    if(startup) {
        queue_open(pid);
        hr=startup_levels(capture,format,floating,bins);
        queue_close();
        fflush(stdout);
        result=FAILED(hr);
        goto done;
    }
    /* Interactive playback waits for readiness. Startup records an already booting guest. */
    if(wcscmp(argv[1],L"-")) {
    if(_wfopen_s(&ready,argv[1],L"wb") || !ready) { hr=E_FAIL; goto done; }
    fprintf(ready,"ready rate=%lu channels=%u bits=%u\n",
            format->nSamplesPerSec,format->nChannels,format->wBitsPerSample);
    fclose(ready); ready=NULL;
    }
    /* Optional native control uses the same messages as midi_tones.asm. It
     * calibrates the observer/synth contract, never substitutes for guest MCI. */
    if(control) {
        static const DWORD setup[]={0x0065b0,0x0064b0,0x0206b0,0x0026b0,
                                   0x7f07b0,0x7f0bb0,0x004fc0,0x4600e0};
        if(midiOutOpen(&midi,MIDI_MAPPER,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
            hr=E_FAIL; goto done;
        }
        for(unsigned i=0;i<sizeof(setup)/sizeof(setup[0]);i++)
            if(midiOutShortMsg(midi,setup[i])!=MMSYSERR_NOERROR) {hr=E_FAIL;goto done;}
        midi_start=GetTickCount64();
    }
    deadline=GetTickCount64()+60000;
    while(GetTickCount64()<deadline && phase<2) {
        if(midi) {
            static const DWORD times[]={500,1500,1600,2600};
            static const DWORD notes[]={0x644790,0x004780,0x645390,0x005380};
            while(midi_step<4 && GetTickCount64()-midi_start>=times[midi_step]) {
                if(midiOutShortMsg(midi,notes[midi_step++])!=MMSYSERR_NOERROR) {hr=E_FAIL;goto done;}
            }
        }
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
            values[n]=v;
            for(unsigned k=0;k<2;k++) {
                double a=6.283185307179586*(k?1000:500)*n/format->nSamplesPerSec;
                re[k]+=v*cos(a); im[k]+=v*sin(a);
            }
            if(++n==window) {
                double power[2], rms=sqrt(energy/n);
                for(unsigned k=0;k<2;k++) power[k]=2*(re[k]*re[k]+im[k]*im[k])/(n*n);
                if(rms>peak_rms) peak_rms=rms;
                if(rms>0.001) {
                    audible_windows++;
                    report_spectrum(values,n,format->nSamplesPerSec);
                    printf("audio-window index=%u rms=%.6f ratio-500=%.6f ratio-1000=%.6f\n",
                           audible_windows,rms,power[0]/(energy/n),power[1]/(energy/n));
                    for(unsigned k=0;k<2;k++) {
                        double ratio=power[k]/(energy/n);
                        if(ratio>peak_ratio[k]) peak_ratio[k]=ratio;
                    }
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
    printf("audio-output metrics peak-rms=%.6f audible-windows=%u peak-ratio-500=%.6f peak-ratio-1000=%.6f\n",
           peak_rms,audible_windows,peak_ratio[0],peak_ratio[1]);
    printf("audio-output result=%s hresult=0x%08lx tones=%u first-windows=%u second-windows=%u\n",
           result==0?"PASS":"FAIL",(unsigned long)hr,phase,accepted[0],accepted[1]);
    if(ready) fclose(ready);
    if(midi) {midiOutReset(midi);midiOutClose(midi);}
    if(started) IAudioClient_Stop(client);
    if(capture) IAudioCaptureClient_Release(capture);
    if(client) IAudioClient_Release(client);
    if(device) IMMDevice_Release(device);
    if(enumerator) IMMDeviceEnumerator_Release(enumerator);
    if(format) CoTaskMemFree(format);
    if(values) CoTaskMemFree(values);
    if(initialized) CoUninitialize();
    return result;
}
