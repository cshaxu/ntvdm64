/* Extracted original return algorithms with controlled BIOS memory, history
 * and Console prepend. Scan/character translation is a fixture dependency;
 * real guest integration remains a separate gate. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned short word;
#define VOID void
#define MAX_KEY_EVENTS 100
#define NUMBBIRECS 32
#define BIOS_KB_BUFFER_HEAD 0
#define BIOS_KB_BUFFER_TAIL 2
#define BIOS_KB_BUFFER_START 4
#define BIOS_KB_BUFFER_END 6
#define BIOS_VAR_START 0x400
static word mvdm_host_host_test_bios[1024];
static KEY_EVENT_RECORD mvdm_host_host_test_history[MAX_KEY_EVENTS];
static KEY_EVENT_RECORD first_returned_key;
static INPUT_RECORD mvdm_host_host_test_output[256];
static struct { HANDLE InputHandle; } sc;
static DWORD mvdm_host_host_test_output_count;
static int mvdm_host_host_test_available,mvdm_host_host_test_fail_first,mvdm_host_host_test_calls;
static DWORD mvdm_host_host_test_translated_flags;
static UCHAR aNumPadSCode[10]; /* Scanless conversion is not selected here. */
static void sas_loadw(unsigned address,word *value) { *value=mvdm_host_host_test_bios[address/2]; }
static void sas_storew(unsigned address,word value) { mvdm_host_host_test_bios[address/2]=value; }
static int GetHistoryKeyEvent(PKEY_EVENT_RECORD key,int number)
{
    if(number>mvdm_host_host_test_available)return FALSE;
    *key=mvdm_host_host_test_history[mvdm_host_host_test_available-number];return TRUE;
}
static void InitKeyHistory(void) { mvdm_host_host_test_available=0; }
static void InitQueue(void) { }
#define always_trace0(message) ((void)0)
static BOOL WriteConsoleInputVDMW(HANDLE input,PINPUT_RECORD records,DWORD count,LPDWORD written)
{
    (void)input;*written=0;
    if(++mvdm_host_host_test_calls==1 && mvdm_host_host_test_fail_first)return mvdm_host_host_test_fail_first==2;
    if(count+mvdm_host_host_test_output_count>ARRAYSIZE(mvdm_host_host_test_output))return FALSE;
    memmove(mvdm_host_host_test_output+count,mvdm_host_host_test_output,mvdm_host_host_test_output_count*sizeof(*mvdm_host_host_test_output));
    memcpy(mvdm_host_host_test_output,records,count*sizeof(*mvdm_host_host_test_output));mvdm_host_host_test_output_count+=count;*written=count;
    return TRUE;
}
static BOOL BiosKeyToInputRecord(PKEY_EVENT_RECORD key)
{
    UCHAR character=(UCHAR)key->uChar.AsciiChar;
    if(character=='?')return FALSE;
    key->wVirtualKeyCode=(WORD)(character-'a'+'A');
    key->uChar.UnicodeChar=character;key->wRepeatCount=1;
    key->dwControlKeyState=mvdm_host_host_test_translated_flags;return TRUE;
}
#include "unused_key_return.inc"
#include "keyboard_bios_return.inc"
static int mvdm_host_host_test_check(const char *name,int hardware,WORD vk,WORD scan,DWORD flags,
                 int down,int fail,int wrap,int two,int skip_last,DWORD expected)
{
    word start=0x20,end=two>1 ? 0x80:0x40,head=wrap ? 0x3e:0x20,tail=head;
    DWORD i,makes=0,releases=0,entries=two>1 ? two:(two ? 2:1);int failed;
    memset(mvdm_host_host_test_bios,0,sizeof(mvdm_host_host_test_bios));memset(mvdm_host_host_test_history,0,sizeof(mvdm_host_host_test_history));
    memset(mvdm_host_host_test_output,0,sizeof(mvdm_host_host_test_output));mvdm_host_host_test_output_count=0;mvdm_host_host_test_calls=0;mvdm_host_host_test_fail_first=fail;
    mvdm_host_host_test_translated_flags=0;mvdm_host_host_test_available=hardware;
    mvdm_host_host_test_history[0].wVirtualKeyCode=vk;mvdm_host_host_test_history[0].wVirtualScanCode=scan;
    mvdm_host_host_test_history[0].dwControlKeyState=flags;mvdm_host_host_test_history[0].bKeyDown=down;
    mvdm_host_host_test_history[0].wRepeatCount=1;
    sas_storew(BIOS_KB_BUFFER_START,start);sas_storew(BIOS_KB_BUFFER_END,end);
    sas_storew(BIOS_KB_BUFFER_HEAD,head);
    for(i=0;i<entries;++i) {
        sas_storew(BIOS_VAR_START+tail,(word)(0x1200 | (skip_last && i==1 ? '?':'e')));
        tail+=2;if(tail==end)tail=start;
    }
    sas_storew(BIOS_KB_BUFFER_TAIL,tail);
    ReturnUnusedKeyEvents(hardware);ReturnBiosBufferKeys();
    for(i=0;i<mvdm_host_host_test_output_count;++i)if(mvdm_host_host_test_output[i].Event.KeyEvent.wVirtualKeyCode=='E') {
        if(mvdm_host_host_test_output[i].Event.KeyEvent.bKeyDown)++makes;else ++releases;
    }
    failed=mvdm_host_host_test_output_count!=expected || mvdm_host_host_test_bios[BIOS_KB_BUFFER_TAIL/2]!=head;
    if(hardware && !fail && mvdm_host_host_test_output_count) {
        const KEY_EVENT_RECORD *last=&mvdm_host_host_test_output[mvdm_host_host_test_output_count-1].Event.KeyEvent;
        failed|=last->wVirtualKeyCode!=vk || last->wVirtualScanCode!=scan ||
            last->dwControlKeyState!=flags || last->bKeyDown!=down;
    }
    if(hardware && vk=='E' && scan==0x12 && !flags && !down && !fail && !skip_last)
        failed|=makes!=releases || makes!=entries;
    printf("%s %s records=%lu expected=%lu E-make/up=%lu/%lu drained=%d\n",
        failed ? "FAIL":"PASS",name,mvdm_host_host_test_output_count,expected,makes,releases,
        mvdm_host_host_test_bios[BIOS_KB_BUFFER_TAIL/2]==head);
    return failed;
}
int main(void)
{
    int failures=mvdm_host_host_test_check("matching-release",1,'E',0x12,0,0,0,0,0,0,2);
    failures+=mvdm_host_host_test_check("no-hardware",0,0,0,0,0,0,0,0,0,2);
    failures+=mvdm_host_host_test_check("same-scan-different-key",1,'M',0x12,0,0,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("zero-scan-release",1,'E',0,0,0,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("different-key",1,'M',0x32,0,0,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("different-scan",1,'E',0x20,0,0,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("different-extended",1,'E',0x12,ENHANCED_KEY,0,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("hardware-make",1,'E',0x12,0,1,0,0,0,0,3);
    failures+=mvdm_host_host_test_check("failed-prepend",1,'E',0x12,0,0,1,0,0,0,2);
    failures+=mvdm_host_host_test_check("zero-written-prepend",1,'E',0x12,0,0,2,0,0,0,2);
    failures+=mvdm_host_host_test_check("physical-release-modifiers",1,'E',0x12,SHIFT_PRESSED,0,0,0,0,0,2);
    failures+=mvdm_host_host_test_check("wrapped-bios",1,'E',0x12,0,0,0,1,0,0,2);
    failures+=mvdm_host_host_test_check("only-newest-overlaps",1,'E',0x12,0,0,0,0,1,0,4);
    failures+=mvdm_host_host_test_check("odd-batch-flush",1,'E',0x12,0,0,0,0,20,0,40);
    failures+=mvdm_host_host_test_check("untranslated-newest",1,'E',0x12,0,0,0,0,1,1,3);
    /* A hardware release with an empty BIOS buffer survives the BIOS loop.
     * The next batch must still synthesize both events for the same key. */
    sas_storew(BIOS_KB_BUFFER_HEAD,0x20); sas_storew(BIOS_KB_BUFFER_TAIL,0x20);
    memset(mvdm_host_host_test_history,0,sizeof(mvdm_host_host_test_history)); mvdm_host_host_test_history[0].wRepeatCount=1;
    mvdm_host_host_test_output_count=0; mvdm_host_host_test_available=1; mvdm_host_host_test_fail_first=0;
    mvdm_host_host_test_history[0].wVirtualKeyCode='E'; mvdm_host_host_test_history[0].wVirtualScanCode=0x12;
    mvdm_host_host_test_history[0].bKeyDown=FALSE; mvdm_host_host_test_history[0].dwControlKeyState=0;
    ReturnUnusedKeyEvents(1); ReturnBiosBufferKeys();
    failures+=mvdm_host_host_test_output_count!=1 || mvdm_host_host_test_output[0].Event.KeyEvent.bKeyDown;
    failures+=mvdm_host_host_test_check("subsequent-empty-hardware",0,0,0,0,0,0,0,0,0,2);
    return failures ? 1:0;
}
