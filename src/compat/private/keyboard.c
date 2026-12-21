#include <string.h>
#include "compat/include/mvdm_keyboard_history.h"
typedef mvdm_keyboard_history history;
history nt_keyboard_history;
enum { cap=MVDM_KEY_HISTORY_CAPACITY };

int mvdm_keyboard_history_record_batch(history *h,const uint64_t *receipts,unsigned count)
{
    if ((count && !receipts) || UINT64_MAX-h->issued<count) return 0;
    for (unsigned i=0;i<count;i++) h->receipts[h->issued++%cap]=receipts[i];
    return 1;
}
int mvdm_keyboard_history_record_receipt(history *h,uint64_t receipt)
{ return mvdm_keyboard_history_record_batch(h,&receipt,1); }
int mvdm_keyboard_history_begin(history *h)
{
    if (h->active || h->dispatched==h->issued) return 0;
    h->active=++h->dispatched;
    return 1;
}
void mvdm_keyboard_history_end(history *h) { h->active=0; }
void mvdm_keyboard_history_clear_ring(history *h)
{
    memset(h->device,0,sizeof(h->device));
    /* The 8042 output latch and held events outlive a 6805 ring clear. */
    h->prefix=0;
}
void mvdm_keyboard_history_select_begin(history *h)
{ memset(h->chosen,0,sizeof(h->chosen)); h->count=0; }
void mvdm_keyboard_history_select(history *h,uint64_t seq)
{
    uint64_t age=h->issued-seq;
    if (seq && age<cap && !h->chosen[age]) { h->chosen[age]=1; ++h->count; }
}
unsigned mvdm_keyboard_history_selected(const history *h) { return h->count; }
unsigned mvdm_keyboard_history_age(const history *h,unsigned n)
{
    if (n&&n<=h->count) for(unsigned i=0;i<cap;i++) if(h->chosen[i] && !--n) return i+1;
    return 0;
}
uint64_t mvdm_keyboard_history_receipt(const history *h,unsigned n)
{
    unsigned age=mvdm_keyboard_history_age(h,n);
    return age ? h->receipts[(h->issued-age)%cap] : 0;
}
unsigned mvdm_keyboard_history_live(const history *h,uint64_t *out)
{
    unsigned count=0;
    for(uint64_t i=h->issued>cap?h->issued-cap:0;i<h->issued;i++)
        if(h->receipts[i%cap])out[count++]=h->receipts[i%cap];
    return count;
}
unsigned mvdm_keyboard_history_pending(history *h,unsigned first,unsigned last,unsigned size,unsigned held,int output,int prefix)
{
    mvdm_keyboard_history_select_begin(h);
    if (!size || size>512 || first>=size || last>=size || held>16) return UINT32_MAX;
    for(;first!=last;first=(first+1)%size) mvdm_keyboard_history_select(h,h->device[first]);
    for(unsigned i=0;i<held;i++) mvdm_keyboard_history_select(h,h->held[i]);
    if(output)mvdm_keyboard_history_select(h,h->output);
    if(prefix)mvdm_keyboard_history_select(h,h->prefix);
    return h->count;
}
