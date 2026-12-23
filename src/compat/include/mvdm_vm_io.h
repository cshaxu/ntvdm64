#pragma once
#include "mvdm_vm_application.h"
#include "console_io.h"
typedef struct mvdm_vm_io mvdm_vm_io;
typedef struct mvdm_vm_input {HANDLE ready; SRWLOCK lock; uint32_t count; console_io_input keys[CONSOLE_IO_INPUT_CAPACITY];} mvdm_vm_input;
struct mvdm_vm_input_job {
    mvdm_vm_input_job *next;
    mvdm_vm_input *input;
    uint64_t token,generation;
    uint32_t vm;
    BOOL finishing;
    WORD pressed[256];
};
struct compat_console_endpoint;
typedef DWORD (*mvdm_vm_modal_fn)(struct compat_console_endpoint *,BOOL,DWORD);
void mvdm_vm_io_bind_modal(mvdm_vm_io *,mvdm_vm_modal_fn,struct compat_console_endpoint *);
DWORD mvdm_vm_input_return(mvdm_vm_input *,uint32_t,uint64_t);
DWORD mvdm_vm_io_create(ntvdm_vm_text *,mvdm_vm_continuation *,const char *,mvdm_vm_io **);
mvdm_vm_input *mvdm_vm_io_input(mvdm_vm_io *);
HANDLE mvdm_vm_io_ready(mvdm_vm_io *);
DWORD mvdm_vm_io_dispatch(mvdm_vm_io *,const HANDLE *,const console_io_request *,console_io_reply *);
void mvdm_vm_io_destroy(mvdm_vm_io *);
void mvdm_vm_io_finish(mvdm_vm_io *);
DWORD mvdm_vm_input_mouse(mvdm_vm_input *,const MOUSE_EVENT_RECORD *);
DWORD mvdm_vm_input_keys(mvdm_vm_input *,const KEY_EVENT_RECORD *,uint32_t);
DWORD mvdm_vm_input_bios_key_bop(mvdm_vm_rundown *,uint32_t,uint32_t,uint32_t);
DWORD mvdm_vm_input_mouse_bop(mvdm_vm_rundown *,uint32_t,uint32_t,uint32_t);
DWORD mvdm_vm_input_operation(mvdm_vm_input *,const console_io_request *,console_io_reply *);
