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
#define MVDM_HOST_HOST_TEST_CHECK(x) do { if(!(x)){printf("FAIL line=%u: %s\n",(unsigned)__LINE__,#x);exit(1);} } while(0)
static KEY_EVENT_RECORD mvdm_host_host_test_history_store[MAX_KEY_EVENTS];
static PKEY_EVENT_RECORD key_history=mvdm_host_host_test_history_store,key_history_head,key_history_tail;
static int key_history_count;
static KEY_EVENT_RECORD first_returned_key;
static INPUT_RECORD mvdm_host_host_test_captured[MAX_KEY_EVENTS];
static struct { HANDLE InputHandle; } sc;
static struct { int KeyCount; } KeyQueue;
static unsigned char mvdm_host_host_test_key_marker_buffer[BUFF_6805_PMAX];
static int buff_6805_out_ptr,buff_6805_in_ptr,held_event_count,scanning_discontinued;
static int kbd_output_data_read;
static int output_full,mvdm_host_host_test_pending_8042,waiting_for_upcode,mvdm_host_host_test_resets,mvdm_host_host_test_queue_resets;
static DWORD mvdm_host_host_test_sent, mvdm_host_host_test_write_calls;static BOOL mvdm_host_host_test_fail_write;
static void InitQueue(void) { KeyQueue.KeyCount=0;++mvdm_host_host_test_queue_resets; }
BOOL WINAPI WriteConsoleInputVDMW(HANDLE handle,PINPUT_RECORD records,DWORD count,LPDWORD written)
{
    (void)handle;*written=0;++mvdm_host_host_test_write_calls;
    if(mvdm_host_host_test_fail_write)return FALSE;
    MVDM_HOST_HOST_TEST_CHECK(count<=MAX_KEY_EVENTS);memcpy(mvdm_host_host_test_captured,records,count*sizeof(*records));
    mvdm_host_host_test_sent=count;*written=count;return TRUE;
}
#define always_trace0(message) ((void)0)
static void Reset6805and8042(void)
{
    kbd_output_data_read=0;
    ++mvdm_host_host_test_resets;mvdm_keyboard_history_clear_ring(&nt_keyboard_history);
    buff_6805_out_ptr=buff_6805_in_ptr=held_event_count=0;
    output_full=mvdm_host_host_test_pending_8042=waiting_for_upcode=scanning_discontinued=0;
    memset(mvdm_host_host_test_key_marker_buffer,0,sizeof(mvdm_host_host_test_key_marker_buffer));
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
#define NT_SUCCESS(s) ((s) >= 0)
static HANDLE hConsoleSuspend, mvdm_host_host_test_input_ready;
static BOOL mvdm_host_host_test_closing;
static unsigned mvdm_host_host_test_pauses, mvdm_host_host_test_errors;
static HANDLE GetConsoleInputWaitHandle(void) { return mvdm_host_host_test_input_ready; }
static BOOL ntvdm_worker_lifecycle_input_terminal(void) { return mvdm_host_host_test_closing; }
static void nt_process_suspend_event(void) { MVDM_HOST_HOST_TEST_CHECK(++mvdm_host_host_test_pauses == 1); }
#define DisplayErrorTerm(a,b,c,d) (++mvdm_host_host_test_errors)
static LONG NtWaitForMultipleObjects(ULONG count, HANDLE *events, int kind,
                                     BOOLEAN alertable, LARGE_INTEGER *timeout)
{
    DWORD result;
    MVDM_HOST_HOST_TEST_CHECK(count == 2 && kind == WaitAny && alertable && !timeout);
    result = WaitForMultipleObjects(count, events, FALSE, 0);
    MVDM_HOST_HOST_TEST_CHECK(result != WAIT_TIMEOUT);
    return (LONG)result;
}
BOOL ntvdm_console_read_pc_input(HANDLE h, PINPUT_RECORD records, DWORD capacity,
                                  LPDWORD count, DWORD flags)
{
    MVDM_HOST_HOST_TEST_CHECK(h == sc.InputHandle && records && capacity == NTVDM_PC_INPUT_RECORDS);
    MVDM_HOST_HOST_TEST_CHECK(flags == CONSOLE_READ_NOWAIT && mvdm_host_host_test_pauses == 1);
    *count = 0;
    SetLastError(ERROR_PIPE_NOT_CONNECTED);
    return FALSE;
}
static DWORD mvdm_host_host_test_dispatch_input(void)
{
    DWORD RecordsRead;
    LONG status;
#include "keyboard_input_wait.inc"
        MVDM_HOST_HOST_TEST_CHECK(0);
    }
    return 0;
}
static void mvdm_host_host_test_input_wait(void)
{
    hConsoleSuspend = CreateEventW(NULL, FALSE, TRUE, NULL);
    mvdm_host_host_test_input_ready = CreateEventW(NULL, TRUE, TRUE, NULL);
    MVDM_HOST_HOST_TEST_CHECK(hConsoleSuspend && mvdm_host_host_test_input_ready);
    mvdm_host_host_test_dispatch_input();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_pauses == 1 && mvdm_host_host_test_errors == 1);
    mvdm_host_host_test_closing = TRUE;
    mvdm_host_host_test_dispatch_input();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors == 1);
    CloseHandle(mvdm_host_host_test_input_ready);
    mvdm_host_host_test_input_ready = NULL;
    mvdm_host_host_test_dispatch_input();
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_errors == 2);
    CloseHandle(hConsoleSuspend);
    puts("PASS suspend precedes input and terminal disconnect applies only to reads");
}
static void mvdm_host_host_test_fresh(void)
{
    Reset6805and8042();InitKeyHistory();mvdm_host_host_test_resets=mvdm_host_host_test_queue_resets=0;mvdm_host_host_test_sent=mvdm_host_host_test_write_calls=0;mvdm_host_host_test_fail_write=FALSE;
    memset(mvdm_host_host_test_captured,0,sizeof(mvdm_host_host_test_captured));first_returned_key.wVirtualScanCode=0;
}
/* Commit the normalized key immediately before the XP ring update. */
static void mvdm_host_host_test_record_key(INPUT_RECORD *event)
{
    MVDM_HOST_HOST_TEST_CHECK(compat_console_keyboard_history_record_batch(&nt_keyboard_history,1));
    update_key_history(event,1);
}
static uint64_t mvdm_host_host_test_raw(WORD vk,BOOL down)
{
    INPUT_RECORD record={0};uint64_t origin;
    record.EventType=KEY_EVENT;record.Event.KeyEvent.wVirtualKeyCode=vk;
    record.Event.KeyEvent.bKeyDown=down;record.Event.KeyEvent.wRepeatCount=1;
    record.Event.KeyEvent.wVirtualScanCode=vk=='M' ? 0x32 : 0x12;
    mvdm_host_host_test_record_key(&record);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history));origin=nt_keyboard_history.active;
    mvdm_keyboard_history_end(&nt_keyboard_history);return origin;
}
static void mvdm_host_host_test_slot(uint64_t origin)
{
    nt_keyboard_history.device[buff_6805_in_ptr]=origin;
    mvdm_host_host_test_key_marker_buffer[buff_6805_in_ptr]=origin ? 0x81 : 0;
    buff_6805_in_ptr=(buff_6805_in_ptr+1)&BUFF_6805_PMASK;
}
static void mvdm_host_host_test_returned(unsigned count,WORD first,BOOL down)
{
    int pending=CalcNumberOfUnusedKeyEvents();
    MVDM_HOST_HOST_TEST_CHECK(pending==(int)count && mvdm_host_host_test_resets==1);
    ReturnUnusedKeyEvents(pending);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_sent==(mvdm_host_host_test_fail_write ? 0 : count) && mvdm_host_host_test_queue_resets==1 && !key_history_count);
    MVDM_HOST_HOST_TEST_CHECK(!nt_keyboard_history.issued && !nt_keyboard_history.output);
    if(count && !mvdm_host_host_test_fail_write)MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[0].Event.KeyEvent.wVirtualKeyCode==first &&
        mvdm_host_host_test_captured[0].Event.KeyEvent.bKeyDown==down);
}

