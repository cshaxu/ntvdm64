/* Extracted production slot/translation/held/EOI paths. Scan generation,
 * IRQ delivery and guest BIOS are controlled dependencies, not guest proof. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat/include/mvdm_keyboard_history.h"
#define NTVDM
#define GLOBAL
#define LOCAL static
#define VOID void
#define IFN0() (void)
#define IFN1(t,n) (t n)
#define IFN2(t,n,u,m) (t n,u m)
#define TRUE 1
#define FALSE 0
#define BUFF_6805_PMAX 512
#define BUFF_6805_PMASK 511
#define BUFF_6805_VMAX 496
#define ONECHARCODEMASK 0x80
#define IMMEDIATE_OUTPUT 1
#define HELD_EVENT_MAX 16
#define KEY_DOWN_EVENT 2
#define KEY_UP_EVENT 1
#define always_trace0(x) ((void)0)
#define sure_note_trace1(a,b,c) ((void)0)
typedef unsigned char half_word;
typedef uint16_t word;
static half_word buff_6805[512],trans_8042[256];
static unsigned char key_marker_buffer[512],key_marker_value;
static int buff_6805_out_ptr,buff_6805_in_ptr,free_6805_buff_size=BUFF_6805_VMAX;
static unsigned long KbdHdwFull;
static int held_event_count,held_event_type[16],held_event_key[16],key_down_count[127];
static int scanning_discontinued,waiting_for_next_code,keyboard_disabled,LastKeyDown=-1;
static int translating=1,waiting_for_upcode,output_full,pending_8042,pending_8042_value;
static char output_contents;static int KbdData,keyboard_interface_disabled;
static int bKbdEoiPending,bBiosOwnsKbdHdw,bKbdIntHooked,bBiosBufferSpace,bPifFastPaste,bForceDelayInts;
/* Extracted output paths do not include kbd_inb; each legacy EOI retirement
 * below therefore records the normal preceding port-60 consumption. */
