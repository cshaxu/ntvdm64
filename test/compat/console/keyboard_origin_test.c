/* Carrier tests only. Actual device metadata hooks and guest execution are
 * separate required gates; artificial slot values cannot prove wiring. */
#include "compat/include/mvdm_keyboard_history.h"
#include <stdio.h>
#include <string.h>
#define COMPAT_CONSOLE_TEST_CHECK(x) do { if(!(x)) { printf("FAIL line=%u: %s\n",(unsigned)__LINE__,#x);return 1;} } while(0)
int main(void)
{
    mvdm_keyboard_history state={0};unsigned index;
    COMPAT_CONSOLE_TEST_CHECK(!nt_keyboard_history.issued && !nt_keyboard_history.active && !nt_keyboard_history.dispatched);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&nt_keyboard_history,1) && nt_keyboard_history.issued==1);
    COMPAT_CONSOLE_TEST_CHECK(!state.issued);
    COMPAT_CONSOLE_TEST_CHECK(!mvdm_keyboard_history_begin(&state));
    for(index=0;index<3;++index)COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&state,1));
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_begin(&state) && state.active==1);
    COMPAT_CONSOLE_TEST_CHECK(!mvdm_keyboard_history_begin(&state) && state.active==1);
    state.device[511]=state.active;
    mvdm_keyboard_history_end(&state);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_begin(&state) && state.active==2);
    /* Ignored release: no device slot acquires this origin. */
    mvdm_keyboard_history_end(&state);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_begin(&state) && state.active==3);
    state.device[0]=state.device[1]=state.held[15]=state.active;
    mvdm_keyboard_history_end(&state);
    COMPAT_CONSOLE_TEST_CHECK(!mvdm_keyboard_history_begin(&state));
    compat_console_keyboard_history_select_begin(&state);
    compat_console_keyboard_history_select(&state,state.device[0]);
    compat_console_keyboard_history_select(&state,state.held[15]);
    compat_console_keyboard_history_select(&state,state.device[511]);
    compat_console_keyboard_history_select(&state,0);
    compat_console_keyboard_history_select(&state,4);
    COMPAT_CONSOLE_TEST_CHECK(state.count==2);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,1)==1);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,2)==3);
    COMPAT_CONSOLE_TEST_CHECK(!mvdm_keyboard_history_age(&state,0) && !mvdm_keyboard_history_age(&state,3));
    puts("PASS zero/many device expansion, deduplication and original history order");
    state.output=state.device[0];state.device[0]=0;
    compat_console_keyboard_history_select_begin(&state);
    compat_console_keyboard_history_select(&state,state.output);
    COMPAT_CONSOLE_TEST_CHECK(state.count==1 && mvdm_keyboard_history_age(&state,1)==1);
    state.output=0; /* Cleared slot cannot revive the most recent raw key. */
    compat_console_keyboard_history_select_begin(&state);
    compat_console_keyboard_history_select(&state,state.output);
    COMPAT_CONSOLE_TEST_CHECK(!state.count);
    puts("PASS modeled slot movement and unattributed output never select consumed history");
    state.output=2;state.prefix=1;
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_pending(&state,511,2,512,16,0,1)==2);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,1)==1 && mvdm_keyboard_history_age(&state,2)==3);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_pending(&state,511,2,512,16,1,1)==3);
    mvdm_keyboard_history_clear_ring(&state);
    COMPAT_CONSOLE_TEST_CHECK(state.count==3 && state.issued==3 && state.dispatched==3);
    COMPAT_CONSOLE_TEST_CHECK(!state.prefix && !state.device[511]);
    COMPAT_CONSOLE_TEST_CHECK(!mvdm_keyboard_history_pending(&state,0,0,512,0,0,0));
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_pending(&state,0,0,0,0,0,0)==UINT32_MAX);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_pending(&state,512,0,512,0,0,0)==UINT32_MAX);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_pending(&state,0,0,512,17,0,0)==UINT32_MAX);
    puts("PASS actual pending-slot selector, wrapped ring, held/prefix/output gates and reset-before-return");
    for(index=3;index<203;++index)COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&state,1));
    compat_console_keyboard_history_select_begin(&state);
    compat_console_keyboard_history_select(&state,3);
    compat_console_keyboard_history_select(&state,103);
    compat_console_keyboard_history_select(&state,104);
    compat_console_keyboard_history_select(&state,203);
    COMPAT_CONSOLE_TEST_CHECK(state.count==2);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,1)==1 && mvdm_keyboard_history_age(&state,2)==100);
    puts("PASS history wrap expires old origins instead of aliasing overwritten records");
    {
        memset(&state,0,sizeof(state));
        COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&state,3) && state.issued==3);
        compat_console_keyboard_history_select_begin(&state);
        compat_console_keyboard_history_select(&state,1);compat_console_keyboard_history_select(&state,2);
        compat_console_keyboard_history_select(&state,3);
        for(index=1;index<=3;index++)COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,index)==index);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&state,0));
        for(index=1;index<42;++index)COMPAT_CONSOLE_TEST_CHECK(compat_console_keyboard_history_record_batch(&state,3));
        COMPAT_CONSOLE_TEST_CHECK(state.issued==126);
        compat_console_keyboard_history_select_begin(&state);
        for(index=1;index<=126;++index)compat_console_keyboard_history_select(&state,index);
        COMPAT_CONSOLE_TEST_CHECK(state.count==100);
        for(index=1;index<=100;++index)
            COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,index)==index);
        state.issued=UINT64_MAX-1;
        mvdm_keyboard_history before=state;
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_keyboard_history_record_batch(&state,2));
        COMPAT_CONSOLE_TEST_CHECK(!memcmp(&state,&before,sizeof(state)));
    }
    puts("PASS normalized key batches, ring wrap and overflow refusal");
    memset(&state,0,sizeof(state));state.issued=UINT64_MAX;
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_keyboard_history_record_batch(&state,1) && state.issued==UINT64_MAX);
    compat_console_keyboard_history_select(&state,UINT64_MAX);
    COMPAT_CONSOLE_TEST_CHECK(mvdm_keyboard_history_age(&state,1)==1);
    memset(&state,0,sizeof(state));
    COMPAT_CONSOLE_TEST_CHECK(!state.count && !state.output && !state.active);
    puts("PASS serial overflow refusal and empty reset");
    return 0;
}