static void mvdm_host_host_test_direct_return_cases(void)
{
    static const struct { int requested, present; } cases[] = {
        {2, 2}, {1, 3}, {0, 0}, {3, 2}, {2, 0}, {MAX_KEY_EVENTS, MAX_KEY_EVENTS}
    };
    unsigned index;
    for (index = 0; index < ARRAYSIZE(cases); ++index) {
        const int requested = cases[index].requested, present = cases[index].present;
        const int expected = min(requested, present);
        int key;
        mvdm_host_host_test_fresh();
        for (key = 0; key < present; ++key) {
            INPUT_RECORD event = {0};
            event.EventType = KEY_EVENT;
            event.Event.KeyEvent.wVirtualKeyCode = (WORD)(key + 1);
            event.Event.KeyEvent.wRepeatCount = 1;
            mvdm_host_host_test_record_key(&event);
        }
        /* The former test double exposed every recorded event. Select that
         * same set through the actual replay carrier before testing return. */
        for (key = 1; key <= present; ++key)
            compat_console_keyboard_history_select(&nt_keyboard_history, (uint64_t)key);
        ReturnUnusedKeyEvents(requested);
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_sent == (DWORD)expected && mvdm_host_host_test_write_calls == (DWORD)(expected != 0));
        MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_queue_resets == 1 && !key_history_count && !nt_keyboard_history.issued);
        for (key = 0; key < expected; ++key) {
            MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[key].EventType == KEY_EVENT);
            MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[key].Event.KeyEvent.wVirtualKeyCode == present - expected + key + 1);
        }
        printf("PASS requested=%d present=%d count/order/type/cleanup\n", requested, present);
    }
}

