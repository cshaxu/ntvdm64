/* Real DSP command/DMA/completion code; external sinks are deterministic. */
#include <stdio.h>
#include <windows.h>
#include "compat/include/sb_pcm.h"
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <sas.h>
#include <dma.h>
#include <quick_ev.h>
#include <ica.h>
#include <nt_eoi.h>
#include "sndblst.h"
#include "nt_sb.h"
#include "ntvdm-exe/session/session.h"

extern void sas_init(PHY_ADDR), c_cpu_init(void), c_setPG(int), c_setPE(int), c_setCR3(IU32);
extern IU8 *c_GetLinAdd(IU32);
extern DMA_ADAPT *pDmaAdp;
extern DMA_CNTRL *pDcp;
extern WORD Chan;
extern USHORT SbDmaChannel, SbInterrupt;
extern CRITICAL_SECTION DspLock;
extern BOOL SbAnswerDMAPosition, bWriteBurstStarted;
extern void StopDspTransfer(IBOOL);
extern IU16 DspVoiceGain(void);
static unsigned volume_writes;
static MMRESULT WINAPI observe_wave_volume(HWAVEOUT device, DWORD volume)
{
    ++volume_writes;
    return MMSYSERR_NOERROR;
}
static DMA_ADAPT dma;
static SHORT output[65536];
extern void SbGetDMAPosition(void);
extern ULONG DspNumberDmaQueries, DspVirtualInc, DspVirtualIncx;
extern BOOL bExitDMAThread;
extern ULONG PreviousWaveOutPos;
static unsigned hold,expected_rate,fail_close;

