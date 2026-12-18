#include "include/mvdm_cpu_access.h"
#include "include/mvdm_vm_wake.h"
#include "include/mvdm_vm_notification.h"
#include <string.h>

typedef struct vm_entry {
    struct vm_entry *next;
    mvdm_vm_wake_identity identity;
    console_io_input *input;
    uint32_t input_head, input_count;
} vm_entry;
typedef struct mvdm_vm_wake_entry {
    struct mvdm_vm_wake_entry *next;
    mvdm_vm_wake_identity identity;
} wake_entry;
static vm_entry *vms;
static wake_entry *first, **tail = &first;

static vm_entry **find_vm(uint32_t vm)
{
    vm_entry **p;
    for (p = &vms; *p && (*p)->identity.vm != vm; p = &(*p)->next) {}
    return p;
}

uint32_t mvdm_vm_wake_register(uint32_t vm, uint64_t generation)
{
    vm_entry *entry;
    DWORD error = ERROR_SUCCESS;
    if (!vm || !generation) return ERROR_INVALID_PARAMETER;
    entry = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*entry));
    if (!entry) return ERROR_NOT_ENOUGH_MEMORY;
    entry->identity.vm = vm;
    entry->identity.generation = generation;
    mvdm_cpu_access_current()->ica_lock();
    error = mvdm_vm_notification_snapshot(NULL);
    if (!error) {
        if (*find_vm(vm)) error = ERROR_ALREADY_EXISTS;
        else { entry->next = vms; vms = entry; entry = NULL; }
    }
    mvdm_cpu_access_current()->ica_unlock();
    if (entry) HeapFree(GetProcessHeap(), 0, entry);
    return error;
}

uint32_t mvdm_vm_wake_retire(uint32_t vm, uint64_t generation)
{
    vm_entry **found, *entry = NULL;
    wake_entry **p;
    DWORD error = ERROR_NOT_FOUND;
    mvdm_cpu_access_current()->ica_lock();
    found = find_vm(vm);
    if (*found && (*found)->identity.generation == generation) {
        entry = *found;
        *found = entry->next;
        error = ERROR_SUCCESS;
        for (p = &first; *p;) {
            wake_entry *wake = *p;
            if (wake->identity.vm == vm && wake->identity.generation == generation) {
                *p = wake->next;
                HeapFree(GetProcessHeap(), 0, wake);
            } else p = &wake->next;
        }
        tail = p;
    }
    mvdm_cpu_access_current()->ica_unlock();
    if (entry) {
        if (entry->input) HeapFree(GetProcessHeap(), 0, entry->input);
        HeapFree(GetProcessHeap(), 0, entry);
    }
    return error;
}

uint32_t mvdm_vm_wake_lookup(uint32_t vm, mvdm_vm_wake_identity *identity)
{
    vm_entry *entry;
    if (!identity) return ERROR_INVALID_PARAMETER;
    ZeroMemory(identity, sizeof(*identity));
    entry = *find_vm(vm);
    if (entry) *identity = entry->identity;
    return entry ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

wake_entry *mvdm_vm_wake_reserve(void)
{
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(wake_entry));
}

void mvdm_vm_wake_discard(wake_entry *wake)
{
    if (wake) HeapFree(GetProcessHeap(), 0, wake);
}

uint32_t mvdm_vm_wake_post(wake_entry *wake, uint32_t vm, uint64_t generation)
{
    vm_entry **found;
    DWORD error = ERROR_NOT_FOUND;
    wake->identity.vm = vm;
    wake->identity.generation = generation;
    found = find_vm(vm);
    if (*found && (*found)->identity.generation == generation) {
        /* Posting only raises a CCPU interrupt flag; guest code cannot run
         * inside this native call or before the ICA lock is released. */
        error = mvdm_vm_notification_post();
        if (!error) { *tail = wake; tail = &wake->next; }
    }
    return error;
}

uint32_t mvdm_vm_wake_publish(uint32_t vm, uint64_t generation)
{
    wake_entry *wake = mvdm_vm_wake_reserve();
    DWORD error;
    if (!wake) return ERROR_NOT_ENOUGH_MEMORY;
    error = mvdm_vm_wake_post(wake, vm, generation);
    if (error) mvdm_vm_wake_discard(wake);
    return error;
}

uint32_t mvdm_vm_wake_take(mvdm_vm_wake_identity *identity)
{
    wake_entry *wake;
    if (!identity) return ERROR_INVALID_PARAMETER;
    ZeroMemory(identity, sizeof(*identity));
    mvdm_cpu_access_current()->ica_lock();
    wake = first;
    if (wake) {
        first = wake->next;
        if (!first) tail = &first;
        *identity = wake->identity;
    }
    mvdm_cpu_access_current()->ica_unlock();
    if (!wake) return ERROR_NO_MORE_ITEMS;
    HeapFree(GetProcessHeap(), 0, wake);
    return ERROR_SUCCESS;
}

uint32_t mvdm_vm_wake_return_input(uint32_t vm, uint64_t generation,
    const console_io_input *keys, uint32_t count)
{
    vm_entry *entry;
    console_io_input *copy;
    DWORD error = ERROR_NOT_FOUND;
    if (!vm || !generation || (count && !keys)) return ERROR_INVALID_PARAMETER;
    mvdm_cpu_access_current()->ica_lock();
    entry = *find_vm(vm);
    if (entry && entry->identity.generation == generation) {
        error = ERROR_SUCCESS;
        if (count) {
            if (count > UINT32_MAX - entry->input_count ||
                count > SIZE_MAX / sizeof(*copy) - entry->input_count)
                error = ERROR_ARITHMETIC_OVERFLOW;
            else if (!(copy = HeapAlloc(GetProcessHeap(), 0,
                ((size_t)entry->input_count + count) * sizeof(*copy))))
                error = ERROR_NOT_ENOUGH_MEMORY;
            else {
                if (entry->input_count)
                    memcpy(copy, entry->input + entry->input_head,
                        entry->input_count * sizeof(*copy));
                memcpy(copy + entry->input_count, keys, count * sizeof(*copy));
                if (entry->input) HeapFree(GetProcessHeap(), 0, entry->input);
                entry->input = copy;
                entry->input_head = 0;
                entry->input_count += count;
            }
        }
    }
    mvdm_cpu_access_current()->ica_unlock();
    return error;
}

uint32_t mvdm_vm_wake_read_input(uint32_t vm, uint64_t generation,
    console_io_input *key, int consume)
{
    vm_entry *entry;
    if (!vm || !generation || !key) return ERROR_INVALID_PARAMETER;
    entry = *find_vm(vm);
    if (!entry || entry->identity.generation != generation) return ERROR_NOT_FOUND;
    if (!entry->input_count) return ERROR_NO_MORE_ITEMS;
    *key = entry->input[entry->input_head];
    if (consume) {
        ++entry->input_head;
        if (!--entry->input_count) {
            HeapFree(GetProcessHeap(), 0, entry->input);
            entry->input = NULL;
            entry->input_head = 0;
        }
    }
    return ERROR_SUCCESS;
}

void mvdm_vm_wake_reset(void)
{
    mvdm_cpu_access_current()->ica_lock();
    while (first) {
        wake_entry *next = first->next;
        HeapFree(GetProcessHeap(), 0, first);
        first = next;
    }
    tail = &first;
    while (vms) {
        vm_entry *next = vms->next;
        if (vms->input) HeapFree(GetProcessHeap(), 0, vms->input);
        HeapFree(GetProcessHeap(), 0, vms);
        vms = next;
    }
    mvdm_cpu_access_current()->ica_unlock();
}