static void mvdm_host_host_test_single_pending_key(void)
{
    INPUT_RECORD event = {0};
    mvdm_host_host_test_fresh();
    event.EventType = KEY_EVENT;
    event.Event.KeyEvent.wVirtualKeyCode = 'R';
    MVDM_HOST_HOST_TEST_CHECK(compat_console_keyboard_history_record_batch(&nt_keyboard_history,1));
    update_key_history(&event, 1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history));
    mvdm_host_host_test_slot(nt_keyboard_history.active);
    mvdm_keyboard_history_end(&nt_keyboard_history);
    ReturnUnusedKeyEvents(CalcNumberOfUnusedKeyEvents());
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_sent == 1 && mvdm_host_host_test_captured[0].Event.KeyEvent.wVirtualKeyCode == 'R');
    puts("PASS single pending key returns to the Console");
}

static void mvdm_host_host_test_selected_batches(void)
{
    unsigned tail, count, i;
    for (tail = 0; tail < MAX_KEY_EVENTS; ++tail) {
        for (count = 0; count <= MAX_KEY_EVENTS; ++count) {
            int pending;
            mvdm_host_host_test_fresh();
            for (i = 1; i <= MAX_KEY_EVENTS + tail; ++i) {
                uint64_t id = mvdm_host_host_test_raw((WORD)i, TRUE);
                if (i <= tail + count) mvdm_host_host_test_slot(id);
            }
            pending = CalcNumberOfUnusedKeyEvents();
            MVDM_HOST_HOST_TEST_CHECK(pending == (int)count && mvdm_host_host_test_resets == 1);
            ReturnUnusedKeyEvents(pending);
            MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_sent == count && mvdm_host_host_test_write_calls == (DWORD)(count != 0));
            for (i = 0; i < count; ++i) {
                MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[i].EventType == KEY_EVENT);
                MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[i].Event.KeyEvent.wVirtualKeyCode == tail + i + 1);
            }
            MVDM_HOST_HOST_TEST_CHECK(!count || first_returned_key.wVirtualKeyCode == tail + 1);
        }
    }
    puts("PASS 10100 calculated keyboard batches, wrap, type, order and first record");
}