static int kbd_output_data_read,kbd_output_irq_acknowledged;
static word KbdInt09Off,KbdInt09Seg;static unsigned char mvdm_host_keymouse_test_guest[1024],*Start_of_M_area=mvdm_host_keymouse_test_guest;
static int mvdm_host_keymouse_test_interrupts;
static int current_light_pattern,set_3_key_state[127],set_3_default_key_state[127];
static int waiting_for_next_8042_code,shift_on,l_shift_on,r_shift_on,ctrl_on,l_ctrl_on,r_ctrl_on;
static int alt_on,l_alt_on,r_alt_on,kbd_status,cmd_byte_8042,op_port_remembered_bits;
static int in_anomalous_state,int_enabled,num_lock_on;
#define MVDM_HOST_KEYMOUSE_TEST_CHECK(x) do { if(!(x)){printf("FAIL line=%u: %s\n",(unsigned)__LINE__,#x);exit(1);} } while(0)
#define sure_note_trace0(a,b) ((void)0)
#include "keyboard_device_space.inc"
static void KbdIntDelay(void) { ++mvdm_host_keymouse_test_interrupts; }
static int WaitKbdHdw(unsigned long timeout) { (void)timeout;return 0; }
static void HostReleaseKbd(void) { }
static int bios_buffer_size(void) { return 0; }
static unsigned mvdm_host_keymouse_test_reset_pending_irq_calls;
static void mvdm_keyboard_reset_pending_irq(int pending) {
    if(pending) {
        MVDM_HOST_KEYMOUSE_TEST_CHECK(!KbdHdwFull && free_6805_buff_size==BUFF_6805_VMAX);
        ++mvdm_host_keymouse_test_reset_pending_irq_calls;
    }
}
#include "keyboard_device_add.inc"
#include "keyboard_device_remove.inc"
#include "keyboard_device_clear.inc"
#include "keyboard_device_reset.inc"
#include "keyboard_device_mark.inc"
static void do_host_key_down(int key)
{
    mark_key_codes_6805_buff(1);add_to_6805_buff((half_word)key,0);mark_key_codes_6805_buff(0);
}
static void do_host_key_up(int key)
{
    key_down_count[key]=0;mark_key_codes_6805_buff(1);
    add_to_6805_buff(0xf0,0);add_to_6805_buff((half_word)key,0);mark_key_codes_6805_buff(0);
}
#include "keyboard_host_down.inc"
#include "keyboard_host_up.inc"
#include "keyboard_raise_all.inc"
#include "keyboard_device_immediate.inc"
#include "keyboard_device_translate.inc"
#include "keyboard_device_output.inc"
#include "keyboard_device_continue.inc"
#include "keyboard_device_eoi.inc"
#include "keyboard_device_resume.inc"
#include "keyboard_origin_pending.inc"
static void mvdm_host_keymouse_test_replay(void) { int i;
#include "keyboard_device_replay.inc"
}
static void mvdm_host_keymouse_test_begin(void) { MVDM_HOST_KEYMOUSE_TEST_CHECK(compat_console_keyboard_history_record_batch(&nt_keyboard_history,1));MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_keyboard_history_begin(&nt_keyboard_history)); }
static void mvdm_host_keymouse_test_end(void) { mvdm_keyboard_history_end(&nt_keyboard_history); }
int main(void)
{
    unsigned i;
    for(i=0;i<256;++i)trans_8042[i]=(half_word)i;
    mvdm_host_keymouse_test_begin();host_key_down(0x32);mvdm_host_keymouse_test_end();
    mvdm_host_keymouse_test_begin();host_key_up(0x12);mvdm_host_keymouse_test_end(); /* No corresponding E make. */
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1 && mvdm_keyboard_history_age(&nt_keyboard_history,1)==2);
    continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(output_full && output_contents==0x32 && nt_keyboard_history.output==1);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!nt_keyboard_history.device[0] && PendingKeyboardHistory()==1);
    /* Consumed port data is not unused input, even before its EOI. */
    kbd_output_data_read=1;
    MVDM_HOST_KEYMOUSE_TEST_CHECK(output_full && !PendingKeyboardHistory());
    bKbdEoiPending=1;KbdEOIHook(1,0);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!output_full && !PendingKeyboardHistory());
    puts("PASS actual enqueue/remove/output/EOI preserves then retires origin; ignored release has none");
    buff_6805_out_ptr=buff_6805_in_ptr=511;calc_buff_6805_left();
    mvdm_host_keymouse_test_begin();host_key_up(0x32);mvdm_host_keymouse_test_end();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(nt_keyboard_history.device[511]==3 && nt_keyboard_history.device[0]==3);
    continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK((unsigned char)output_contents==0xb2 && nt_keyboard_history.output==3);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!nt_keyboard_history.device[511] && !nt_keyboard_history.device[0]);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);
    kbd_output_data_read=1;bKbdEoiPending=1;KbdEOIHook(1,0);MVDM_HOST_KEYMOUSE_TEST_CHECK(!PendingKeyboardHistory());
    puts("PASS actual wrapped two-byte translation preserves one raw release");
    scanning_discontinued=1;mvdm_host_keymouse_test_begin();host_key_up(0x12);mvdm_host_keymouse_test_end();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(held_event_count==1 && nt_keyboard_history.held[0]==4);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);mvdm_host_keymouse_test_replay();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!scanning_discontinued && !nt_keyboard_history.active);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(nt_keyboard_history.output==4);kbd_output_data_read=1;bKbdEoiPending=1;KbdEOIHook(1,0);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!PendingKeyboardHistory()); /* Stale held storage is not pending. */
    puts("PASS actual held admission/replay transfers identity once and ignores inactive held storage");
    mvdm_host_keymouse_test_begin();add_to_6805_buff(0xf0,0);mvdm_host_keymouse_test_end();continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(waiting_for_upcode && nt_keyboard_history.prefix==5 && !output_full);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);
    AddTo6805BuffImm(0xfa);continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(waiting_for_upcode && !output_full && PendingKeyboardHistory()==1);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_keyboard_history_age(&nt_keyboard_history,1)==1);
    nt_keyboard_history.active=5;add_to_6805_buff(0x32,0);mvdm_host_keymouse_test_end();continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!waiting_for_upcode && nt_keyboard_history.output==5);
    kbd_output_data_read=1;bKbdEoiPending=1;KbdEOIHook(1,0);MVDM_HOST_KEYMOUSE_TEST_CHECK(!PendingKeyboardHistory());
    puts("PASS actual split-prefix translation keeps pending origin until output retirement");
    AddTo6805BuffImm(0xfa);continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(output_full && !nt_keyboard_history.output && !PendingKeyboardHistory());
    kbd_output_data_read=1;bKbdEoiPending=1;KbdEOIHook(1,0);
    mvdm_host_keymouse_test_begin();host_key_down(0x32);mvdm_host_keymouse_test_end();MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);
    clear_buff_6805();MVDM_HOST_KEYMOUSE_TEST_CHECK(!PendingKeyboardHistory());
    puts("PASS actual internal response has no raw origin and buffer clear discards pending metadata");
    mvdm_host_keymouse_test_begin();host_key_down(0x12);mvdm_host_keymouse_test_end();continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==1);
    mvdm_host_keymouse_test_begin();add_to_6805_buff(0x21,0);mvdm_host_keymouse_test_end();continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(PendingKeyboardHistory()==2);
    clear_buff_6805();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(output_full && PendingKeyboardHistory()==1);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_keyboard_history_age(&nt_keyboard_history,1)==2);
    Reset6805and8042();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_host_keymouse_test_reset_pending_irq_calls==1);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(nt_keyboard_history.count==1);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!output_full && !pending_8042 && !scanning_discontinued && !held_event_count);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!nt_keyboard_history.prefix);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!PendingKeyboardHistory());
    kbd_output_data_read=kbd_output_irq_acknowledged=1;
    Reset6805and8042();MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_host_keymouse_test_reset_pending_irq_calls==1);
    bKbdEoiPending=1;
    KbdResume();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!bKbdEoiPending && !output_full && !PendingKeyboardHistory());
    AddTo6805BuffImm(0xfa);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!output_full && !PendingKeyboardHistory());
    continue_output();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(output_full && !nt_keyboard_history.output);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(!kbd_output_data_read && !kbd_output_irq_acknowledged);
    Reset6805and8042();MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_host_keymouse_test_reset_pending_irq_calls==1);
    puts("PASS original full hardware reset clears device provenance but preserves captured return selection");
    /* A consumed make survives in the guest but not in host key_down_count
     * after the original suspension reset. A later generic source reset alone
     * cannot reconstruct the required break from the reset device state. */
    mvdm_host_keymouse_test_begin();host_key_down(0x32);mvdm_host_keymouse_test_end();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(key_down_count[0x32]!=0);clear_buff_6805();
    Reset6805and8042();MVDM_HOST_KEYMOUSE_TEST_CHECK(!key_down_count[0x32]);
    RaiseAllDownKeys();MVDM_HOST_KEYMOUSE_TEST_CHECK(buff_6805_in_ptr==buff_6805_out_ptr);
    puts("PASS original suspend reset erases host held-key state before later release-all");
    MVDM_HOST_KEYMOUSE_TEST_CHECK(mvdm_host_keymouse_test_interrupts>0);
    for(i=0;i<BUFF_6805_VMAX;++i)add_to_6805_buff(0x21,0);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(free_6805_buff_size==0 && KbdHdwFull==BUFF_6805_VMAX);
    AddTo6805BuffImm(0xfa);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(free_6805_buff_size==0 && KbdHdwFull==BUFF_6805_VMAX);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(remove_from_6805_buff()==0xfa && free_6805_buff_size==0);
    MVDM_HOST_KEYMOUSE_TEST_CHECK(remove_from_6805_buff()==0x21 && free_6805_buff_size==1);
    clear_buff_6805();
    MVDM_HOST_KEYMOUSE_TEST_CHECK(free_6805_buff_size==BUFF_6805_VMAX);
    return 0;
}
