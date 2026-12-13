/* Carrier tests only. Actual device metadata hooks and guest execution are
 * separate required gates; artificial slot values cannot prove wiring. */
#include "compat/include/mvdm_keyboard_history.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { printf("FAIL line=%u: %s\n",(unsigned)__LINE__,#x);return 1;} } while(0)
int main(void)
{
    mvdm_keyboard_history state={0};unsigned index;
    CHECK(!nt_keyboard_history.issued && !nt_keyboard_history.active && !nt_keyboard_history.dispatched);
    CHECK(mvdm_keyboard_history_record_receipt(&nt_keyboard_history,42) && nt_keyboard_history.issued==1);
    CHECK(!state.issued);
    CHECK(!mvdm_keyboard_history_begin(&state));
    for(index=0;index<3;++index)CHECK(mvdm_keyboard_history_record_receipt(&state,0));
    CHECK(mvdm_keyboard_history_begin(&state) && state.active==1);
    CHECK(!mvdm_keyboard_history_begin(&state) && state.active==1);
    state.device[511]=state.active;
    mvdm_keyboard_history_end(&state);
    CHECK(mvdm_keyboard_history_begin(&state) && state.active==2);
    /* Ignored release: no device slot acquires this origin. */
    mvdm_keyboard_history_end(&state);
    CHECK(mvdm_keyboard_history_begin(&state) && state.active==3);
    state.device[0]=state.device[1]=state.held[15]=state.active;
    mvdm_keyboard_history_end(&state);
    CHECK(!mvdm_keyboard_history_begin(&state));
    mvdm_keyboard_history_select_begin(&state);
    mvdm_keyboard_history_select(&state,state.device[0]);
    mvdm_keyboard_history_select(&state,state.held[15]);
    mvdm_keyboard_history_select(&state,state.device[511]);
    mvdm_keyboard_history_select(&state,0);
    mvdm_keyboard_history_select(&state,4);
    CHECK(mvdm_keyboard_history_selected(&state)==2);
    CHECK(mvdm_keyboard_history_age(&state,1)==1);
    CHECK(mvdm_keyboard_history_age(&state,2)==3);
    CHECK(!mvdm_keyboard_history_age(&state,0) && !mvdm_keyboard_history_age(&state,3));
    puts("PASS zero/many device expansion, deduplication and original history order");
    state.translated=state.device[0];state.device[0]=0;
    state.output=state.translated;state.translated=0;
    mvdm_keyboard_history_select_begin(&state);
    mvdm_keyboard_history_select(&state,state.output);
    CHECK(mvdm_keyboard_history_selected(&state)==1 && mvdm_keyboard_history_age(&state,1)==1);
    state.output=0; /* Cleared slot cannot revive the most recent raw key. */
    mvdm_keyboard_history_select_begin(&state);
    mvdm_keyboard_history_select(&state,state.output);
    CHECK(!mvdm_keyboard_history_selected(&state));
    puts("PASS modeled slot movement and unattributed output never select consumed history");
    state.output=2;state.prefix=1;
    CHECK(mvdm_keyboard_history_pending(&state,511,2,512,16,0,1)==2);
    CHECK(mvdm_keyboard_history_age(&state,1)==1 && mvdm_keyboard_history_age(&state,2)==3);
    CHECK(mvdm_keyboard_history_pending(&state,511,2,512,16,1,1)==3);
    mvdm_keyboard_history_clear_ring(&state);
    CHECK(mvdm_keyboard_history_selected(&state)==3 && state.issued==3 && state.dispatched==3);
    CHECK(!state.prefix && !state.device[511]);
    CHECK(!mvdm_keyboard_history_pending(&state,0,0,512,0,0,0));
    CHECK(mvdm_keyboard_history_pending(&state,0,0,0,0,0,0)==UINT32_MAX);
    CHECK(mvdm_keyboard_history_pending(&state,512,0,512,0,0,0)==UINT32_MAX);
    CHECK(mvdm_keyboard_history_pending(&state,0,0,512,17,0,0)==UINT32_MAX);
    puts("PASS actual pending-slot selector, wrapped ring, held/prefix/output gates and reset-before-return");
    for(index=3;index<203;++index)CHECK(mvdm_keyboard_history_record_receipt(&state,0));
    mvdm_keyboard_history_select_begin(&state);
    mvdm_keyboard_history_select(&state,3);
    mvdm_keyboard_history_select(&state,103);
    mvdm_keyboard_history_select(&state,104);
    mvdm_keyboard_history_select(&state,203);
    CHECK(mvdm_keyboard_history_selected(&state)==2);
    CHECK(mvdm_keyboard_history_age(&state,1)==1 && mvdm_keyboard_history_age(&state,2)==100);
    puts("PASS history wrap expires old origins instead of aliasing overwritten records");
    memset(&state,0,sizeof(state));
    for(index=0;index<203;++index)
        CHECK(mvdm_keyboard_history_record_receipt(&state,(uint64_t)index+1000));
    mvdm_keyboard_history_select_begin(&state);
    mvdm_keyboard_history_select(&state,3); /* expired, even if slot reused */
    mvdm_keyboard_history_select(&state,104);
    mvdm_keyboard_history_select(&state,203);
    CHECK(mvdm_keyboard_history_selected(&state)==2);
    CHECK(mvdm_keyboard_history_receipt(&state,1)==1202);
    CHECK(mvdm_keyboard_history_receipt(&state,2)==1103);
    {
        uint64_t live[MVDM_KEY_HISTORY_CAPACITY];
        CHECK(mvdm_keyboard_history_live(&state,live)==100);
        CHECK(live[0]==1103 && live[99]==1202);
    }
    CHECK(!mvdm_keyboard_history_receipt(&state,3));
    mvdm_keyboard_history_clear_ring(&state);
    CHECK(mvdm_keyboard_history_receipt(&state,1)==1202 &&
        mvdm_keyboard_history_receipt(&state,2)==1103);
    CHECK(mvdm_keyboard_history_record_receipt(&state,0));
    mvdm_keyboard_history_select_begin(&state);mvdm_keyboard_history_select(&state,204);
    CHECK(!mvdm_keyboard_history_receipt(&state,1)); /* ordinary synthetic input */
    puts("PASS distinct receipts survive selection and device reset; wrap rejects overwritten origins");
    {
        const uint64_t batch[]={101,0,103};
        memset(&state,0,sizeof(state));
        CHECK(mvdm_keyboard_history_record_batch(&state,batch,3) && state.issued==3);
        mvdm_keyboard_history_select_begin(&state);
        mvdm_keyboard_history_select(&state,1);mvdm_keyboard_history_select(&state,2);
        mvdm_keyboard_history_select(&state,3);
        CHECK(mvdm_keyboard_history_receipt(&state,1)==103 &&
            mvdm_keyboard_history_receipt(&state,2)==0 &&
            mvdm_keyboard_history_receipt(&state,3)==101);
        CHECK(mvdm_keyboard_history_record_batch(&state,NULL,0));
        CHECK(!mvdm_keyboard_history_record_batch(&state,NULL,1));
        for(index=1;index<42;++index)CHECK(mvdm_keyboard_history_record_batch(&state,batch,3));
        CHECK(state.issued==126);
        mvdm_keyboard_history_select_begin(&state);
        for(index=1;index<=126;++index)mvdm_keyboard_history_select(&state,index);
        CHECK(mvdm_keyboard_history_selected(&state)==100);
        for(index=1;index<=100;++index)
            CHECK(mvdm_keyboard_history_receipt(&state,index)==batch[(126-index)%3]);
        state.issued=UINT64_MAX-1;
        mvdm_keyboard_history before=state;
        CHECK(!mvdm_keyboard_history_record_batch(&state,batch,2));
        CHECK(!memcmp(&state,&before,sizeof(state)));
    }
    puts("PASS normalized receipt batches, ring wrap and overflow refusal");
    memset(&state,0,sizeof(state));state.issued=UINT64_MAX;
    CHECK(!mvdm_keyboard_history_record_receipt(&state,0) && state.issued==UINT64_MAX);
    mvdm_keyboard_history_select(&state,UINT64_MAX);
    CHECK(mvdm_keyboard_history_age(&state,1)==1);
    memset(&state,0,sizeof(state));
    CHECK(!mvdm_keyboard_history_selected(&state) && !state.output && !state.active);
    puts("PASS serial overflow refusal and empty reset");
    return 0;
}
