/* Actual selected history/count/return functions with controlled pending
 * device origins and Console sink. This is not scan-translation or guest
 * execution proof; those metadata transitions have a separate gate. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat/include/mvdm_keyboard_history.h"
#define MAX_KEY_EVENTS 100
#define GLOBAL
#define BUFF_6805_PMAX 512
#define BUFF_6805_PMASK 511
#define ONECHARCODEMASK 0x80
#define EHS_FUNC_FAILED 1
#define CHECK(x) do { if(!(x)){printf("FAIL line=%u: %s\n",(unsigned)__LINE__,#x);exit(1);} } while(0)
static KEY_EVENT_RECORD history_store[MAX_KEY_EVENTS];
static PKEY_EVENT_RECORD key_history=history_store,key_history_head,key_history_tail;
static int key_history_count;
static KEY_EVENT_RECORD first_returned_key;
static INPUT_RECORD captured[MAX_KEY_EVENTS];
static struct { HANDLE InputHandle; } sc;
static struct { int KeyCount; } KeyQueue;
static unsigned char key_marker_buffer[BUFF_6805_PMAX];
static int buff_6805_out_ptr,buff_6805_in_ptr,held_event_count,scanning_discontinued;
static int kbd_output_data_read;
static int output_full,pending_8042,waiting_for_upcode,resets,queue_resets;
static DWORD sent, write_calls;static BOOL fail_write;
static void InitQueue(void) { KeyQueue.KeyCount=0;++queue_resets; }
static BOOL WriteConsoleInputVDMW(HANDLE handle,PINPUT_RECORD records,DWORD count,LPDWORD written)
{
    (void)handle;*written=0;++write_calls;
    if(fail_write)return FALSE;
    CHECK(count<=MAX_KEY_EVENTS);memcpy(captured,records,count*sizeof(*records));
    sent=count;*written=count;return TRUE;
}
#define always_trace0(message) ((void)0)
static void Reset6805and8042(void)
{
    kbd_output_data_read=0;
    ++resets;mvdm_keyboard_history_clear_ring(&nt_keyboard_history);
    buff_6805_out_ptr=buff_6805_in_ptr=held_event_count=0;
    output_full=pending_8042=waiting_for_upcode=scanning_discontinued=0;
    memset(key_marker_buffer,0,sizeof(key_marker_buffer));
}
#include "keyboard_origin_pending.inc"
#include "keyboard_origin_init.inc"
#include "keyboard_origin_update.inc"
#include "keyboard_origin_get.inc"
#include "keyboard_origin_calculate.inc"
#include "unused_key_return.inc"
/* Project the production wait/dispatch through the first nonempty batch.
 * A permanently ready input must not starve a simultaneous suspend. */
