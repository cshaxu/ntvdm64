#ifndef MVDM_VM_WAKE_H
#define MVDM_VM_WAKE_H
#include <stdint.h>
#include "compat/include/console_io.h"
typedef struct {
    uint32_t vm;
    uint64_t generation;
} mvdm_vm_wake_identity;
/* CCPU publishes VMM identity/lifetime; host producers publish wake records.
 * No guest pointer, RPC, VMM call or blocking wait crosses this boundary.
 * Registration requires an open notification session. Owner stops producers
 * before reset; ICA serializes queue and doorbell. */
uint32_t mvdm_vm_wake_register(uint32_t vm, uint64_t generation);
/* Caller holds ICA for lookup and publish through the entire transaction. */
uint32_t mvdm_vm_wake_lookup(uint32_t vm, mvdm_vm_wake_identity *identity);
uint32_t mvdm_vm_wake_retire(uint32_t vm, uint64_t generation);
/* Under ICA, successful posting transfers the reservation to the queue. */
typedef struct mvdm_vm_wake_entry mvdm_vm_wake_entry;
mvdm_vm_wake_entry *mvdm_vm_wake_reserve(void);
void mvdm_vm_wake_discard(mvdm_vm_wake_entry *wake);
uint32_t mvdm_vm_wake_post(mvdm_vm_wake_entry *wake, uint32_t vm, uint64_t generation);
uint32_t mvdm_vm_wake_publish(uint32_t vm, uint64_t generation);
uint32_t mvdm_vm_wake_take(mvdm_vm_wake_identity *identity);
/* Unread records outlive command completion, but never their exact VM.
 * Append copies atomically. Hold ICA through peek, conversion and consume. */
uint32_t mvdm_vm_wake_return_input(uint32_t vm, uint64_t generation,
    const console_io_input *keys, uint32_t count);
uint32_t mvdm_vm_wake_read_input(uint32_t vm, uint64_t generation,
    console_io_input *key, int consume);
void mvdm_vm_wake_reset(void);
#endif
