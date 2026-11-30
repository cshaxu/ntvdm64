/* Exercise the original MIDI byte assembler; only the WinMM output is observed. */
#include "../../src/mvdm-host/softpc.new/host/src/nt_sbmid.c"
#include <stdio.h>

static DWORD captured[32];
static unsigned captured_count;
static MMRESULT WINAPI capture_short(HMIDIOUT device, DWORD message)
{
    (void)device;
    if(captured_count<32) captured[captured_count++]=message & 0x00ffffff;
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
VOID DbgOut(char *format, ...) { (void)format; }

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
    VirtualFree(MidiBuffer,0,MEM_RELEASE);
    puts("PASS complete MIDI messages are forwarded without a later command");
    return 0;
}
