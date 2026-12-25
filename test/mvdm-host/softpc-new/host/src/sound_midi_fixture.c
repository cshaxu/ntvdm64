/* Exercise the original MIDI byte assembler; only the WinMM output is observed. */
#include "mvdm-host/softpc.new/host/src/nt_sbmid.c"
#include <stdio.h>

static DWORD mvdm_host_host_test_captured[32];
static unsigned mvdm_host_host_test_captured_count;
static MMRESULT WINAPI mvdm_host_host_test_capture_short(HMIDIOUT device, DWORD message)
{
    (void)device;
    if(mvdm_host_host_test_captured_count<32) mvdm_host_host_test_captured[mvdm_host_host_test_captured_count++]=message & 0x00ffffff;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI mvdm_host_host_test_reset_device(HMIDIOUT device)
{ (void)device; return MMSYSERR_NOERROR; }
static DWORD mvdm_host_host_test_sysex;
static MMRESULT WINAPI mvdm_host_host_test_capture_long(HMIDIOUT device,LPMIDIHDR header,UINT size)
{
    (void)device; (void)size;
    if(header->dwBytesRecorded==4) memcpy(&mvdm_host_host_test_sysex,header->lpData,4);
    return MMSYSERR_NOERROR;
}
MIDISHORTMSGPROC MidiShortMsgProc=mvdm_host_host_test_capture_short;
MIDILONGMSGPROC MidiLongMsgProc;
SETMIDIVOLUMEPROC SetMidiVolumeProc;
GETMIDIVOLUMEPROC GetMidiVolumeProc;
MIDIOPENPROC MidiOpenProc;
MIDIRESETPROC MidiResetProc;
MIDICLOSEPROC MidiCloseProc;
MIDIPREPAREHEADERPROC MidiPrepareHeaderProc;
MIDIUNPREPAREHEADERPROC MidiUnprepareHeaderProc;
IU16 MixerGetMidiGain(void) { return 0; }
VOID DbgOut(char *format, ...) { (void)format; }

static DWORD mvdm_host_host_test_volume;
static unsigned mvdm_host_host_test_writes;
static MMRESULT mvdm_host_host_test_read_result, mvdm_host_host_test_write_result;
static MMRESULT WINAPI mvdm_host_host_test_read_volume(HMIDIOUT device, LPDWORD value)
{
    (void)device;
    if(!mvdm_host_host_test_read_result)*value=mvdm_host_host_test_volume;
    return mvdm_host_host_test_read_result;
}
static MMRESULT WINAPI mvdm_host_host_test_write_volume(HMIDIOUT device, DWORD value)
{
    (void)device;
    ++mvdm_host_host_test_writes;
    if(!mvdm_host_host_test_write_result)mvdm_host_host_test_volume=value;
    return mvdm_host_host_test_write_result;
}
static MMRESULT WINAPI mvdm_host_host_test_unprepare(HMIDIOUT device, LPMIDIHDR header, UINT size)
{ (void)device; (void)header; (void)size; return 0; }
static MMRESULT WINAPI mvdm_host_host_test_close_device(HMIDIOUT device)
{ (void)device; return 0; }

int main(void)
{
    MidiBuffer=VirtualAlloc(NULL,MIDI_BUFFER_SIZE,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!MidiBuffer) return 2;
    HMidiOut=(HMIDIOUT)(ULONG_PTR)1;
    Alignment=sizeof(CMDHDR)+4-1;
    BufferMidi(0x90);
    BufferMidi(71);
    if(mvdm_host_host_test_captured_count) return 3;
    BufferMidi(100);
    printf("complete note-on: count=%u message=%06lx\n",mvdm_host_host_test_captured_count,mvdm_host_host_test_captured[0]);
    if(mvdm_host_host_test_captured_count!=1 || mvdm_host_host_test_captured[0]!=0x644790) return 4;
    BufferMidi(0x80);
    BufferMidi(71);
    if(mvdm_host_host_test_captured_count!=1) return 5;
    BufferMidi(0);
    if(mvdm_host_host_test_captured_count!=2 || mvdm_host_host_test_captured[1]!=0x004780) return 6;
    BufferMidi(0xc0);
    if(mvdm_host_host_test_captured_count!=2) return 7;
    BufferMidi(80);
    if(mvdm_host_host_test_captured_count!=3 || (mvdm_host_host_test_captured[2]&0xffff)!=0x50c0) return 8;
    BufferMidi(0xf8);
    if(mvdm_host_host_test_captured_count!=4 || (mvdm_host_host_test_captured[3]&0xff)!=0xf8) return 9;
    /* The completed endpoint wraps to zero, while the final record remains
     * at the end of the existing ring. It must be emitted exactly once. */
    NextData=NextCopyPosition=LastCommand=MIDI_BUFFER_SIZE-8;
    BufferMidi(0x90); BufferMidi(83); BufferMidi(100);
    if(mvdm_host_host_test_captured_count!=5 || mvdm_host_host_test_captured[4]!=0x645390 || NextCopyPosition!=0) return 10;
    BufferMidi(0x80); BufferMidi(83); BufferMidi(0);
    if(mvdm_host_host_test_captured_count!=6 || mvdm_host_host_test_captured[5]!=0x005380) return 11;
    {
        static MIDIHDR headers[MESSAGE_HEADERS];
        static char payload[MESSAGE_CHUNK_SIZE];
        unsigned i;
        for(i=0;i<MESSAGE_HEADERS;i++) MidiHdrs[i]=&headers[i];
        headers[0].lpData=payload;
        MidiResetProc=mvdm_host_host_test_reset_device;
        MidiLongMsgProc=mvdm_host_host_test_capture_long;
        BufferMidi(0x90); BufferMidi(60);
        ResetMidiDevice();
        BufferMidi(127);
        if(mvdm_host_host_test_captured_count!=6) return 20;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xc0); BufferMidi(1);
        if(mvdm_host_host_test_captured_count!=7 || (mvdm_host_host_test_captured[6]&0xffff)!=0x01c0) return 21;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xf8);
        if(mvdm_host_host_test_captured_count!=8 || (mvdm_host_host_test_captured[7]&0xff)!=0xf8) return 22;
        BufferMidi(127);
        if(mvdm_host_host_test_captured_count!=9 || mvdm_host_host_test_captured[8]!=0x7f3c90) return 23;
        BufferMidi(61); BufferMidi(100);
        if(mvdm_host_host_test_captured_count!=10 || (mvdm_host_host_test_captured[9]&0xffff)!=0x643d) return 24;
        BufferMidi(0xf0); BufferMidi(1); BufferMidi(0xfa);
        BufferMidi(2); BufferMidi(0xf7);
        if(mvdm_host_host_test_captured_count!=11 || (mvdm_host_host_test_captured[10]&0xff)!=0xfa || mvdm_host_host_test_sysex!=0xf70201f0) return 25;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xf2);
        BufferMidi(2); BufferMidi(3);
        if(mvdm_host_host_test_captured_count!=12 || mvdm_host_host_test_captured[11]!=0x0302f2) return 26;
        NextData=NextCopyPosition=LastCommand=MIDI_BUFFER_SIZE-8;
        BufferMidi(0xf0); BufferMidi(1); BufferMidi(2); BufferMidi(3);
        BufferMidi(0xf8); BufferMidi(0xf7);
        if(mvdm_host_host_test_captured_count!=13 || (mvdm_host_host_test_captured[12]&0xff)!=0xf8 ||
           headers[0].dwBytesRecorded!=5 || memcmp(payload,"\xf0\x01\x02\x03\xf7",5)) return 27;
    }
    GetMidiVolumeProc=mvdm_host_host_test_read_volume;
    SetMidiVolumeProc=mvdm_host_host_test_write_volume;
    MidiUnprepareHeaderProc=mvdm_host_host_test_unprepare;
    MidiCloseProc=mvdm_host_host_test_close_device;
    PreviousMidiVol=OriginalMidiVol=mvdm_host_host_test_volume=0x34563456;
    SetMidiOutVolume(0);
    if(mvdm_host_host_test_writes!=1 || mvdm_host_host_test_volume || PreviousMidiVol)return 12;
    mvdm_host_host_test_volume=0x12341234;
    SetMidiOutVolume(0x55555555);
    if(OriginalMidiVol!=0x12341234 || mvdm_host_host_test_volume!=PreviousMidiVol)return 13;
    mvdm_host_host_test_write_result=MMSYSERR_ERROR;
    SetMidiOutVolume(0);
    if(PreviousMidiVol!=mvdm_host_host_test_volume)return 14;
    mvdm_host_host_test_write_result=0;
    mvdm_host_host_test_read_result=MMSYSERR_ERROR;
    SetMidiOutVolume(0);
    if(mvdm_host_host_test_writes!=3)return 15;
    mvdm_host_host_test_read_result=0;
    CloseMidiDevice();
    if(mvdm_host_host_test_volume!=0x12341234 || mvdm_host_host_test_writes!=4 || HMidiOut)return 16;
    HMidiOut=(HMIDIOUT)(ULONG_PTR)1;
    SetMidiOutVolume(0);
    mvdm_host_host_test_volume=0x98769876;
    CloseMidiDevice();
    if(mvdm_host_host_test_volume!=0x98769876 || mvdm_host_host_test_writes!=5)return 17;
    VirtualFree(MidiBuffer,0,MEM_RELEASE);
    puts("PASS complete MIDI messages are forwarded without a later command");
    return 0;
}