int main(void)
{
    uint64_t make,release;unsigned i;
    mvdm_host_host_test_input_wait();
    mvdm_host_host_test_single_pending_key();
    mvdm_host_host_test_direct_return_cases();
    mvdm_host_host_test_selected_batches();
    mvdm_host_host_test_fresh();make=mvdm_host_host_test_raw('M',TRUE);mvdm_host_host_test_raw('E',FALSE);mvdm_host_host_test_slot(make);mvdm_host_host_test_returned(1,'M',TRUE);
    puts("PASS ignored release after unread make does not displace it");
    mvdm_host_host_test_fresh();mvdm_host_host_test_raw('E',FALSE);make=mvdm_host_host_test_raw('M',TRUE);mvdm_host_host_test_slot(make);mvdm_host_host_test_returned(1,'M',TRUE);
    puts("PASS ignored release before unread make retains original order");
    for(i=0;i<2;++i) {
        WORD special=i ? VK_SNAPSHOT : VK_CANCEL;
        mvdm_host_host_test_fresh();mvdm_host_host_test_raw('M',TRUE);release=mvdm_host_host_test_raw(special,FALSE);mvdm_host_host_test_slot(release);mvdm_host_host_test_slot(release);
        mvdm_host_host_test_returned(1,special,FALSE);
    }
    puts("PASS Ctrl-Break/PrintScreen expansion returns its one raw record, never consumed M");
    mvdm_host_host_test_fresh();mvdm_host_host_test_raw('M',TRUE);mvdm_host_host_test_slot(0);mvdm_host_host_test_returned(0,0,FALSE);
    mvdm_host_host_test_fresh();mvdm_host_host_test_raw('M',TRUE);output_full=1;mvdm_host_host_test_returned(0,0,FALSE);
    puts("PASS synthetic data and unattributed output do not replay consumed M");
    mvdm_host_host_test_fresh();make=mvdm_host_host_test_raw('M',TRUE);nt_keyboard_history.output=make;output_full=1;
    mvdm_host_host_test_returned(1,'M',TRUE);
    mvdm_host_host_test_fresh();make=mvdm_host_host_test_raw('M',TRUE);nt_keyboard_history.output=make;output_full=1;
    kbd_output_data_read=1;mvdm_host_host_test_returned(0,0,FALSE);
    puts("PASS unread output returns once; consumed output awaiting EOI is not replayed");
    mvdm_host_host_test_fresh();
    /* Recorded 29-entry history shape: M down is origin 11; duplicate
     * release 13 produced no device data. Select the 18 pending origins. */
    for(i=1;i<=29;++i) {
        uint64_t origin=mvdm_host_host_test_raw(i==11 ? 'M':'E',i==11);
        if(i>=11 && i!=13)mvdm_host_host_test_slot(origin);
    }
    mvdm_host_host_test_returned(18,'M',TRUE);
    puts("PASS captured-history shape preserves first M despite ignored duplicate release");
    mvdm_host_host_test_fresh();buff_6805_out_ptr=buff_6805_in_ptr=511;
    make=mvdm_host_host_test_raw('M',TRUE);release=mvdm_host_host_test_raw('M',FALSE);mvdm_host_host_test_slot(make);mvdm_host_host_test_slot(release);
    mvdm_host_host_test_returned(2,'M',TRUE);MVDM_HOST_HOST_TEST_CHECK(!mvdm_host_host_test_captured[1].Event.KeyEvent.bKeyDown);
    puts("PASS wrapped device metadata retains paired original order");
    mvdm_host_host_test_fresh();mvdm_host_host_test_raw('M',TRUE);make=mvdm_host_host_test_raw('E',TRUE);
    nt_keyboard_history.held[0]=make;held_event_count=1;scanning_discontinued=1;
    nt_keyboard_history.output=nt_keyboard_history.prefix=make;output_full=waiting_for_upcode=1;
    mvdm_host_host_test_returned(1,'E',TRUE);
    puts("PASS held/output/prefix duplicate identity survives hardware reset once");
    mvdm_host_host_test_fresh();
    for(i=1;i<=203;++i) {
        uint64_t origin=mvdm_host_host_test_raw((WORD)i,TRUE);
        if(i==3 || i==103 || i==104 || i==203)mvdm_host_host_test_slot(origin);
    }
    mvdm_host_host_test_returned(2,104,TRUE);MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[1].Event.KeyEvent.wVirtualKeyCode==203);
    puts("PASS original history ring wrap rejects overwritten identities without aliasing");
    mvdm_host_host_test_fresh();
    for(i=1;i<=203;++i)mvdm_host_host_test_slot(mvdm_host_host_test_raw((WORD)i,TRUE));
    mvdm_host_host_test_returned(MAX_KEY_EVENTS,104,TRUE);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_captured[MAX_KEY_EVENTS-1].Event.KeyEvent.wVirtualKeyCode==203);
    puts("PASS excess device history selects only the latest 100 returnable records");
    mvdm_host_host_test_fresh();make=mvdm_host_host_test_raw('M',TRUE);mvdm_host_host_test_slot(make);mvdm_host_host_test_fail_write=TRUE;mvdm_host_host_test_returned(1,'M',TRUE);
    MVDM_HOST_HOST_TEST_CHECK(!first_returned_key.wVirtualScanCode);
    puts("PASS failed Console prepend keeps original cleanup and no fabricated BIOS join");
    return 0;
}
