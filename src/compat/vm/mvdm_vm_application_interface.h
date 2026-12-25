#pragma once
#include <windows.h>
#include <stdint.h>
typedef struct compat_vm_continuation compat_vm_continuation;
typedef struct compat_vm_text compat_vm_text;
typedef struct {uint32_t error,exit_code,reentry;} compat_vm_completion;
typedef struct compat_vm_input_job compat_vm_input_job;
typedef struct compat_vm_rundown {
    SRWLOCK lock;
    CONDITION_VARIABLE changed;
    compat_vm_input_job *jobs;
    ULONG active;
    BOOL closing;
} compat_vm_rundown;
HANDLE compat_vm_continuation_invalidated(compat_vm_continuation *);
uint32_t compat_vm_continuation_begin(uint32_t,uint64_t *,compat_vm_continuation **);
uint32_t compat_vm_continuation_complete(compat_vm_continuation *,const compat_vm_completion *);
uint64_t compat_vm_continuation_generation(const compat_vm_continuation *);
void compat_vm_continuation_release(compat_vm_continuation *);
void compat_vm_continuation_abandon(compat_vm_continuation *);
DWORD compat_vm_rundown_close(compat_vm_rundown *);
void compat_vm_text_destroy(compat_vm_text *);