#include "compat/include/console_input.h"
#define WaitAny 1
#define CONSOLE_READ_NOWAIT 2
#define NT_SUCCESS(s) ((s) >= 0)
static HANDLE hConsoleSuspend, input_ready;
static BOOL closing;
static unsigned pauses, errors;
static HANDLE GetConsoleInputWaitHandle(void) { return input_ready; }
static BOOL ntvdm_worker_lifecycle_input_terminal(void) { return closing; }
static void nt_process_suspend_event(void) { CHECK(++pauses == 1); }
#define DisplayErrorTerm(a,b,c,d) (++errors)
static LONG NtWaitForMultipleObjects(ULONG count, HANDLE *events, int kind,
                                     BOOLEAN alertable, LARGE_INTEGER *timeout)
{
    DWORD result;
    CHECK(count == 2 && kind == WaitAny && alertable && !timeout);
    result = WaitForMultipleObjects(count, events, FALSE, 0);
    CHECK(result != WAIT_TIMEOUT);
    return (LONG)result;
}
BOOL ntvdm_console_read_pc_input(HANDLE h, PINPUT_RECORD records, DWORD capacity,
                                  LPDWORD count, USHORT flags)
{
    CHECK(h == sc.InputHandle && records && capacity == NTVDM_PC_INPUT_RECORDS);
    CHECK(flags == CONSOLE_READ_NOWAIT && pauses == 1);
    *count = 0;
    SetLastError(ERROR_PIPE_NOT_CONNECTED);
    return FALSE;
}
static DWORD dispatch_input(void)
{
    DWORD RecordsRead;
    LONG status;
#include "keyboard_input_wait.inc"
        CHECK(0);
    }
    return 0;
}
static void input_wait(void)
{
    hConsoleSuspend = CreateEventW(NULL, FALSE, TRUE, NULL);
    input_ready = CreateEventW(NULL, TRUE, TRUE, NULL);
    CHECK(hConsoleSuspend && input_ready);
    dispatch_input();
    CHECK(pauses == 1 && errors == 1);
    closing = TRUE;
    dispatch_input();
    CHECK(errors == 1);
    CloseHandle(input_ready);
    input_ready = NULL;
    dispatch_input();
    CHECK(errors == 2);
    CloseHandle(hConsoleSuspend);
    puts("PASS suspend precedes input and terminal disconnect applies only to reads");
}
static void fresh(void)
{
    Reset6805and8042();InitKeyHistory();resets=queue_resets=0;sent=write_calls=0;fail_write=FALSE;
    memset(captured,0,sizeof(captured));first_returned_key.wVirtualScanCode=0;
}
/* Model the normalized receipt committed immediately before the XP ring update. */
static void record_key(INPUT_RECORD *event)
{
    uint64_t receipt=0;
    CHECK(mvdm_keyboard_history_record_batch(&nt_keyboard_history,&receipt,1));
    update_key_history(event,1);
}
static mvdm_key_origin raw(WORD vk,BOOL down)
{
    INPUT_RECORD record={0};mvdm_key_origin origin;
    record.EventType=KEY_EVENT;record.Event.KeyEvent.wVirtualKeyCode=vk;
    record.Event.KeyEvent.bKeyDown=down;record.Event.KeyEvent.wRepeatCount=1;
    record.Event.KeyEvent.wVirtualScanCode=vk=='M' ? 0x32 : 0x12;
    record_key(&record);
    CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history));origin=nt_keyboard_history.active;
    mvdm_keyboard_history_end(&nt_keyboard_history);return origin;
}
static void slot(mvdm_key_origin origin)
{
    nt_keyboard_history.device[buff_6805_in_ptr]=origin;
    key_marker_buffer[buff_6805_in_ptr]=origin ? 0x81 : 0;
    buff_6805_in_ptr=(buff_6805_in_ptr+1)&BUFF_6805_PMASK;
}
static void returned(unsigned count,WORD first,BOOL down)
{
    int pending=CalcNumberOfUnusedKeyEvents();
    CHECK(pending==(int)count && resets==1);
    ReturnUnusedKeyEvents(pending);
    CHECK(sent==(fail_write ? 0 : count) && queue_resets==1 && !key_history_count);
    CHECK(!nt_keyboard_history.issued && !nt_keyboard_history.output);
    if(count && !fail_write)CHECK(captured[0].Event.KeyEvent.wVirtualKeyCode==first &&
        captured[0].Event.KeyEvent.bKeyDown==down);
}

static void direct_return_cases(void)
{
    static const struct { int requested, present; } cases[] = {
        {2, 2}, {1, 3}, {0, 0}, {3, 2}, {2, 0}, {MAX_KEY_EVENTS, MAX_KEY_EVENTS}
    };
    unsigned index;
    for (index = 0; index < ARRAYSIZE(cases); ++index) {
        const int requested = cases[index].requested, present = cases[index].present;
        const int expected = min(requested, present);
        int key;
        fresh();
        for (key = 0; key < present; ++key) {
            INPUT_RECORD event = {0};
            event.EventType = KEY_EVENT;
            event.Event.KeyEvent.wVirtualKeyCode = (WORD)(key + 1);
            event.Event.KeyEvent.wRepeatCount = 1;
            record_key(&event);
        }
        /* The former test double exposed every recorded event. Select that
         * same set through the actual replay carrier before testing return. */
        for (key = 1; key <= present; ++key)
            mvdm_keyboard_history_select(&nt_keyboard_history, (mvdm_key_origin)key);
        ReturnUnusedKeyEvents(requested);
        CHECK(sent == (DWORD)expected && write_calls == (DWORD)(expected != 0));
        CHECK(queue_resets == 1 && !key_history_count && !nt_keyboard_history.issued);
        for (key = 0; key < expected; ++key) {
            CHECK(captured[key].EventType == KEY_EVENT);
            CHECK(captured[key].Event.KeyEvent.wVirtualKeyCode == present - expected + key + 1);
        }
        printf("PASS requested=%d present=%d count/order/type/cleanup\n", requested, present);
    }
}

static void receipt_retirement(void)
{
    INPUT_RECORD event = {0};
    uint64_t receipt = 91, live[MAX_KEY_EVENTS];
    fresh();
    event.EventType = KEY_EVENT;
    event.Event.KeyEvent.wVirtualKeyCode = 'R';
    CHECK(mvdm_keyboard_history_record_batch(&nt_keyboard_history, &receipt, 1));
    update_key_history(&event, 1);
    CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history));
    slot(nt_keyboard_history.active);
    mvdm_keyboard_history_end(&nt_keyboard_history);
    CHECK(mvdm_keyboard_history_live(&nt_keyboard_history, live) == 1 && live[0] == receipt);
    ReturnUnusedKeyEvents(CalcNumberOfUnusedKeyEvents());
    CHECK(sent == 1 && captured[0].Event.KeyEvent.wVirtualKeyCode == 'R');
    CHECK(!mvdm_keyboard_history_live(&nt_keyboard_history, live));
    puts("PASS returned receipt retired before next input batch");
}

