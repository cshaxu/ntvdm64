#pragma once
#include <stdint.h>
enum { MVDM_KEY_HISTORY_CAPACITY=100 };
typedef struct {
    uint64_t issued,dispatched,active,receipts[MVDM_KEY_HISTORY_CAPACITY];
    uint64_t device[512],held[16],output,prefix;
    unsigned char chosen[MVDM_KEY_HISTORY_CAPACITY];
    unsigned count;
} mvdm_keyboard_history;
extern mvdm_keyboard_history nt_keyboard_history;
int mvdm_keyboard_history_record_batch(mvdm_keyboard_history *,const uint64_t *,unsigned);
int mvdm_keyboard_history_record_receipt(mvdm_keyboard_history *,uint64_t);
int mvdm_keyboard_history_begin(mvdm_keyboard_history *);
void mvdm_keyboard_history_end(mvdm_keyboard_history *);
void mvdm_keyboard_history_clear_ring(mvdm_keyboard_history *);
void mvdm_keyboard_history_select_begin(mvdm_keyboard_history *);
void mvdm_keyboard_history_select(mvdm_keyboard_history *,uint64_t);
unsigned mvdm_keyboard_history_selected(const mvdm_keyboard_history *);
unsigned mvdm_keyboard_history_age(const mvdm_keyboard_history *,unsigned);
uint64_t mvdm_keyboard_history_receipt(const mvdm_keyboard_history *,unsigned);
unsigned mvdm_keyboard_history_live(const mvdm_keyboard_history *,uint64_t *);
unsigned mvdm_keyboard_history_pending(mvdm_keyboard_history *,unsigned,unsigned,unsigned,unsigned,int,int);
