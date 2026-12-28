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
static unsigned mvdm_host_host_test_volume_writes;
static MMRESULT WINAPI mvdm_host_host_test_observe_wave_volume(HWAVEOUT device, DWORD volume)
{
    ++mvdm_host_host_test_volume_writes;
    return MMSYSERR_NOERROR;
}
static DMA_ADAPT mvdm_host_host_test_dma;
static SHORT mvdm_host_host_test_output[65536];
extern void SbGetDMAPosition(void);
extern ULONG DspNumberDmaQueries, DspVirtualInc, DspVirtualIncx;
extern BOOL bExitDMAThread;
extern ULONG PreviousWaveOutPos;
static unsigned mvdm_host_host_test_hold,mvdm_host_host_test_expected_rate,mvdm_host_host_test_fail_close;

static MMRESULT WINAPI mvdm_host_host_test_open_midi(LPHMIDIOUT out, UINT id, DWORD cb, DWORD arg, DWORD flags)
{
    (void)id; (void)cb; (void)arg; (void)flags;
    *out=(HMIDIOUT)1;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_midi_header(HMIDIOUT device, LPMIDIHDR hdr, UINT size)
{ (void)device; (void)hdr; (void)size; return MMSYSERR_NOERROR; }
static unsigned mvdm_host_host_test_midi_resets, mvdm_host_host_test_midi_closes;
static MMRESULT WINAPI mvdm_host_host_test_midi_reset(HMIDIOUT device)
{ (void)device; ++mvdm_host_host_test_midi_resets; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI mvdm_host_host_test_midi_close(HMIDIOUT device)
{ (void)device; ++mvdm_host_host_test_midi_closes; return MMSYSERR_NOERROR; }
static DWORD mvdm_host_host_test_midi_volume, mvdm_host_host_test_fm_volume;
static unsigned mvdm_host_host_test_midi_writes, mvdm_host_host_test_fm_writes;
static MMRESULT WINAPI mvdm_host_host_test_read_midi_volume(HMIDIOUT device, DWORD *value)
{
    if(device!=HMidiOut)return MMSYSERR_INVALHANDLE;
    *value=mvdm_host_host_test_midi_volume;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_write_midi_volume(HMIDIOUT device, DWORD value)
{
    if(device==HMidiOut){mvdm_host_host_test_midi_volume=value; ++mvdm_host_host_test_midi_writes;}
    else if(device==HFM){mvdm_host_host_test_fm_volume=value; ++mvdm_host_host_test_fm_writes;}
    else return MMSYSERR_INVALHANDLE;
    return MMSYSERR_NOERROR;
}
static BYTE mvdm_host_host_test_midi_data;
static unsigned mvdm_host_host_test_written, mvdm_host_host_test_interrupts, mvdm_host_host_test_midi_bytes, mvdm_host_host_test_opens, mvdm_host_host_test_closes;
static EOIHOOKPROC mvdm_host_host_test_eoi;
static int mvdm_host_host_test_eoi_irq;
static void mvdm_host_host_test_other_eoi(int irq, int count) { (void)irq; (void)count; }
extern void host_sigio_event(void);
static int mvdm_host_host_test_overflow, mvdm_host_host_test_opened, mvdm_host_host_test_fail_prepare, mvdm_host_host_test_fail_write;
static WAVEHDR *mvdm_host_host_test_queue[24];
static unsigned mvdm_host_host_test_pending;
typedef void (CALLBACK *mvdm_host_host_test_wave_callback)(HWAVEOUT,UINT,DWORD_PTR,DWORD_PTR,DWORD_PTR);
static mvdm_host_host_test_wave_callback mvdm_host_host_test_done;
static MMRESULT WINAPI mvdm_host_host_test_wave_open(LPHWAVEOUT out,UINT id,LPCWAVEFORMATEX format,
                                 DWORD callback,DWORD arg,DWORD flags)
{
    if (!format->nSamplesPerSec || format->wBitsPerSample != 16 || format->nBlockAlign != sizeof(SHORT) ||
        format->nAvgBytesPerSec != format->nSamplesPerSec * sizeof(SHORT) ||
        format->nChannels != 1) return WAVERR_BADFORMAT;
    if (flags == WAVE_FORMAT_QUERY) return MMSYSERR_NOERROR;
    if (mvdm_host_host_test_opened || !callback || flags != CALLBACK_FUNCTION) return MMSYSERR_ERROR;
    mvdm_host_host_test_done = (mvdm_host_host_test_wave_callback)callback;
    *out = (HWAVEOUT)1;
    mvdm_host_host_test_expected_rate = format->nSamplesPerSec;
    mvdm_host_host_test_opened = 1;
    ++mvdm_host_host_test_opens;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_wave_prepare(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (h->dwBufferLength != 512 * sizeof(SHORT)) mvdm_host_host_test_overflow=1;
    if (mvdm_host_host_test_fail_prepare) { mvdm_host_host_test_fail_prepare=0; return MMSYSERR_ERROR; }
    h->dwFlags |= WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_wave_unprepare(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (h->dwFlags & WHDR_INQUEUE) mvdm_host_host_test_overflow=1;
    h->dwFlags &= ~WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_wave_write(HWAVEOUT device, LPWAVEHDR h, UINT size)
{
    if (!mvdm_host_host_test_opened || !(h->dwFlags & WHDR_PREPARED) || (h->dwFlags & WHDR_INQUEUE)
        || mvdm_host_host_test_pending >= 24 || h->dwBufferLength % sizeof(SHORT) ||
        h->dwBufferLength > 512 * sizeof(SHORT) ||
        mvdm_host_host_test_written+h->dwBufferLength / sizeof(SHORT) > 65536) {
        mvdm_host_host_test_overflow=1;
        return MMSYSERR_ERROR;
    }
    if (mvdm_host_host_test_fail_write && mvdm_host_host_test_written) { mvdm_host_host_test_fail_write=0; return MMSYSERR_ERROR; }
    h->dwFlags = WHDR_PREPARED | WHDR_INQUEUE;
    mvdm_host_host_test_queue[mvdm_host_host_test_pending++] = h;
    memcpy(mvdm_host_host_test_output+mvdm_host_host_test_written,h->lpData,h->dwBufferLength);
    mvdm_host_host_test_written += h->dwBufferLength / sizeof(SHORT);
    return MMSYSERR_NOERROR;
}
static void mvdm_host_host_test_release_header(void)
{
    WAVEHDR *h = mvdm_host_host_test_queue[0];
    memmove(mvdm_host_host_test_queue,mvdm_host_host_test_queue+1,--mvdm_host_host_test_pending*sizeof(*mvdm_host_host_test_queue));
    h->dwFlags = WHDR_PREPARED | WHDR_DONE;
    mvdm_host_host_test_done(HWaveOut,WOM_DONE,0,(DWORD_PTR)h,0);
}
static int mvdm_host_host_test_paused;
static MMRESULT WINAPI mvdm_host_host_test_wave_pause(HWAVEOUT device)
{ mvdm_host_host_test_paused=1; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI mvdm_host_host_test_wave_restart(HWAVEOUT device)
{ mvdm_host_host_test_paused=0; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI mvdm_host_host_test_wave_reset(HWAVEOUT device)
{
    if (mvdm_host_host_test_fail_close==2) { mvdm_host_host_test_fail_close=0; return MMSYSERR_ERROR; }
    while (mvdm_host_host_test_pending) mvdm_host_host_test_release_header();
    mvdm_host_host_test_paused=0;
    mvdm_host_host_test_written=0;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_wave_close(HWAVEOUT device)
{
    if (mvdm_host_host_test_fail_close) { mvdm_host_host_test_fail_close=0; return MMSYSERR_ERROR; }
    if (mvdm_host_host_test_pending || !mvdm_host_host_test_opened) mvdm_host_host_test_overflow=1;
    mvdm_host_host_test_opened=0;
    ++mvdm_host_host_test_closes;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_wave_volume(HWAVEOUT device, DWORD *value)
{ *value=0; return MMSYSERR_NOERROR; }
static MMRESULT WINAPI mvdm_host_host_test_wave_position(HWAVEOUT device, LPMMTIME time, UINT size)
{ time->u.cb=0; return MMSYSERR_NOERROR; }

void mvdm_host_host_test_sound_interrupt(unsigned adapter,unsigned line,int count)
{ (void)adapter;(void)line;(void)count; mvdm_host_host_test_interrupts++; }
static unsigned mvdm_host_host_test_delayed;
BOOL mvdm_host_host_test_sound_delay(int irq,int count,ULONG delay)
{
    if (irq == SbInterrupt && count == 1 && delay == 1000) ++mvdm_host_host_test_delayed;
    if (count) ++mvdm_host_host_test_interrupts;
    return TRUE;
}
void mvdm_host_host_test_sound_clear_interrupt(IU32 adapter,IU32 line)
{ (void)adapter;(void)line; }
BOOL mvdm_host_host_test_sound_register(int irq,EOIHOOKPROC fn)
{ if(mvdm_host_host_test_eoi)return FALSE; mvdm_host_host_test_eoi_irq=irq; mvdm_host_host_test_eoi=fn; return TRUE; }
BOOL mvdm_host_host_test_sound_remove(int irq,EOIHOOKPROC fn)
{ if(irq!=mvdm_host_host_test_eoi_irq || mvdm_host_host_test_eoi!=fn)return FALSE; mvdm_host_host_test_eoi=NULL; return TRUE; }
void mvdm_host_host_test_sound_midi(BYTE data)
{
    mvdm_host_host_test_midi_data=data;
    mvdm_host_host_test_midi_bytes++;
    BufferDspMidi(data);
}
extern VOID VsbByteOut(WORD, BYTE);
extern VOID VsbByteIn(WORD, BYTE *);
extern void SendMidiRequest(void);
static DWORD mvdm_host_host_test_last_short;
static unsigned mvdm_host_host_test_short_count;
static MMRESULT WINAPI mvdm_host_host_test_observe_short(HMIDIOUT device,DWORD message)
{
    (void)device;
    mvdm_host_host_test_last_short=message & 0xffffff;
    ++mvdm_host_host_test_short_count;
    return MMSYSERR_NOERROR;
}

static int mvdm_host_host_test_check_midi_reset(void)
{
    unsigned path;
    MidiShortMsgProc=mvdm_host_host_test_observe_short;
    for(path=0;path<2;path++){
        WORD data=path ? BasePort+WRITE_PORT : MPU401_DATA_PORT;
        unsigned i;
        const BYTE bytes[]={0x90,60,127,0x91,61,100};
        if(!path)VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
        mvdm_host_host_test_short_count=0;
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
            if(i<5 && mvdm_host_host_test_short_count)return 109+path;
        }
        if(mvdm_host_host_test_short_count!=1 || mvdm_host_host_test_last_short!=0x643d91)return 111+path;
    }
    bDevicesActive=FALSE;
    return 0;
}
static void mvdm_host_host_test_complete(void)
{
    if (!mvdm_host_host_test_pending) mvdm_host_host_test_overflow=1;
    if (!mvdm_host_host_test_hold) while (mvdm_host_host_test_pending) mvdm_host_host_test_release_header();
    host_sigio_event();
}
static SHORT mvdm_host_host_test_scaled(BYTE value)
{ return (SHORT)(((int)value-128)*256*(int)DspVoiceGain()/65535); }
static void mvdm_host_host_test_start(WORD address,int reverse)
{
    pDcp->current_address[1][0]=(BYTE)address;
    pDcp->current_address[1][1]=(BYTE)(address>>8);
    pDcp->current_count[1][0]=36; pDcp->current_count[1][1]=0;
    pDcp->mode[1].all=reverse?0x20:0;
    DspWrite(0x40);DspWrite(0xa6);
    DspWrite(0x14);DspWrite(36);DspWrite(0);
}

static void mvdm_host_host_test_mpu(BYTE data) { VsbByteOut(MPU401_DATA_PORT,data); }
static void mvdm_host_host_test_dsp_midi(BYTE data)
{
    VsbByteOut(BasePort+WRITE_PORT,MIDI_WRITE_POLL);
    VsbByteOut(BasePort+WRITE_PORT,data);
}
static void mvdm_host_host_test_dsp_reset(void)
{
    VsbByteOut(BasePort+RESET_PORT,1);
    VsbByteOut(BasePort+RESET_PORT,0);
}

static BYTE mvdm_host_host_test_captured[513];
static unsigned mvdm_host_host_test_captured_bytes, mvdm_host_host_test_busy_headers;
static MIDIHDR *mvdm_host_host_test_busy_midi[4];
static MMRESULT WINAPI mvdm_host_host_test_observe_long(HMIDIOUT device, LPMIDIHDR hdr, UINT size)
{
    DWORD n=hdr->dwBufferLength;
    if(device!=HMidiOut || size!=sizeof(*hdr) || !n || n!=hdr->dwBytesRecorded ||
       mvdm_host_host_test_captured_bytes>sizeof(mvdm_host_host_test_captured) || n>sizeof(mvdm_host_host_test_captured)-mvdm_host_host_test_captured_bytes) {
        mvdm_host_host_test_captured_bytes=sizeof(mvdm_host_host_test_captured)+1;
        return MMSYSERR_ERROR;
    }
    memcpy(mvdm_host_host_test_captured+mvdm_host_host_test_captured_bytes,hdr->lpData,n);
    mvdm_host_host_test_captured_bytes+=n;
    if(mvdm_host_host_test_busy_headers){
        hdr->dwFlags|=MHDR_INQUEUE;
        mvdm_host_host_test_busy_midi[--mvdm_host_host_test_busy_headers]=hdr;
    }
    return MMSYSERR_NOERROR;
}

static int mvdm_host_host_test_check_midi_isolation(void)
{
    static const unsigned lengths[]={127,128,129,257,513,2,3};
    BYTE ack, expected[sizeof(mvdm_host_host_test_captured)];
    unsigned i,j;
    bDevicesActive=TRUE;
    MidiLongMsgProc=mvdm_host_host_test_observe_long;
    mvdm_host_host_test_short_count=mvdm_host_host_test_midi_resets=mvdm_host_host_test_midi_closes=0;
    VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
    mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(60);mvdm_host_host_test_dsp_reset();mvdm_host_host_test_mpu(127);
    if(mvdm_host_host_test_short_count!=1 || mvdm_host_host_test_last_short!=0x7f3c90)return 141;
    VsbByteIn(MPU401_DATA_PORT,&ack);
    if(ack!=0xfe || mvdm_host_host_test_midi_resets || mvdm_host_host_test_midi_closes)return 142;
    mvdm_host_host_test_dsp_reset();mvdm_host_host_test_mpu(61);mvdm_host_host_test_mpu(100);
    if(mvdm_host_host_test_short_count!=2 || ((mvdm_host_host_test_last_short&0xffff)!=0x643d && mvdm_host_host_test_last_short!=0x643d90))return 143;
    mvdm_host_host_test_mpu(0x80);mvdm_host_host_test_mpu(60);mvdm_host_host_test_mpu(0xf8);
    if(mvdm_host_host_test_short_count!=3 || (mvdm_host_host_test_last_short&255)!=0xf8)return 144;
    mvdm_host_host_test_start(0x4000,0);
    if(!mvdm_host_host_test_pending)return 145;
    mvdm_host_host_test_complete();mvdm_host_host_test_dsp_reset();mvdm_host_host_test_dsp_reset();mvdm_host_host_test_mpu(64);
    if(mvdm_host_host_test_pending || mvdm_host_host_test_short_count!=4 || mvdm_host_host_test_last_short!=0x403c80 || mvdm_host_host_test_midi_resets || mvdm_host_host_test_midi_closes)return 146;
    mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(62);mvdm_host_host_test_dsp_midi(0x91);mvdm_host_host_test_dsp_midi(63);mvdm_host_host_test_mpu(101);
    if(mvdm_host_host_test_short_count!=5 || mvdm_host_host_test_last_short!=0x653e90)return 147;
    mvdm_host_host_test_dsp_midi(102);
    if(mvdm_host_host_test_short_count!=6 || mvdm_host_host_test_last_short!=0x663f91)return 148;
    mvdm_host_host_test_mpu(64);mvdm_host_host_test_mpu(103);
    if(mvdm_host_host_test_short_count!=7 || mvdm_host_host_test_last_short!=0x674090)return 149;

    /* A second port can change status between the two running data bytes. */
    mvdm_host_host_test_mpu(65);mvdm_host_host_test_dsp_midi(0xc1);mvdm_host_host_test_dsp_midi(1);mvdm_host_host_test_mpu(100);
    if(mvdm_host_host_test_short_count!=9 || mvdm_host_host_test_last_short!=0x644190)return 156;

    /* FF silences the host, but DSP can still finish without another MPU command. */
    mvdm_host_host_test_dsp_midi(0x81);mvdm_host_host_test_dsp_midi(63);mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(65);
    VsbByteOut(MPU401_COMMAND_PORT,MPU_RESET);
    if(mvdm_host_host_test_midi_resets!=1 || mvdm_host_host_test_midi_closes!=1 || HMidiOut || mvdm_host_host_test_midi_volume!=0x43214321)return 150;
    mvdm_host_host_test_dsp_midi(64);
    if(!HMidiOut || mvdm_host_host_test_short_count!=10 || mvdm_host_host_test_last_short!=0x403f81)return 151;
    VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
    mvdm_host_host_test_mpu(104);
    if(mvdm_host_host_test_short_count!=10)return 152;

    /* Cross the ring boundary and compare every transmitted SysEx byte. */
    for(i=0;i<1023;i++){
        mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu((BYTE)(i&127));mvdm_host_host_test_mpu(127);
        if(mvdm_host_host_test_last_short!=(0x7f0090|((i&127)<<8)))return 153;
    }
    if(mvdm_host_host_test_short_count!=1033)return 154;
    mvdm_host_host_test_short_count=0;
    for(i=0;i<sizeof(lengths)/sizeof(lengths[0]);i++){
        unsigned n=lengths[i];
        mvdm_host_host_test_captured_bytes=0;
        for(j=0;j<n;j++){
            if(j==n/2){
                mvdm_host_host_test_mpu(0xfa);
                mvdm_host_host_test_dsp_midi(0x91);mvdm_host_host_test_dsp_midi(61);
                mvdm_host_host_test_dsp_reset();
                mvdm_host_host_test_dsp_midi(100);
            }
            expected[j]=(BYTE)(!j ? 0xf0 : j==n-1 ? 0xf7 : j&127);
            mvdm_host_host_test_mpu(expected[j]);
        }
        if(mvdm_host_host_test_short_count!=i+1 || (mvdm_host_host_test_last_short&255)!=0xfa ||
           mvdm_host_host_test_captured_bytes!=n || memcmp(mvdm_host_host_test_captured,expected,n))return 155;
    }

    /* DSP reset preserves the pending fifth record. FF stops the old endpoint. */
    for(j=0;j<2;j++){
        mvdm_host_host_test_captured_bytes=0;
        mvdm_host_host_test_busy_headers=4;
        for(i=0;i<5;i++){
            mvdm_host_host_test_mpu(0xf0);mvdm_host_host_test_mpu((BYTE)i);mvdm_host_host_test_mpu(1);mvdm_host_host_test_mpu(0xf7);
        }
        if(mvdm_host_host_test_busy_headers || mvdm_host_host_test_captured_bytes!=16)return 160;
        if(!j)mvdm_host_host_test_dsp_reset();
        for(i=0;i<4;i++){
            if(!(mvdm_host_host_test_busy_midi[i]->dwFlags&MHDR_INQUEUE))return 161;
            mvdm_host_host_test_busy_midi[i]->dwFlags&=~MHDR_INQUEUE;
        }
        if(!j){
            SendMidiRequest();
            if(mvdm_host_host_test_captured_bytes!=20 || memcmp(mvdm_host_host_test_captured+16,"\xf0\x04\x01\xf7",4))return 162;
        }else{
            VsbByteOut(MPU401_COMMAND_PORT,MPU_RESET);
            VsbByteOut(MPU401_COMMAND_PORT,MPU_PASSTHROUGH_MODE);
            mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(60);mvdm_host_host_test_mpu(101);
            if(mvdm_host_host_test_captured_bytes!=16 || mvdm_host_host_test_last_short!=0x653c90)return 167;
        }
    }
    mvdm_host_host_test_dsp_midi(0x91);mvdm_host_host_test_dsp_midi(60);mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(61);
    DetachMidi();
    if(!InitializeMidi())return 163;
    mvdm_host_host_test_short_count=0;
    mvdm_host_host_test_mpu(64);mvdm_host_host_test_dsp_midi(64);
    if(mvdm_host_host_test_short_count)return 164;
    mvdm_host_host_test_mpu(0x90);mvdm_host_host_test_mpu(62);mvdm_host_host_test_mpu(100);
    if(mvdm_host_host_test_short_count!=1 || mvdm_host_host_test_last_short!=0x643e90)return 165;
    bDevicesActive=FALSE;
    return 0;
}
/* Use a two-slot ring to force wrap, backpressure and out-of-order returns. */
static MMRESULT WINAPI mvdm_host_host_test_accept_pcm(HWAVEOUT device, LPWAVEHDR header, UINT size)
{
    header->dwFlags=WHDR_INQUEUE;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_reject_pcm(HWAVEOUT device, LPWAVEHDR header, UINT size)
{
    return MMSYSERR_NOMEM;
}
static int mvdm_host_host_test_pcm_returns(void)
{
    sb_pcm_queue q;
    WAVEHDR headers[2]={0};
    SHORT data[2][3];
    BYTE samples[]={0,128,255};
    ULONG n;
    headers[0].lpData=(LPSTR)data[0];headers[1].lpData=(LPSTR)data[1];
    sb_pcm_reset(&q,headers,2);
    if(sb_pcm_write(&q,NULL,mvdm_host_host_test_reject_pcm,samples,3,65535,&n)!=MMSYSERR_NOMEM ||
       n || !sb_pcm_ready(&q,0))return 133;
    if(sb_pcm_write(&q,NULL,mvdm_host_host_test_accept_pcm,samples,3,65535,&n) || n!=3 ||
       data[0][0]!=-32768 || data[0][1] || data[0][2]!=32512)return 134;
    if(!sb_pcm_ready(&q,3) || sb_pcm_ready(&q,3))return 135;
    if(sb_pcm_write(&q,NULL,mvdm_host_host_test_accept_pcm,samples,1,0,&n) || n!=1 || data[1][0])return 136;
    headers[1].dwFlags=WHDR_DONE;
    sb_pcm_progress(&q);
    if(sb_pcm_write(&q,NULL,mvdm_host_host_test_accept_pcm,samples,2,0,&n) || n || sb_pcm_ready(&q,4))return 137;
    headers[0].dwFlags=WHDR_DONE;
    sb_pcm_progress(&q);
    if(!sb_pcm_ready(&q,0))return 138;
    if(sb_pcm_write(&q,NULL,mvdm_host_host_test_accept_pcm,samples,2,0,&n) || n!=2 ||
       headers[0].dwBufferLength!=4 || sb_pcm_ready(&q,1) || !sb_pcm_ready(&q,2))return 139;
    sb_pcm_reset(&q,headers,2);
    if(!sb_pcm_ready(&q,0))return 140;
    return 0;
}

int main(void)
{
    int pcm_result=mvdm_host_host_test_pcm_returns();
    if(pcm_result)return pcm_result;
    ntvdm_exe_session owner;unsigned pg,reverse,k,i,cases=0;
    const WORD starts[]={0x0ff8,0xfff8,7};
    OpenProc=mvdm_host_host_test_wave_open;
    PrepareHeaderProc=mvdm_host_host_test_wave_prepare;
    UnprepareHeaderProc=mvdm_host_host_test_wave_unprepare;
    WriteProc=mvdm_host_host_test_wave_write;
    ResetProc=mvdm_host_host_test_wave_reset;
    PauseProc=mvdm_host_host_test_wave_pause;
    RestartProc=mvdm_host_host_test_wave_restart;
    CloseProc=mvdm_host_host_test_wave_close;
    GetVolumeProc=mvdm_host_host_test_wave_volume;
    GetPositionProc=mvdm_host_host_test_wave_position;
    SetVolumeProc=mvdm_host_host_test_observe_wave_volume;
    ntvdm_exe_session_initialize(&owner,41);
    if(!ntvdm_exe_session_activate(&owner)||!ntvdm_exe_session_thread_bind(&owner))return 2;
    sas_init(0x200000);
    if(!ntvdm_exe_session_guest_memory_begin(&owner))return 2;
    c_cpu_init();SbDmaChannel=1;
    if(!PrepareWaveInitialization())return 2;
    pDmaAdp=&mvdm_host_host_test_dma;pDcp=&mvdm_host_host_test_dma.controller[0];Chan=1;mvdm_host_host_test_dma.pages.page[1]=8;
    bDevicesActive=TRUE;
    BasePort=0x220;
    {
        BYTE reset, major, minor;
        mvdm_host_host_test_dsp_reset();
        VsbByteIn(BasePort+READ_DATA,&reset);
        VsbByteOut(BasePort+WRITE_PORT,0xe1);
        VsbByteIn(BasePort+READ_DATA,&major);
        VsbByteIn(BasePort+READ_DATA,&minor);
        if(reset!=0xaa || major!=2 || minor!=1)return 171;
        VsbByteOut(BasePort+WRITE_PORT,0xf2);
        if(mvdm_host_host_test_delayed!=1 || mvdm_host_host_test_interrupts!=1)return 172;
    }
    for(i=0;i<2048;i++)sas_PW32(0x1000+i*4,0);
    sas_PW32(0x1000,0x2007);
    for(i=0;i<1024;i++)sas_PW32(0x2000+i*4,0x90007);
    for(i=0;i<4096;i++)sas_PW8(0x90000+i,0xee);
    {
        unsigned prior=mvdm_host_host_test_interrupts;
        for(i=0;i<37;i++)sas_PW8(0x84000+i,(BYTE)(i+1));
        MixerSetMasterVolume(14);
        MixerSetVoiceVolume(6);
        pDcp->current_count[1][1]=4;
        mvdm_host_host_test_fail_write=1;
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x14);DspWrite(0xff);DspWrite(3);
        if(mvdm_host_host_test_fail_write || mvdm_host_host_test_written!=512 || mvdm_host_host_test_pending!=1 || mvdm_host_host_test_interrupts!=prior)return 87;
        mvdm_host_host_test_complete();
        if(mvdm_host_host_test_written!=512 || mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 88;
        StopDspTransfer(TRUE);
        mvdm_host_host_test_start(0x4000,0);
        DspWrite(0xd0);
        host_sigio_event();
        if(!mvdm_host_host_test_paused || mvdm_host_host_test_written!=37 || !mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 94;
        DspWrite(0xd4);
        host_sigio_event();
        if(mvdm_host_host_test_paused || mvdm_host_host_test_written!=37 || !mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 25;
        for(i=0;i<37;i++)if(mvdm_host_host_test_output[i]!=mvdm_host_host_test_scaled((BYTE)(i+1)))return 26;
        mvdm_host_host_test_complete();
        if(mvdm_host_host_test_interrupts!=prior+1 || mvdm_host_host_test_pending)return 28;
        mvdm_host_host_test_start(0x4000,0);
        ResetDSP();
        host_sigio_event();
        if(!mvdm_host_host_test_opened || mvdm_host_host_test_written || mvdm_host_host_test_pending || bWriteBurstStarted || mvdm_host_host_test_interrupts!=prior+1)return 96;
    }
    /* A 16-bit terminal count of FFFFh on the DSP means 65536 samples. */
    for(i=0;i<65536;i++)sas_PW8(0x80000+i,(BYTE)(i^(i>>8)));
    pDcp->current_address[1][0]=0xfe;pDcp->current_address[1][1]=0xff;
    pDcp->current_count[1][0]=0xfe;pDcp->current_count[1][1]=0xff;
    pDcp->mode[1].all=0;
    DspWrite(0x40);DspWrite(0xa6);
    DspWrite(0x14);DspWrite(0xff);DspWrite(0xff);
    if(mvdm_host_host_test_pending!=24 || mvdm_host_host_test_written!=24*512)return 113;
    sas_PW8(0x84000,0x77);
    while(mvdm_host_host_test_written<65536 && mvdm_host_host_test_pending)mvdm_host_host_test_complete();
    if(mvdm_host_host_test_written!=65536 || !mvdm_host_host_test_pending || mvdm_host_host_test_overflow)return 71;
    for(i=0;i<65536;i++) {
        WORD offset=(WORD)(0xfffe+i);
        if(mvdm_host_host_test_output[i]!=mvdm_host_host_test_scaled((BYTE)(offset^(offset>>8))))return 72;
    }
    mvdm_host_host_test_complete();
    for(pg=0;pg<2;pg++) {
        c_setPG(0);c_setCR3(0x1000);if(pg){c_setPE(1);c_setPG(1);}
        for(reverse=0;reverse<2;reverse++)for(k=0;k<3;k++) {
            WORD address=starts[k];unsigned prior=mvdm_host_host_test_interrupts;
            for(i=0;i<37;i++){sas_PW8(0x80000|address,(BYTE)(i+1));address=(WORD)(address+(reverse?-1:1));}
            memset(mvdm_host_host_test_output,0xcc,sizeof(mvdm_host_host_test_output));mvdm_host_host_test_start(starts[k],reverse);
            if(pg && *c_GetLinAdd(0x80000|starts[k])!=0xee)return 3;
            if(mvdm_host_host_test_written!=37 || mvdm_host_host_test_output[37]!=(SHORT)0xcccc || !mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 4;
            for(i=0;i<37;i++)if(mvdm_host_host_test_output[i]!=mvdm_host_host_test_scaled((BYTE)(i+1)))return 5;
            mvdm_host_host_test_complete();
            if(mvdm_host_host_test_interrupts!=prior+1 || mvdm_host_host_test_pending || SbAnswerDMAPosition || bWriteBurstStarted)return 6;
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
        unsigned prior=mvdm_host_host_test_interrupts;
        StopDspTransfer(TRUE);
        mvdm_host_host_test_fail_prepare=1;
        mvdm_host_host_test_start(0x4000,0);
        if(mvdm_host_host_test_fail_prepare || mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 25;
        StopDspTransfer(TRUE);
        if(mvdm_host_host_test_overflow || mvdm_host_host_test_opened || mvdm_host_host_test_eoi)return 26;
    }
    mvdm_host_host_test_start(0x4000,0);StopDspTransfer(TRUE);
    if(mvdm_host_host_test_pending || mvdm_host_host_test_opened || mvdm_host_host_test_eoi)return 9;
    DspWrite(0xd3);
    mvdm_host_host_test_start(0x4000,0);
    if (DspVoiceGain() || mvdm_host_host_test_output[0]!=0) return 40;
    DspWrite(0xd1);
    mvdm_host_host_test_complete();
    mvdm_host_host_test_start(0x4000,0);mvdm_host_host_test_complete();
    {
        unsigned prior=mvdm_host_host_test_interrupts;
        mvdm_host_host_test_start(0x4000,0);DspWrite(0xd0);mvdm_host_host_test_complete();
        if(mvdm_host_host_test_interrupts!=prior || mvdm_host_host_test_pending)return 13;
        DspWrite(0xd4);host_sigio_event();
        if(mvdm_host_host_test_interrupts!=prior+1)return 14;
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
        if(mvdm_host_host_test_volume_writes)return 86;
        /* Exercise the real mixer and WinMM gain path with separate device sinks. */
        MidiOpenProc=mvdm_host_host_test_open_midi;
        MidiPrepareHeaderProc=MidiUnprepareHeaderProc=mvdm_host_host_test_midi_header;
        MidiCloseProc=mvdm_host_host_test_midi_close;
        MidiResetProc=mvdm_host_host_test_midi_reset;
        HFM=(HMIDIOUT)&mvdm_host_host_test_fm_volume;
        GetMidiVolumeProc=mvdm_host_host_test_read_midi_volume;
        SetMidiVolumeProc=mvdm_host_host_test_write_midi_volume;
        mvdm_host_host_test_midi_volume=0x34563456;
        if(!InitializeMidi() || mvdm_host_host_test_midi_writes)return 103;
        CloseMidiDevice();
        if(!OpenMidiDevice(0) || mvdm_host_host_test_midi_volume!=0x34563456)return 108;
        mvdm_host_host_test_midi_writes=0;
        MixerSetMidiVolume(0);
        if(mvdm_host_host_test_midi_volume || mvdm_host_host_test_fm_volume || !mvdm_host_host_test_midi_writes || !mvdm_host_host_test_fm_writes)return 88;
        for(master=0;master<8;++master){
            unsigned fm;
            for(fm=0;fm<8;++fm){
                DWORD mono=master_gain[master]*master_gain[fm]/65535u;
                unsigned prior=mvdm_host_host_test_midi_writes;
                MixerAddrWrite(0x06);MixerDataWrite((BYTE)(fm<<1));
                MixerSetMasterVolume((BYTE)(master<<1));
                if(mvdm_host_host_test_midi_volume!=mono*0x10001u || mvdm_host_host_test_fm_volume!=mvdm_host_host_test_midi_volume)return 89;
                if(mvdm_host_host_test_midi_writes!=prior+2 || mvdm_host_host_test_fm_writes!=mvdm_host_host_test_midi_writes)return 90;
                MixerSetVoiceVolume(6);
                if(mvdm_host_host_test_midi_writes!=prior+2 || mvdm_host_host_test_fm_writes!=mvdm_host_host_test_midi_writes)return 91;
            }
        }
        MixerSetMasterVolume(0);
        if(mvdm_host_host_test_midi_volume || mvdm_host_host_test_fm_volume || DspVoiceGain())return 92;
        CloseMidiDevice();
        if(mvdm_host_host_test_midi_volume!=0x34563456)return 104;
        {
            unsigned fm_before=mvdm_host_host_test_fm_writes;
            if(!OpenMidiDevice(0) || mvdm_host_host_test_midi_volume || mvdm_host_host_test_fm_writes!=fm_before)return 105;
            CloseMidiDevice();
            mvdm_host_host_test_midi_volume=0x43214321;
            MixerSetMasterVolume(14);
            MixerSetMidiVolume(8);
            if(!OpenMidiDevice(0) || mvdm_host_host_test_midi_volume!=mvdm_host_host_test_fm_volume || !mvdm_host_host_test_midi_volume)return 106;
        }
        DetachMidi();
        if(mvdm_host_host_test_midi_volume!=0x43214321)return 107;
        HFM=NULL;
        if(!InitializeMidi())return 113;
        {
            int rc=mvdm_host_host_test_check_midi_reset();
            if(rc)return rc;
            rc=mvdm_host_host_test_check_midi_isolation();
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
            unsigned prior=mvdm_host_host_test_interrupts;
            mvdm_host_host_test_start(0x4000,0);
            if(!mvdm_host_host_test_pending || !mvdm_host_host_test_expected_rate)return 31;
            PreviousWaveOutPos=1;
            mvdm_host_host_test_hold=1;
            DspWrite(0x40);DspWrite(0xc0);
            mvdm_host_host_test_complete();
            if(!mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior)return 32;
            mvdm_host_host_test_hold=0;
            mvdm_host_host_test_complete();
            if(mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior+1)return 33;
            if(!k) {
                unsigned original=mvdm_host_host_test_expected_rate;
                pDcp->current_count[1][0]=36;pDcp->current_count[1][1]=0;
                DspWrite(0x14);DspWrite(36);DspWrite(0);
                if(!mvdm_host_host_test_pending || original==mvdm_host_host_test_expected_rate)return 37;
                mvdm_host_host_test_complete();
            }
            mvdm_host_host_test_fail_close=k%3;
            if(k<3) {
                bExitDMAThread=TRUE;
                ResetDSP();
            } else StopDspTransfer(TRUE);
            if(mvdm_host_host_test_fail_close || mvdm_host_host_test_pending || mvdm_host_host_test_opened!=(k%3!=0))return 34;
            if(k%3) {
                mvdm_host_host_test_start(0x4000,0);
                if(mvdm_host_host_test_pending)return 35;
                if(mvdm_host_host_test_opened!=(k%3!=0))return 86;
                StopDspTransfer(TRUE);
            }
            mvdm_host_host_test_start(0x4000,0);
            if(!mvdm_host_host_test_opened || !mvdm_host_host_test_pending || mvdm_host_host_test_overflow)return 36;
            mvdm_host_host_test_complete();
        }
    }
    /* Three unequal headers per DMA block. The first IRQ must allow
       refill before any callback. EOI cannot rearm without a return. */
    {
        unsigned prior=mvdm_host_host_test_interrupts;
        StopDspTransfer(TRUE);
        MixerSetMasterVolume(14);MixerSetVoiceVolume(6);
        pDcp->current_count[1][0]=0xff;pDcp->current_count[1][1]=0x3f;
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
        pDcp->mode[1].all=0;
        sas_PW8(0x84000,129);
        DspWrite(0x40);DspWrite(0xd3);
        DspWrite(0x48);DspWrite(0x5f);DspWrite(5);DspWrite(0x1c);
        if(!mvdm_host_host_test_eoi || mvdm_host_host_test_pending!=3 || mvdm_host_host_test_written!=1376 || mvdm_host_host_test_interrupts!=prior+1)return 115;
        if(mvdm_host_host_test_output[0]<=0 || mvdm_host_host_test_output[0]>=256 || mvdm_host_host_test_output[0]!=mvdm_host_host_test_scaled(129))return 116;
        mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
        if(mvdm_host_host_test_pending!=6 || mvdm_host_host_test_written!=2752 || mvdm_host_host_test_interrupts!=prior+1)return 117;
        host_sigio_event();
        if(mvdm_host_host_test_interrupts!=prior+1)return 118;
        mvdm_host_host_test_release_header();host_sigio_event();host_sigio_event();
        if(mvdm_host_host_test_interrupts!=prior+2 || mvdm_host_host_test_pending!=5)return 119;
        mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);host_sigio_event();
        if(mvdm_host_host_test_pending!=8 || mvdm_host_host_test_written!=4128 || mvdm_host_host_test_interrupts!=prior+2)return 120;
        mvdm_host_host_test_release_header();host_sigio_event();
        if(mvdm_host_host_test_interrupts!=prior+3 || mvdm_host_host_test_pending!=7)return 121;
        DspWrite(0xda);mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
        if(!mvdm_host_host_test_eoi || mvdm_host_host_test_written!=5504 || mvdm_host_host_test_interrupts!=prior+3)return 122;
        mvdm_host_host_test_complete();
        if(mvdm_host_host_test_eoi || mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior+4)return 123;

        /* One 3072-frame block at 11 kHz exceeds the time budget. */
        StopDspTransfer(TRUE);
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x48);DspWrite(0xff);DspWrite(11);DspWrite(0x1c);
        if(mvdm_host_host_test_pending!=6 || mvdm_host_host_test_interrupts!=prior+4)return 124;
        mvdm_host_host_test_release_header();host_sigio_event();
        if(mvdm_host_host_test_pending!=5 || mvdm_host_host_test_interrupts!=prior+5)return 125;

        /* Halt DMA after EOI. Already submitted audio must keep playing,
           but the returns cannot signal another IRQ until continue. */
        mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
        if(mvdm_host_host_test_pending!=11 || mvdm_host_host_test_interrupts!=prior+5)return 126;
        DspWrite(0xd0);
        if(mvdm_host_host_test_paused || mvdm_host_host_test_pending!=11)return 127;
        mvdm_host_host_test_complete();
        if(mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior+5)return 128;
        DspWrite(0xd4);host_sigio_event();
        if(mvdm_host_host_test_interrupts!=prior+6 || mvdm_host_host_test_pending)return 129;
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
    if(!mvdm_host_host_test_eoi || mvdm_host_host_test_pending!=2 || mvdm_host_host_test_written!=37 || !bWriteBurstStarted)return 55;
    sas_PW8(0x84007,0x4e);
    mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
    host_sigio_event();
    if(mvdm_host_host_test_pending!=2 || mvdm_host_host_test_written!=37 || mvdm_host_host_test_output[7]!=mvdm_host_host_test_scaled(0x91))return 56;
    host_sigio_event();
    if(!mvdm_host_host_test_pending || mvdm_host_host_test_overflow || mvdm_host_host_test_written!=37 || !mvdm_host_host_test_eoi)return 97;
    DspWrite(0x1c);
    if(!mvdm_host_host_test_eoi || !mvdm_host_host_test_pending)return 41;
    DspWrite(0x1c);
    if(!mvdm_host_host_test_eoi || !mvdm_host_host_test_pending)return 42;
    {
        unsigned before=mvdm_host_host_test_written;
        mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
        if(!mvdm_host_host_test_pending || mvdm_host_host_test_written!=before)return 54;
    }
    mvdm_host_host_test_complete();
    /* A callback registered before a BLASTER IRQ change belongs to the old line. */
    SbInterrupt=(USHORT)(mvdm_host_host_test_eoi_irq+1);
    mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
    SbInterrupt=(USHORT)mvdm_host_host_test_eoi_irq;
    if(mvdm_host_host_test_pending)return 78;
    mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,-1);
    if(mvdm_host_host_test_pending)return 43;
    mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
    if(!mvdm_host_host_test_pending)return 44;
    mvdm_host_host_test_complete();
    DspWrite(0xda);
    mvdm_host_host_test_eoi(mvdm_host_host_test_eoi_irq,1);
    if(!mvdm_host_host_test_eoi || !mvdm_host_host_test_pending)return 45;
    /* The final auto block remains an auto completion after mode exit. */
    PreviousWaveOutPos=1;
    mvdm_host_host_test_release_header();host_sigio_event();
    if(!mvdm_host_host_test_pending || !mvdm_host_host_test_eoi)return 49;
    mvdm_host_host_test_complete();
    if(mvdm_host_host_test_pending || mvdm_host_host_test_eoi)return 114;
    DspWrite(0x1c);
    if(!mvdm_host_host_test_eoi || !mvdm_host_host_test_pending)return 46;
    mvdm_host_host_test_start(0x4000,0);
    if(mvdm_host_host_test_eoi || !mvdm_host_host_test_pending)return 47;
    mvdm_host_host_test_complete();
    mvdm_host_host_test_eoi=mvdm_host_host_test_other_eoi;
    DspWrite(0x1c);
    if(mvdm_host_host_test_eoi!=mvdm_host_host_test_other_eoi || mvdm_host_host_test_pending || mvdm_host_host_test_opened)return 48;
    mvdm_host_host_test_eoi=NULL;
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
                if(!mvdm_host_host_test_pending)return 57;
                SbGetDMAPosition();
                if(memcmp(pDcp->current_address[1],&step,2))return 58;
                SbGetDMAPosition();
                step=(WORD)(address+direction*(int)(count>>3));
                if(memcmp(pDcp->current_address[1],&step,2))return 59;
                mvdm_host_host_test_complete();
            }
            if(mvdm_host_host_test_pending || memcmp(pDcp->current_address[1],&expected,2))return 60+k;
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
            if(!mvdm_host_host_test_pending || DspNumberDmaQueries || DspVirtualInc!=cases[i].step)return 130;
            if(DspVirtualIncx!=cases[i].step)return 131;
            if(frames==4096) {
                for(k=0;k<frames/cases[i].step;++k)SbGetDMAPosition();
                if(DspVirtualInc!=2 || DspVirtualIncx!=cases[i].step)return 132;
            }
            mvdm_host_host_test_complete();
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
        if(mvdm_host_host_test_pending || SbAnswerDMAPosition || bWriteBurstStarted)return 79+i;
    }
    pDcp->mask=0;
    /* Command mode, not MIDI data: distinguish single and auto high speed. */
    for(i=0;i<2;i++) {
        unsigned prior=mvdm_host_host_test_interrupts;
        StopDspTransfer(TRUE);
        pDcp->current_address[1][0]=0;pDcp->current_address[1][1]=0x40;
        pDcp->current_count[1][0]=73;pDcp->current_count[1][1]=0;
        pDcp->mode[1].all=0;
        DspWrite(0x40);DspWrite(0xa6);
        DspWrite(0x48);DspWrite(36);DspWrite(0);
        DspWrite(i?0x90:0x91);
        if(!mvdm_host_host_test_pending || mvdm_host_host_test_written!=37 || !!mvdm_host_host_test_eoi!=i)return 73+i;
        mvdm_host_host_test_complete();
        if(mvdm_host_host_test_pending || mvdm_host_host_test_interrupts!=prior+1 || mvdm_host_host_test_overflow)return 75+i;
        ResetDSP();
        if(mvdm_host_host_test_eoi || mvdm_host_host_test_pending)return 77;
    }
    /* UART commands ignore further bytes until reset. Poll consumes one. */
    for(i=0x33;i<=0x39;i++) {
        unsigned before=mvdm_host_host_test_midi_bytes;
        DspWrite((BYTE)i);
        if(i==0x38) {
            DspWrite(0x91);
            if(mvdm_host_host_test_midi_bytes!=before+1 || mvdm_host_host_test_midi_data!=0x91)return 27;
        }
        DspWrite(0x38);DspWrite(0x90);
        if(i>=0x34 && i<=0x37) {
            if(mvdm_host_host_test_midi_bytes!=before)return 10;
        } else if(mvdm_host_host_test_midi_bytes!=before+1+(i==0x38) || mvdm_host_host_test_midi_data!=0x90)return 11;
        if(i>=0x34 && i<=0x37) {
            unsigned data;
            for(data=0;data<256;data++)DspWrite((BYTE)data);
            if(mvdm_host_host_test_midi_bytes!=before || mvdm_host_host_test_pending || mvdm_host_host_test_overflow)return 26;
        }
        ResetDSP();
        before=mvdm_host_host_test_midi_bytes;
        DspWrite(0x38);DspWrite(0x92);
        if(mvdm_host_host_test_midi_bytes!=before+1 || mvdm_host_host_test_midi_data!=0x92)return 25;
    }
    for(i=0;i<2;i++) {
        mvdm_host_host_test_start(0x4000,0);
        if (!mvdm_host_host_test_opened || !mvdm_host_host_test_pending) return 83;
        bExitDMAThread=TRUE;
        ResetDSP();
        if (bExitDMAThread || mvdm_host_host_test_opened || mvdm_host_host_test_pending || mvdm_host_host_test_eoi) return 84;
    }
    mvdm_host_host_test_start(0x4000,0);
    if (!mvdm_host_host_test_opened || !mvdm_host_host_test_pending) return 85;
    CleanUpWave();DeleteCriticalSection(&DspLock);
    if(mvdm_host_host_test_opened || mvdm_host_host_test_pending || mvdm_host_host_test_eoi || mvdm_host_host_test_overflow || mvdm_host_host_test_opens!=mvdm_host_host_test_closes)return 12;
    ntvdm_exe_session_guest_memory_end(&owner);
    fprintf(stderr,"PASS %u real DSP/CCPU transfers; SIGIO backpressure, physical paging, decrement/wrap, WinMM ring refill, deferred completion, cancellation/reopen, MIDI parser, cleanup\n",cases);
    return 0;
}
