#include "compat/include/mvdm_keyboard_history.h"
#include <string.h>
typedef mvdm_keyboard_history History;
History nt_keyboard_history;
enum { capacity=MVDM_KEY_HISTORY_CAPACITY };
int mvdm_keyboard_history_record_batch(History *log,unsigned n){
    if(n>UINT64_MAX-log->issued)return 0;
    log->issued+=n;
    return 1;
}
int mvdm_keyboard_history_begin(History *log){
    if(log->active || log->issued==log->dispatched)return 0;
    log->dispatched++;log->active=log->dispatched;
    return 1;
}
void mvdm_keyboard_history_end(History *log){log->active=0;}
void mvdm_keyboard_history_clear_ring(History *log){log->prefix=0;memset(log->device,0,sizeof log->device);}
void mvdm_keyboard_history_select_begin(History *log){log->count=0;memset(log->chosen,0,sizeof log->chosen);}
void mvdm_keyboard_history_select(History *log,uint64_t id){
    uint64_t index=log->issued-id;
    if(!id || index>=capacity || log->chosen[index])return;
    log->count++;log->chosen[index]=1;
}
unsigned mvdm_keyboard_history_age(const History *log,unsigned rank){
    if(!rank || rank>log->count)return 0;
    for(unsigned age=1;age<=capacity;age++)if(log->chosen[age-1] && --rank==0)return age;
    return 0;
}
unsigned mvdm_keyboard_history_pending(History *log,unsigned start,unsigned end,unsigned size,unsigned held,int output,int prefix){
    mvdm_keyboard_history_select_begin(log);
    if(start>=size || end>=size || size>512 || held>16)return UINT32_MAX;
    if(prefix)mvdm_keyboard_history_select(log,log->prefix);
    if(output)mvdm_keyboard_history_select(log,log->output);
    while(held)mvdm_keyboard_history_select(log,log->held[--held]);
    while(start!=end){mvdm_keyboard_history_select(log,log->device[start]);start=(start+1)%size;}
    return log->count;
}