static void selected_batches(void)
{
    unsigned tail, count, i;
    for (tail = 0; tail < MAX_KEY_EVENTS; ++tail) {
        for (count = 0; count <= MAX_KEY_EVENTS; ++count) {
            int pending;
            fresh();
            for (i = 1; i <= MAX_KEY_EVENTS + tail; ++i) {
                mvdm_key_origin id = raw((WORD)i, TRUE);
                if (i <= tail + count) slot(id);
            }
            pending = CalcNumberOfUnusedKeyEvents();
            CHECK(pending == (int)count && resets == 1);
            ReturnUnusedKeyEvents(pending);
            CHECK(sent == count && write_calls == (DWORD)(count != 0));
            for (i = 0; i < count; ++i) {
                CHECK(captured[i].EventType == KEY_EVENT);
                CHECK(captured[i].Event.KeyEvent.wVirtualKeyCode == tail + i + 1);
            }
            CHECK(!count || first_returned_key.wVirtualKeyCode == tail + 1);
        }
    }
    puts("PASS 10100 calculated keyboard batches, wrap, type, order and first record");
}

int main(void)
{
    mvdm_key_origin make,release;unsigned i;
    input_wait();
    receipt_retirement();
    direct_return_cases();
    selected_batches();
    fresh();make=raw('M',TRUE);raw('E',FALSE);slot(make);returned(1,'M',TRUE);
    puts("PASS ignored release after unread make does not displace it");
    fresh();raw('E',FALSE);make=raw('M',TRUE);slot(make);returned(1,'M',TRUE);
    puts("PASS ignored release before unread make retains original order");
    for(i=0;i<2;++i) {
        WORD special=i ? VK_SNAPSHOT : VK_CANCEL;
        fresh();raw('M',TRUE);release=raw(special,FALSE);slot(release);slot(release);
        returned(1,special,FALSE);
    }
    puts("PASS Ctrl-Break/PrintScreen expansion returns its one raw record, never consumed M");
    fresh();raw('M',TRUE);slot(0);returned(0,0,FALSE);
    fresh();raw('M',TRUE);output_full=1;returned(0,0,FALSE);
    puts("PASS synthetic data and unattributed output do not replay consumed M");
    fresh();make=raw('M',TRUE);nt_keyboard_history.output=make;output_full=1;
    returned(1,'M',TRUE);
    fresh();make=raw('M',TRUE);nt_keyboard_history.output=make;output_full=1;
    kbd_output_data_read=1;returned(0,0,FALSE);
    puts("PASS unread output returns once; consumed output awaiting EOI is not replayed");
    fresh();
    /* Recorded 29-entry history shape: M down is origin 11; duplicate
     * release 13 produced no device data. Select the 18 pending origins. */
    for(i=1;i<=29;++i) {
        mvdm_key_origin origin=raw(i==11 ? 'M':'E',i==11);
        if(i>=11 && i!=13)slot(origin);
    }
    returned(18,'M',TRUE);
    puts("PASS captured-history shape preserves first M despite ignored duplicate release");
    fresh();buff_6805_out_ptr=buff_6805_in_ptr=511;
    make=raw('M',TRUE);release=raw('M',FALSE);slot(make);slot(release);
    returned(2,'M',TRUE);CHECK(!captured[1].Event.KeyEvent.bKeyDown);
    puts("PASS wrapped device metadata retains paired original order");
    fresh();raw('M',TRUE);make=raw('E',TRUE);
    nt_keyboard_history.held[0]=make;held_event_count=1;scanning_discontinued=1;
    nt_keyboard_history.output=nt_keyboard_history.prefix=make;output_full=waiting_for_upcode=1;
    returned(1,'E',TRUE);
    puts("PASS held/output/prefix duplicate identity survives hardware reset once");
    fresh();
    for(i=1;i<=203;++i) {
        mvdm_key_origin origin=raw((WORD)i,TRUE);
        if(i==3 || i==103 || i==104 || i==203)slot(origin);
    }
    returned(2,104,TRUE);CHECK(captured[1].Event.KeyEvent.wVirtualKeyCode==203);
    puts("PASS original history ring wrap rejects overwritten identities without aliasing");
    fresh();
    for(i=1;i<=203;++i)slot(raw((WORD)i,TRUE));
    returned(MAX_KEY_EVENTS,104,TRUE);
    CHECK(captured[MAX_KEY_EVENTS-1].Event.KeyEvent.wVirtualKeyCode==203);
    puts("PASS excess device history selects only the latest 100 returnable records");
    fresh();make=raw('M',TRUE);slot(make);fail_write=TRUE;returned(1,'M',TRUE);
    CHECK(!first_returned_key.wVirtualScanCode);
    puts("PASS failed Console prepend keeps original cleanup and no fabricated BIOS join");
    return 0;
}
