#pragma once
#include <windows.h>
#include <stdint.h>
typedef struct mvdm_vm_continuation mvdm_vm_continuation;
typedef struct ntvdm_vm_text ntvdm_vm_text;
typedef struct {uint32_t error,exit_code,reentry;} mvdm_vm_completion;
typedef struct mvdm_vm_input_job mvdm_vm_input_job;
typedef struct mvdm_vm_rundown {
    SRWLOCK lock;
    CONDITION_VARIABLE changed;
    mvdm_vm_input_job *jobs;
    ULONG active;
    BOOL closing;
} mvdm_vm_rundown;
HANDLE mvdm_vm_continuation_invalidated(mvdm_vm_continuation *);
uint32_t mvdm_vm_continuation_begin(uint32_t,uint64_t *,mvdm_vm_continuation **);
uint32_t mvdm_vm_continuation_complete(mvdm_vm_continuation *,const mvdm_vm_completion *);
uint64_t mvdm_vm_continuation_generation(const mvdm_vm_continuation *);
void mvdm_vm_continuation_release(mvdm_vm_continuation *);
void mvdm_vm_continuation_abandon(mvdm_vm_continuation *);
DWORD mvdm_vm_rundown_close(mvdm_vm_rundown *,BOOL);
void ntvdm_vm_text_destroy(ntvdm_vm_text *);
