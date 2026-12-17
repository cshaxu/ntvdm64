/* Exercise the original MIDI byte assembler; only the WinMM output is observed. */
#include "mvdm-host/softpc.new/host/src/nt_sbmid.c"
#include <stdio.h>

static DWORD captured[32];
static unsigned captured_count;
static MMRESULT WINAPI capture_short(HMIDIOUT device, DWORD message)
{
    (void)device;
    if(captured_count<32) captured[captured_count++]=message & 0x00ffffff;
    return MMSYSERR_NOERROR;
}
static MMRESULT WINAPI reset_device(HMIDIOUT device)
{ (void)device; return MMSYSERR_NOERROR; }
static DWORD sysex;
static MMRESULT WINAPI capture_long(HMIDIOUT device,LPMIDIHDR header,UINT size)
{
    (void)device; (void)size;
    if(header->dwBytesRecorded==4) memcpy(&sysex,header->lpData,4);
    return MMSYSERR_NOERROR;
}
MIDISHORTMSGPROC MidiShortMsgProc=capture_short;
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

static DWORD volume;
static unsigned writes;
static MMRESULT read_result, write_result;
static MMRESULT WINAPI read_volume(HMIDIOUT device, LPDWORD value)
{
    (void)device;
    if(!read_result)*value=volume;
    return read_result;
}
static MMRESULT WINAPI write_volume(HMIDIOUT device, DWORD value)
{
    (void)device;
    ++writes;
    if(!write_result)volume=value;
    return write_result;
}
static MMRESULT WINAPI unprepare(HMIDIOUT device, LPMIDIHDR header, UINT size)
{ (void)device; (void)header; (void)size; return 0; }
static MMRESULT WINAPI close_device(HMIDIOUT device)
{ (void)device; return 0; }

int main(void)
{
    MidiBuffer=VirtualAlloc(NULL,MIDI_BUFFER_SIZE,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!MidiBuffer) return 2;
    HMidiOut=(HMIDIOUT)(ULONG_PTR)1;
    Alignment=sizeof(CMDHDR)+4-1;
    BufferMidi(0x90);
    BufferMidi(71);
    if(captured_count) return 3;
    BufferMidi(100);
    printf("complete note-on: count=%u message=%06lx\n",captured_count,captured[0]);
    if(captured_count!=1 || captured[0]!=0x644790) return 4;
    BufferMidi(0x80);
    BufferMidi(71);
    if(captured_count!=1) return 5;
    BufferMidi(0);
    if(captured_count!=2 || captured[1]!=0x004780) return 6;
    BufferMidi(0xc0);
    if(captured_count!=2) return 7;
    BufferMidi(80);
    if(captured_count!=3 || (captured[2]&0xffff)!=0x50c0) return 8;
    BufferMidi(0xf8);
    if(captured_count!=4 || (captured[3]&0xff)!=0xf8) return 9;
    /* The completed endpoint wraps to zero, while the final record remains
     * at the end of the existing ring. It must be emitted exactly once. */
    NextData=NextCopyPosition=LastCommand=MIDI_BUFFER_SIZE-8;
    BufferMidi(0x90); BufferMidi(83); BufferMidi(100);
    if(captured_count!=5 || captured[4]!=0x645390 || NextCopyPosition!=0) return 10;
    BufferMidi(0x80); BufferMidi(83); BufferMidi(0);
    if(captured_count!=6 || captured[5]!=0x005380) return 11;
    {
        static MIDIHDR headers[MESSAGE_HEADERS];
        static char payload[MESSAGE_CHUNK_SIZE];
        unsigned i;
        for(i=0;i<MESSAGE_HEADERS;i++) MidiHdrs[i]=&headers[i];
        headers[0].lpData=payload;
        MidiResetProc=reset_device;
        MidiLongMsgProc=capture_long;
        BufferMidi(0x90); BufferMidi(60);
        ResetMidiDevice();
        BufferMidi(127);
        if(captured_count!=6) return 20;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xc0); BufferMidi(1);
        if(captured_count!=7 || (captured[6]&0xffff)!=0x01c0) return 21;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xf8);
        if(captured_count!=8 || (captured[7]&0xff)!=0xf8) return 22;
        BufferMidi(127);
        if(captured_count!=9 || captured[8]!=0x7f3c90) return 23;
        BufferMidi(61); BufferMidi(100);
        if(captured_count!=10 || (captured[9]&0xffff)!=0x643d) return 24;
        BufferMidi(0xf0); BufferMidi(1); BufferMidi(0xfa);
        BufferMidi(2); BufferMidi(0xf7);
        if(captured_count!=11 || (captured[10]&0xff)!=0xfa || sysex!=0xf70201f0) return 25;
        BufferMidi(0x90); BufferMidi(60); BufferMidi(0xf2);
        BufferMidi(2); BufferMidi(3);
        if(captured_count!=12 || captured[11]!=0x0302f2) return 26;
        NextData=NextCopyPosition=LastCommand=MIDI_BUFFER_SIZE-8;
        BufferMidi(0xf0); BufferMidi(1); BufferMidi(2); BufferMidi(3);
        BufferMidi(0xf8); BufferMidi(0xf7);
        if(captured_count!=13 || (captured[12]&0xff)!=0xf8 ||
           headers[0].dwBytesRecorded!=5 || memcmp(payload,"\xf0\x01\x02\x03\xf7",5)) return 27;
    }
    GetMidiVolumeProc=read_volume;
    SetMidiVolumeProc=write_volume;
    MidiUnprepareHeaderProc=unprepare;
    MidiCloseProc=close_device;
    PreviousMidiVol=OriginalMidiVol=volume=0x34563456;
    SetMidiOutVolume(0);
    if(writes!=1 || volume || PreviousMidiVol)return 12;
    volume=0x12341234;
    SetMidiOutVolume(0x55555555);
    if(OriginalMidiVol!=0x12341234 || volume!=PreviousMidiVol)return 13;
    write_result=MMSYSERR_ERROR;
    SetMidiOutVolume(0);
    if(PreviousMidiVol!=volume)return 14;
    write_result=0;
    read_result=MMSYSERR_ERROR;
    SetMidiOutVolume(0);
    if(writes!=3)return 15;
    read_result=0;
    CloseMidiDevice();
    if(volume!=0x12341234 || writes!=4 || HMidiOut)return 16;
    HMidiOut=(HMIDIOUT)(ULONG_PTR)1;
    SetMidiOutVolume(0);
    volume=0x98769876;
    CloseMidiDevice();
    if(volume!=0x98769876 || writes!=5)return 17;
    VirtualFree(MidiBuffer,0,MEM_RELEASE);
    puts("PASS complete MIDI messages are forwarded without a later command");
    return 0;
}