static MMRESULT WINAPI open_midi(LPHMIDIOUT out, UINT id, DWORD cb, DWORD arg, DWORD flags)
{
    (void)id; (void)cb; (void)arg; (void)flags;
    *out=(HMIDIOUT)1;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI midi_header(HMIDIOUT device, LPMIDIHDR hdr, UINT size)
{ (void)device; (void)hdr; (void)size; return MMSYSERR_NOERROR; }
static unsigned midi_resets, midi_closes;
static MMRESULT WINAPI midi_reset(HMIDIOUT device)
{ (void)device; ++midi_resets; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI midi_close(HMIDIOUT device)
{ (void)device; ++midi_closes; return MMSYSERR_NOERROR; }
static DWORD midi_volume, fm_volume;
static unsigned midi_writes, fm_writes;
static MMRESULT WINAPI read_midi_volume(HMIDIOUT device, DWORD *value)
{
    if(device!=HMidiOut)return MMSYSERR_INVALHANDLE;
    *value=midi_volume;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI write_midi_volume(HMIDIOUT device, DWORD value)
{
    if(device==HMidiOut){midi_volume=value; ++midi_writes;}
    else if(device==HFM){fm_volume=value; ++fm_writes;}
    else return MMSYSERR_INVALHANDLE;
    return MMSYSERR_NOERROR;
}
static BYTE midi_data;
static unsigned written, interrupts, midi_bytes, opens, closes;
static EOIHOOKPROC eoi;
static int eoi_irq;
static void other_eoi(int irq, int count) { (void)irq; (void)count; }
extern void host_sigio_event(void);
static int overflow, opened, fail_prepare, fail_write;
static WAVEHDR *queue[24];
static unsigned pending;
typedef void (CALLBACK *WaveCallback)(HWAVEOUT,UINT,DWORD_PTR,DWORD_PTR,DWORD_PTR);
static WaveCallback done;
static MMRESULT WINAPI wave_open(LPHWAVEOUT out,UINT id,LPCWAVEFORMATEX format,
                                 DWORD callback,DWORD arg,DWORD flags)
{
    if (!format->nSamplesPerSec || format->wBitsPerSample != 16 || format->nBlockAlign != sizeof(SHORT) ||
        format->nAvgBytesPerSec != format->nSamplesPerSec * sizeof(SHORT) ||
        format->nChannels != 1) return WAVERR_BADFORMAT;
    if (flags == WAVE_FORMAT_QUERY) return MMSYSERR_NOERROR;
    if (opened || !callback || flags != CALLBACK_FUNCTION) return MMSYSERR_ERROR;
    done = (WaveCallback)callback;
    *out = (HWAVEOUT)1;
    expected_rate = format->nSamplesPerSec;
    opened = 1;
    ++opens;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI wave_prepare(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (h->dwBufferLength != 512 * sizeof(SHORT)) overflow=1;
    if (fail_prepare) { fail_prepare=0; return MMSYSERR_ERROR; }
    h->dwFlags |= WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI wave_unprepare(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (h->dwFlags & WHDR_INQUEUE) overflow=1;
    h->dwFlags &= ~WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI wave_write(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (!opened || !(h->dwFlags & WHDR_PREPARED) || (h->dwFlags & WHDR_INQUEUE)
        || pending >= 24 || h->dwBufferLength % sizeof(SHORT) ||
        h->dwBufferLength > 512 * sizeof(SHORT) ||
        written+h->dwBufferLength / sizeof(SHORT) > 65536) {
        overflow=1;
        return MMSYSERR_ERROR;
    }
    if (fail_write && written) { fail_write=0; return MMSYSERR_ERROR; }
    h->dwFlags = WHDR_PREPARED | WHDR_INQUEUE;
    queue[pending++] = h;
    memcpy(output+written,h->lpData,h->dwBufferLength);
    written += h->dwBufferLength / sizeof(SHORT);
    return MMSYSERR_NOERROR;
}
static void release_header(void)
{
    WAVEHDR *h = queue[0];
    memmove(queue,queue+1,--pending*sizeof(*queue));
    h->dwFlags = WHDR_PREPARED | WHDR_DONE;
    done(HWaveOut,WOM_DONE,0,(DWORD_PTR)h,0);
}
static int paused;
static MMRESULT WINAPI wave_pause(HWAVEOUT device)
{ paused=1; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI wave_restart(HWAVEOUT device)
{ paused=0; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI wave_reset(HWAVEOUT device)
{
    if (fail_close==2) { fail_close=0; return MMSYSERR_ERROR; }
    while (pending) release_header();
    paused=0;
    written=0;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI wave_close(HWAVEOUT device)
{
    if (fail_close) { fail_close=0; return MMSYSERR_ERROR; }
    if (pending || !opened) overflow=1;
    opened=0;
    ++closes;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI wave_volume(HWAVEOUT device, DWORD *value)
{ *value=0; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI wave_position(HWAVEOUT device, LPMMTIME time, UINT size)
{ time->u.cb=0; return MMSYSERR_NOERROR; }

void SoundInterrupt(unsigned adapter,unsigned line,int count)
{ (void)adapter;(void)line;(void)count; interrupts++; }
BOOL SoundDelay(int irq,int count,ULONG delay)
{ (void)irq;(void)delay; if(count) interrupts++; return TRUE; }
void SoundClearInterrupt(IU32 adapter,IU32 line)
{ (void)adapter;(void)line; }
BOOL SoundRegister(int irq,EOIHOOKPROC fn)
{ if(eoi)return FALSE; eoi_irq=irq; eoi=fn; return TRUE; }
BOOL SoundRemove(int irq,EOIHOOKPROC fn)
{ if(irq!=eoi_irq || eoi!=fn)return FALSE; eoi=NULL; return TRUE; }
void SoundMidi(BYTE data)
{
    midi_data=data;
    midi_bytes++;
    BufferDspMidi(data);
}
extern VOID VsbByteOut(WORD, BYTE);
extern VOID VsbByteIn(WORD, BYTE *);
extern void SendMidiRequest(void);
static DWORD last_short;
static unsigned short_count;
static MMRESULT WINAPI observe_short(HMIDIOUT device,DWORD message)
{
    (void)device;
    last_short=message & 0xffffff;
    ++short_count;
    return MMSYSERR_NOERROR;
}

static int check_midi_reset(void)
{
    unsigned path;
    bDevicesActive=TRUE;
    BasePort=0x220;
    MidiShortMsgProc=observe_short;
    for(path=0;path<2;path++){
        WORD data=path ? BasePort+WRITE_PORT : MPU401_DATA_PORT;
        unsigned i;
        const BYTE bytes[]={0x90,60,127,0x91,61,100};
        if(!path)VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
        short_count=0;
        for(i=0;i<sizeof(bytes);i++){
            if(i==2){
                if(path){
                    VsbByteOut(BasePort+RESET_PORT,1);
                    VsbByteOut(BasePort+RESET_PORT,0);
                }else{
                    VsbByteOut(MPU401_COMMAND_PORT,MPU_RESET);
                    VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
                }
            }
            if(path)VsbByteOut(data,MIDI_WRITE_POLL);
            VsbByteOut(data,bytes[i]);
            if(i<5 && short_count)return 109+path;
        }
        if(short_count!=1 || last_short!=0x643d91)return 111+path;
    }
    bDevicesActive=FALSE;
    return 0;
}
static void complete(void)
{
    if (!pending) overflow=1;
    if (!hold) while (pending) release_header();
    host_sigio_event();
}
static SHORT scaled(BYTE value)
{ return (SHORT)(((int)value-128)*256*(int)DspVoiceGain()/65535); }
static void start(WORD address,int reverse)
{
    pDcp->current_address[1][0]=(BYTE)address;
    pDcp->current_address[1][1]=(BYTE)(address>>8);
    pDcp->current_count[1][0]=36; pDcp->current_count[1][1]=0;
    pDcp->mode[1].all=reverse?0x20:0;
    DspWrite(0x40);DspWrite(0xa6);
    DspWrite(0x14);DspWrite(36);DspWrite(0);
}

static void mpu(BYTE data) { VsbByteOut(MPU401_DATA_PORT,data); }
static void dsp_midi(BYTE data)
{
    VsbByteOut(BasePort+WRITE_PORT,MIDI_WRITE_POLL);
    VsbByteOut(BasePort+WRITE_PORT,data);
}
static void dsp_reset(void)
{
    VsbByteOut(BasePort+RESET_PORT,1);
    VsbByteOut(BasePort+RESET_PORT,0);
}

static BYTE captured[513];
static unsigned captured_bytes, busy_headers;
static MIDIHDR *busy_midi[4];
static MMRESULT WINAPI observe_long(HMIDIOUT device, LPMIDIHDR hdr, UINT size)
{
    DWORD n=hdr->dwBufferLength;
    if(device!=HMidiOut || size!=sizeof(*hdr) || !n || n!=hdr->dwBytesRecorded ||
       captured_bytes>sizeof(captured) || n>sizeof(captured)-captured_bytes) {
        captured_bytes=sizeof(captured)+1;
        return MMSYSERR_ERROR;
    }
    memcpy(captured+captured_bytes,hdr->lpData,n);
    captured_bytes+=n;
    if(busy_headers){
        hdr->dwFlags|=MHDR_INQUEUE;
        busy_midi[--busy_headers]=hdr;
    }
    return MMSYSERR_NOERROR;
}

static int check_midi_isolation(void)
{
    static const unsigned lengths[]={127,128,129,257,513,2,3};
    BYTE ack, expected[sizeof(captured)];
    unsigned i,j;
    bDevicesActive=TRUE;
    MidiLongMsgProc=observe_long;
    short_count=midi_resets=midi_closes=0;
    VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
    mpu(0x90);mpu(60);dsp_reset();mpu(127);
    if(short_count!=1 || last_short!=0x7f3c90)return 141;
    VsbByteIn(MPU401_DATA_PORT,&ack);
    if(ack!=0xfe || midi_resets || midi_closes)return 142;
    dsp_reset();mpu(61);mpu(100);
    if(short_count!=2 || ((last_short&0xffff)!=0x643d && last_short!=0x643d90))return 143;
    mpu(0x80);mpu(60);mpu(0xf8);
    if(short_count!=3 || (last_short&255)!=0xf8)return 144;
    start(0x4000,0);
    if(!pending)return 145;
    complete();dsp_reset();dsp_reset();mpu(64);
    if(pending || short_count!=4 || last_short!=0x403c80 || midi_resets || midi_closes)return 146;
    mpu(0x90);mpu(62);dsp_midi(0x91);dsp_midi(63);mpu(101);
    if(short_count!=5 || last_short!=0x653e90)return 147;
    dsp_midi(102);
    if(short_count!=6 || last_short!=0x663f91)return 148;
    mpu(64);mpu(103);
    if(short_count!=7 || last_short!=0x674090)return 149;

    /* A second port can change status between the two running data bytes. */
    mpu(65);dsp_midi(0xc1);dsp_midi(1);mpu(100);
    if(short_count!=9 || last_short!=0x644190)return 156;

    /* FF silences the host, but DSP can still finish without another MPU command. */
    dsp_midi(0x81);dsp_midi(63);mpu(0x90);mpu(65);
    VsbByteOut(MPU401_COMMAND_PORT,MPU_RESET);
    if(midi_resets!=1 || midi_closes!=1 || HMidiOut || midi_volume!=0x43214321)return 150;
    dsp_midi(64);
    if(!HMidiOut || short_count!=10 || last_short!=0x403f81)return 151;
    VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
    mpu(104);
    if(short_count!=10)return 152;

    /* Cross the ring boundary and compare every transmitted SysEx byte. */
    for(i=0;i<1023;i++){
        mpu(0x90);mpu((BYTE)(i&127));mpu(127);
        if(last_short!=(0x7f0090|((i&127)<<8)))return 153;
    }
    if(short_count!=1033)return 154;
    short_count=0;
    for(i=0;i<sizeof(lengths)/sizeof(lengths[0]);i++){
        unsigned n=lengths[i];
        captured_bytes=0;
        for(j=0;j<n;j++){
            if(j==n/2){
                mpu(0xfa);
                dsp_midi(0x91);dsp_midi(61);
                dsp_reset();
                dsp_midi(100);
            }
            expected[j]=(BYTE)(!j ? 0xf0 : j==n-1 ? 0xf7 : j&127);
            mpu(expected[j]);
        }
        if(short_count!=i+1 || (last_short&255)!=0xfa ||
           captured_bytes!=n || memcmp(captured,expected,n))return 155;
    }

    /* DSP reset preserves the pending fifth record. FF stops the old endpoint. */
    for(j=0;j<2;j++){
        captured_bytes=0;
        busy_headers=4;
        for(i=0;i<5;i++){
            mpu(0xf0);mpu((BYTE)i);mpu(1);mpu(0xf7);
        }
        if(busy_headers || captured_bytes!=16)return 160;
        if(!j)dsp_reset();
        for(i=0;i<4;i++){
            if(!(busy_midi[i]->dwFlags&MHDR_INQUEUE))return 161;
            busy_midi[i]->dwFlags&=~MHDR_INQUEUE;
        }
        if(!j){
            SendMidiRequest();
            if(captured_bytes!=20 || memcmp(captured+16,"\xf0\x04\x01\xf7",4))return 162;
        }else{
            VsbByteOut(MPU401_COMMAND_PORT,MPU_RESET);
            VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
            mpu(0x90);mpu(60);mpu(101);
            if(captured_bytes!=16 || last_short!=0x653c90)return 167;
        }
    }
    dsp_midi(0x91);dsp_midi(60);mpu(0x90);mpu(61);
    DetachMidi();
    if(!InitializeMidi())return 163;
    short_count=0;
    mpu(64);dsp_midi(64);
    if(short_count)return 164;
    mpu(0x90);mpu(62);mpu(100);
    if(short_count!=1 || last_short!=0x643e90)return 165;
    bDevicesActive=FALSE;
    return 0;
}
/* Use a two-slot ring to force wrap, backpressure and out-of-order returns. */
static MMRESULT WINAPI accept_pcm(HWAVEOUT device, LPWAVEHDR header, UINT size)
{
    header->dwFlags=WHDR_INQUEUE;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI reject_pcm(HWAVEOUT device, LPWAVEHDR header, UINT size)
{
    return MMSYSERR_NOMEM;
}
static int pcm_returns(void)
{
    sb_pcm_queue q;
    WAVEHDR headers[2]={0};
    SHORT data[2][3];
    BYTE samples[]={0,128,255};
    ULONG n;
    headers[0].lpData=(LPSTR)data[0];headers[1].lpData=(LPSTR)data[1];
    sb_pcm_reset(&q,headers,2);
    if(sb_pcm_write(&q,NULL,reject_pcm,samples,3,65535,&n)!=MMSYSERR_NOMEM ||
       n || !sb_pcm_ready(&q,0))return 133;
    if(sb_pcm_write(&q,NULL,accept_pcm,samples,3,65535,&n) || n!=3 ||
       data[0][0]!=-32768 || data[0][1] || data[0][2]!=32512)return 134;
    if(!sb_pcm_ready(&q,3) || sb_pcm_ready(&q,3))return 135;
    if(sb_pcm_write(&q,NULL,accept_pcm,samples,1,0,&n) || n!=1 || data[1][0])return 136;
    headers[1].dwFlags=WHDR_DONE;
    sb_pcm_progress(&q);
    if(sb_pcm_write(&q,NULL,accept_pcm,samples,2,0,&n) || n || sb_pcm_ready(&q,4))return 137;
    headers[0].dwFlags=WHDR_DONE;
    sb_pcm_progress(&q);
    if(!sb_pcm_ready(&q,0))return 138;
    if(sb_pcm_write(&q,NULL,accept_pcm,samples,2,0,&n) || n!=2 ||
       headers[0].dwBufferLength!=4 || sb_pcm_ready(&q,1) || !sb_pcm_ready(&q,2))return 139;
    sb_pcm_reset(&q,headers,2);
    if(!sb_pcm_ready(&q,0))return 140;
    return 0;
}

int main(void)
{
    int pcm_result=pcm_returns();
    if(pcm_result)return pcm_result;
    ntvdm_exe_session owner;unsigned pg,reverse,k,i,cases=0;
    const WORD starts[]={0x0ff8,0xfff8,7};
    OpenProc=wave_open;
    PrepareHeaderProc=wave_prepare;
    UnprepareHeaderProc=wave_unprepare;
    WriteProc=wave_write;
    ResetProc=wave_reset;
    PauseProc=wave_pause;
    RestartProc=wave_restart;
    CloseProc=wave_close;
    GetVolumeProc=wave_volume;
    GetPositionProc=wave_position;
    SetVolumeProc=observe_wave_volume;
    ntvdm_exe_session_initialize(&owner,41);
    if(!ntvdm_exe_session_activate(&owner)||!ntvdm_exe_session_thread_bind(&owner))return 2;
    sas_init(0x200000);
    if(!ntvdm_exe_session_guest_memory_begin(&owner))return 2;
    c_cpu_init();SbDmaChannel=1;
    if(!PrepareWaveInitialization())return 2;
    pDmaAdp=&dma;pDcp=&dma.controller[0];Chan=1;dma.pages.page[1]=8;
    for(i=0;i<2048;i++)sas_PW32(0x1000+i*4,0);
    sas_PW32(0x1000,0x2007);
    for(i=0;i<1024;i++)sas_PW32(0x2000+i*4,0x90007);
    for(i=0;i<4096;i++)sas_PW8(0x90000+i,0xee);
    {
        unsigned prior=interrupts;
        for(i=0;i<37;i++)sas_PW8(0x84000+i,(BYTE)(i+1));
        MixerSetMasterVolume(14);
        MixerSetVoiceVolume(6);
        pDcp->current_count[1][1]=4;
        fail_write=1;
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x14);DspWrite(0xff);DspWrite(3);
        if(fail_write || written!=512 || pending!=1 || interrupts!=prior)return 87;
        complete();
        if(written!=512 || pending || interrupts!=prior)return 88;
        StopDspTransfer(TRUE);
        start(0x4000,0);
        DspWrite(0xd0);
        host_sigio_event();
        if(!paused || written!=37 || !pending || interrupts!=prior)return 94;
        DspWrite(0xd4);
        host_sigio_event();
        if(paused || written!=37 || !pending || interrupts!=prior)return 25;
        for(i=0;i<37;i++)if(output[i]!=scaled((BYTE)(i+1)))return 26;
        complete();
        if(interrupts!=prior+1 || pending)return 28;
        start(0x4000,0);
        ResetDSP();
        host_sigio_event();
        if(!opened || written || pending || bWriteBurstStarted || interrupts!=prior+1)return 96;
    }
    /* A 16-bit terminal count of FFFFh on the DSP means 65536 samples. */
    for(i=0;i<65536;i++)sas_PW8(0x80000+i,(BYTE)(i^(i>>8)));
    pDcp->current_address[1][0]=0xfe;pDcp->current_address[1][1]=0xff;
    pDcp->current_count[1][0]=0xfe;pDcp->current_count[1][1]=0xff;
    pDcp->mode[1].all=0;
    DspWrite(0x40);DspWrite(0xa6);
    DspWrite(0x14);DspWrite(0xff);DspWrite(0xff);
    if(pending!=24 || written!=24*512)return 113;
    sas_PW8(0x84000,0x77);
    while(written<65536 && pending)complete();
    if(written!=65536 || !pending || overflow)return 71;
    for(i=0;i<65536;i++) {
        WORD offset=(WORD)(0xfffe+i);
        if(output[i]!=scaled((BYTE)(offset^(offset>>8))))return 72;
    }
    complete();
    for(pg=0;pg<2;pg++) {
        c_setPG(0);c_setCR3(0x1000);if(pg){c_setPE(1);c_setPG(1);}
        for(reverse=0;reverse<2;reverse++)for(k=0;k<3;k++) {
            WORD address=starts[k];unsigned prior=interrupts;
            for(i=0;i<37;i++){sas_PW8(0x80000|address,(BYTE)(i+1));address=(WORD)(address+(reverse?-1:1));}
            memset(output,0xcc,sizeof(output));start(starts[k],reverse);
            if(pg && *c_GetLinAdd(0x80000|starts[k])!=0xee)return 3;
            if(written!=37 || output[37]!=(SHORT)0xcccc || !pending || interrupts!=prior)return 4;
            for(i=0;i<37;i++)if(output[i]!=scaled((BYTE)(i+1)))return 5;
            complete();
            if(interrupts!=prior+1 || pending || SbAnswerDMAPosition || bWriteBurstStarted)return 6;
            if(pDcp->current_address[1][0]!=(BYTE)address || pDcp->current_address[1][1]!=(BYTE)(address>>8))return 7;
            cases++;
        }
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
        pDcp->mode[1].all=0;pDcp->current_count[1][0]=10;
        sas_PW8(0x84000,0x55);
        sas_PW8(0x84001,0x66);
        DspWrite(0x24);DspWrite(1);DspWrite(0);
        if(sas_PR8(0x84000)!=0x80 || sas_PR8(0x84001)!=0x66 || sas_PR8(0x90000)!=0xee)return 70;
        TableMunger(0);TableMunger(0);
        if(sas_PR8(0x84000)!=0x20 || sas_PR8(0x84001)!=0xc5)return 8;
    }
    c_setPG(0);
    {
        unsigned prior=interrupts;
        StopDspTransfer(TRUE);
        fail_prepare=1;
        start(0x4000,0);
        if(fail_prepare || pending || interrupts!=prior)return 25;
        StopDspTransfer(TRUE);
        if(overflow || opened || eoi)return 26;
    }
    start(0x4000,0);StopDspTransfer(TRUE);
    if(pending || opened || eoi)return 9;
    DspWrite(0xd3);
    start(0x4000,0);
    if (DspVoiceGain() || output[0]!=0) return 40;
    DspWrite(0xd1);
    complete();
    start(0x4000,0);complete();
    {
        unsigned prior=interrupts;
        start(0x4000,0);DspWrite(0xd0);complete();
        if(interrupts!=prior || pending)return 13;
        DspWrite(0xd4);host_sigio_event();
        if(interrupts!=prior+1)return 14;
    }
    {
        unsigned master, voice;
        IU16 gains[8][4];
        const unsigned master_gain[]={0,8191,16383,24575,32767,40959,49151,57343};
        const unsigned voice_gain[]={0,16383,32767,49151};
        for(master=0;master<8;master++)for(voice=0;voice<4;voice++) {
            MixerAddrWrite(0x02);MixerDataWrite((BYTE)(master<<1));
            MixerAddrWrite(0x0a);MixerDataWrite((BYTE)(voice<<1));
            gains[master][voice]=MixerGetVoiceGain();
            if(DspVoiceGain()!=gains[master][voice])return 15;
            if(DspVoiceGain()!=(master_gain[master]*voice_gain[voice])/65535u)return 24;
            if((!master || !voice) && DspVoiceGain()!=0)return 16;
            if(master && voice && DspVoiceGain()==0)return 17;
            if(master && gains[master][voice]<gains[master-1][voice])return 18;
            if(voice && gains[master][voice]<gains[master][voice-1])return 19;
            MixerDataWrite((BYTE)((voice<<1)|0xf9));
            if(MixerGetVoiceGain()!=gains[master][voice])return 20;
            MixerAddrWrite(0x02);MixerDataWrite((BYTE)((master<<1)|0xf1));
            if(MixerGetVoiceGain()!=gains[master][voice])return 21;
        }
        /* Change one channel at a time without a second register write. */
        MixerAddrWrite(0x02);MixerDataWrite(0);
        if(DspVoiceGain())return 50;
        MixerAddrWrite(0x02);MixerDataWrite(14);
        if(DspVoiceGain()!=gains[7][3])return 51;
        MixerAddrWrite(0x0a);MixerDataWrite(0);
        if(DspVoiceGain())return 52;
        MixerAddrWrite(0x0a);MixerDataWrite(6);
        if(DspVoiceGain()!=gains[7][3])return 53;
        DspWrite(0xd3);if(DspVoiceGain()!=0)return 22;
        DspWrite(0xd1);if(DspVoiceGain()!=gains[7][3])return 23;
        if(volume_writes)return 86;
        /* Exercise the real mixer and WinMM gain path with separate device sinks. */
        MidiOpenProc=open_midi;
        MidiPrepareHeaderProc=MidiUnprepareHeaderProc=midi_header;
        MidiCloseProc=midi_close;
        MidiResetProc=midi_reset;
        HFM=(HMIDIOUT)&fm_volume;
        GetMidiVolumeProc=read_midi_volume;
        SetMidiVolumeProc=write_midi_volume;
        midi_volume=0x34563456;
        if(!InitializeMidi() || midi_writes)return 103;
        CloseMidiDevice();
        if(!OpenMidiDevice(0) || midi_volume!=0x34563456)return 108;
        midi_writes=0;
        MixerSetMidiVolume(0);
        if(midi_volume || fm_volume || !midi_writes || !fm_writes)return 88;
        for(master=0;master<8;++master){
            unsigned fm;
            for(fm=0;fm<8;++fm){
                DWORD mono=master_gain[master]*master_gain[fm]/65535u;
                unsigned prior=midi_writes;
                MixerAddrWrite(0x06);MixerDataWrite((BYTE)(fm<<1));
                MixerSetMasterVolume((BYTE)(master<<1));
                if(midi_volume!=mono*0x10001u || fm_volume!=midi_volume)return 89;
                if(midi_writes!=prior+2 || fm_writes!=midi_writes)return 90;
                MixerSetVoiceVolume(6);
                if(midi_writes!=prior+2 || fm_writes!=midi_writes)return 91;
            }
        }
        MixerSetMasterVolume(0);
        if(midi_volume || fm_volume || DspVoiceGain())return 92;
        CloseMidiDevice();
        if(midi_volume!=0x34563456)return 104;
        {
            unsigned fm_before=fm_writes;
            if(!OpenMidiDevice(0) || midi_volume || fm_writes!=fm_before)return 105;
            CloseMidiDevice();
            midi_volume=0x43214321;
            MixerSetMasterVolume(14);
            MixerSetMidiVolume(8);
            if(!OpenMidiDevice(0) || midi_volume!=fm_volume || !midi_volume)return 106;
        }
        DetachMidi();
        if(midi_volume!=0x43214321)return 107;
        HFM=NULL;
        if(!InitializeMidi())return 113;
        {
            int rc=check_midi_reset();
            if(rc)return rc;
            rc=check_midi_isolation();
            if(rc)return rc;
        }
        DetachMidi();
        GetMidiVolumeProc=NULL;
        SetMidiVolumeProc=NULL;
        ResetMixer();
    }
    /* Full reset and transfer stop. Close succeeds, fails before destruction,
       or fails in reset while headers are still owned. */
    {
        for(k=0;k<6;k++) {
            unsigned prior=interrupts;
            start(0x4000,0);
            if(!pending || !expected_rate)return 31;
            PreviousWaveOutPos=1;
            hold=1;
            DspWrite(0x40);DspWrite(0xc0);
            complete();
            if(!pending || interrupts!=prior)return 32;
            hold=0;
            complete();
            if(pending || interrupts!=prior+1)return 33;
            if(!k) {
                unsigned original=expected_rate;
                pDcp->current_count[1][0]=36;pDcp->current_count[1][1]=0;
                DspWrite(0x14);DspWrite(36);DspWrite(0);
                if(!pending || original==expected_rate)return 37;
                complete();
            }
            fail_close=k%3;
            if(k<3) {
                bExitDMAThread=TRUE;
                ResetDSP();
            } else StopDspTransfer(TRUE);
            if(fail_close || pending || opened!=(k%3!=0))return 34;
            if(k%3) {
                start(0x4000,0);
                if(pending)return 35;
                if(opened!=(k%3!=0))return 86;
                StopDspTransfer(TRUE);
            }
            start(0x4000,0);
            if(!opened || !pending || overflow)return 36;
            complete();
        }
    }
    /* Three unequal headers per DMA block. The first IRQ must allow
       refill before any callback. EOI cannot rearm without a return. */
    {
        unsigned prior=interrupts;
        StopDspTransfer(TRUE);
        MixerSetMasterVolume(14);MixerSetVoiceVolume(6);
        pDcp->current_count[1][0]=0xff;pDcp->current_count[1][1]=0x3f;
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
        pDcp->mode[1].all=0;
        sas_PW8(0x84000,129);
        DspWrite(0x40);DspWrite(0xd3);
        DspWrite(0x48);DspWrite(0x5f);DspWrite(5);DspWrite(0x1c);
        if(!eoi || pending!=3 || written!=1376 || interrupts!=prior+1)return 115;
        if(output[0]<=0 || output[0]>=256 || output[0]!=scaled(129))return 116;
        eoi(eoi_irq,1);
        if(pending!=6 || written!=2752 || interrupts!=prior+1)return 117;
        host_sigio_event();
        if(interrupts!=prior+1)return 118;
        release_header();host_sigio_event();host_sigio_event();
        if(interrupts!=prior+2 || pending!=5)return 119;
        eoi(eoi_irq,1);host_sigio_event();
        if(pending!=8 || written!=4128 || interrupts!=prior+2)return 120;
        release_header();host_sigio_event();
        if(interrupts!=prior+3 || pending!=7)return 121;
        DspWrite(0xda);eoi(eoi_irq,1);
        if(!eoi || written!=5504 || interrupts!=prior+3)return 122;
        complete();
        if(eoi || pending || interrupts!=prior+4)return 123;

        /* One 3072-frame block at 11 kHz exceeds the time budget. */
        StopDspTransfer(TRUE);
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x48);DspWrite(0xff);DspWrite(11);DspWrite(0x1c);
        if(pending!=6 || interrupts!=prior+4)return 124;
        release_header();host_sigio_event();
        if(pending!=5 || interrupts!=prior+5)return 125;

        /* Halt DMA after EOI. Already submitted audio must keep playing,
           but the returns cannot signal another IRQ until continue. */
        eoi(eoi_irq,1);
        if(pending!=11 || interrupts!=prior+5)return 126;
        DspWrite(0xd0);
        if(paused || pending!=11)return 127;
        complete();
        if(pending || interrupts!=prior+5)return 128;
        DspWrite(0xd4);host_sigio_event();
        if(interrupts!=prior+6 || pending)return 129;
    }
    /* One EOI owner per IRQ, including repeat and cancellation. */
    StopDspTransfer(TRUE);
    DspWrite(0x40);DspWrite(0xa6);
    DspWrite(0x48);DspWrite(36);DspWrite(0);
    pDcp->current_count[1][0]=222;pDcp->current_count[1][1]=0;
    pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
    pDcp->mode[1].all=0;
    sas_PW8(0x84007,0x91);
    DspWrite(0x1c);
    if(!eoi || pending!=2 || written!=37 || !bWriteBurstStarted)return 55;
    sas_PW8(0x84007,0x4e);
    eoi(eoi_irq,1);
    host_sigio_event();
    if(pending!=2 || written!=37 || output[7]!=scaled(0x91))return 56;
    host_sigio_event();
    if(!pending || overflow || written!=37 || !eoi)return 97;
    DspWrite(0x1c);
    if(!eoi || !pending)return 41;
    DspWrite(0x1c);
    if(!eoi || !pending)return 42;
    {
        unsigned before=written;
        eoi(eoi_irq,1);
        if(!pending || written!=before)return 54;
    }
    complete();
    /* A callback registered before a BLASTER IRQ change belongs to the old line. */
    SbInterrupt=(USHORT)(eoi_irq+1);
    eoi(eoi_irq,1);
    SbInterrupt=(USHORT)eoi_irq;
    if(pending)return 78;
    eoi(eoi_irq,-1);
    if(pending)return 43;
    eoi(eoi_irq,1);
    if(!pending)return 44;
    complete();
    DspWrite(0xda);
    eoi(eoi_irq,1);
    if(!eoi || !pending)return 45;
    /* The final auto block remains an auto completion after mode exit. */
    PreviousWaveOutPos=1;
    release_header();host_sigio_event();
    if(!pending || !eoi)return 49;
    complete();
    if(pending || eoi)return 114;
    DspWrite(0x1c);
    if(!eoi || !pending)return 46;
    start(0x4000,0);
    if(eoi || !pending)return 47;
    complete();
    eoi=other_eoi;
    DspWrite(0x1c);
    if(eoi!=other_eoi || pending || opened)return 48;
    eoi=NULL;
    StopDspTransfer(TRUE);
    for(reverse=0;reverse<2;reverse++) {
        WORD address=reverse?3:0xfffc;
        int direction=reverse?-1:1;
        for(k=0;k<4;k++) {
            unsigned count=k<2?9:k==2?512:2048;
            WORD expected=(WORD)(address+direction*count);
            pDcp->current_address[1][0]=(BYTE)address;
            pDcp->current_address[1][1]=(BYTE)(address>>8);
            pDcp->current_count[1][0]=0xff;pDcp->current_count[1][1]=0x1f;
            pDcp->mode[1].all=reverse?0x20:0;
            DspNumberDmaQueries=0;
            DspWrite(0x40);DspWrite(0xa6);
            DspWrite(k==1?0x48:0x14);
            DspWrite((BYTE)(count-1));DspWrite((BYTE)((count-1)>>8));
            if(k==1)DspWrite(0x1c);
            if(k>=2) {
                WORD step=(WORD)(address+direction*(int)(count>>4));
                if(!pending)return 57;
                SbGetDMAPosition();
                if(memcmp(pDcp->current_address[1],&step,2))return 58;
                SbGetDMAPosition();
                step=(WORD)(address+direction*(int)(count>>3));
                if(memcmp(pDcp->current_address[1],&step,2))return 59;
                complete();
            }
            if(pending || memcmp(pDcp->current_address[1],&expected,2))return 60+k;
        }
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0;
        TableMunger(0); TableMunger(0);
        if(sas_PR8(0x80000)!=0x20 || sas_PR8(reverse?0x8ffff:0x80001)!=0xc5 ||
           pDcp->current_address[1][0]!=(BYTE)(direction*2))return 64;
    }
    /* XP saves the initial step even when late queries slow the live one. */
    {
        static const struct {unsigned frames,queries,step;} cases[]={
            {512,0,32},{1024,1,256},{1025,1025,5},{4096,1,512},{4096,16,256}
        };
        for(i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
            unsigned frames=cases[i].frames;
            StopDspTransfer(TRUE);
            pDcp->current_count[1][0]=0xff;pDcp->current_count[1][1]=0x3f;
            pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
            pDcp->mode[1].all=0;
            DspNumberDmaQueries=cases[i].queries;
            DspWrite(0x40);DspWrite(0xa6);
            DspWrite(0x14);DspWrite((BYTE)(frames-1));DspWrite((BYTE)((frames-1)>>8));
            if(!pending || DspNumberDmaQueries || DspVirtualInc!=cases[i].step)return 130;
            if(DspVirtualIncx!=cases[i].step)return 131;
            if(frames==4096) {
                for(k=0;k<frames/cases[i].step;++k)SbGetDMAPosition();
                if(DspVirtualInc!=2 || DspVirtualIncx!=cases[i].step)return 132;
            }
            complete();
        }
    }
    /* Invalid or masked DMA must not arm the position path. */
    for(i=0;i<3;i++) {
        WORD count=i==0?0:i==1?0xffff:511;
        StopDspTransfer(TRUE);
        pDcp->current_count[1][0]=(BYTE)count;
        pDcp->current_count[1][1]=(BYTE)(count>>8);
        pDcp->mask=i==2?2:0;
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x14);DspWrite(0xff);DspWrite(1);
        if(pending || SbAnswerDMAPosition || bWriteBurstStarted)return 79+i;
    }
    pDcp->mask=0;
    /* Command mode, not MIDI data: distinguish single and auto high speed. */
    for(i=0;i<2;i++) {
        unsigned prior=interrupts;
        StopDspTransfer(TRUE);
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
        pDcp->current_count[1][0]=73;pDcp->current_count[1][1]=0;
        pDcp->mode[1].all=0;
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x48);DspWrite(36);DspWrite(0);
        DspWrite(i?0x90:0x91);
        if(!pending || written!=37 || !!eoi!=i)return 73+i;
        complete();
        if(pending || interrupts!=prior+1 || overflow)return 75+i;
        ResetDSP();
        if(eoi || pending)return 77;
    }
    /* UART commands ignore further bytes until reset. Poll consumes one. */
    for(i=0x33;i<=0x39;i++) {
        unsigned before=midi_bytes;
        DspWrite((BYTE)i);
        if(i==0x38) {
            DspWrite(0x91);
            if(midi_bytes!=before+1 || midi_data!=0x91)return 27;
        }
        DspWrite(0x38);DspWrite(0x90);
        if(i>=0x34 && i<=0x37) {
            if(midi_bytes!=before)return 10;
        } else if(midi_bytes!=before+1+(i==0x38) || midi_data!=0x90)return 11;
        if(i>=0x34 && i<=0x37) {
            unsigned data;
            for(data=0;data<256;data++)DspWrite((BYTE)data);
            if(midi_bytes!=before || pending || overflow)return 26;
        }
        ResetDSP();
        before=midi_bytes;
        DspWrite(0x38);DspWrite(0x92);
        if(midi_bytes!=before+1 || midi_data!=0x92)return 25;
    }
    for(i=0;i<2;i++) {
        start(0x4000,0);
        if (!opened || !pending) return 83;
        bExitDMAThread=TRUE;
        ResetDSP();
        if (bExitDMAThread || opened || pending || eoi) return 84;
    }
    start(0x4000,0);
    if (!opened || !pending) return 85;
    CleanUpWave();DeleteCriticalSection(&DspLock);
    if(opened || pending || eoi || overflow || opens!=closes)return 12;
    ntvdm_exe_session_guest_memory_end(&owner);
    fprintf(stderr,"PASS %u real DSP/CCPU transfers; SIGIO backpressure, physical paging, decrement/wrap, WinMM ring refill, deferred completion, cancellation/reopen, MIDI parser, cleanup\n",cases);
    return 0;
}
