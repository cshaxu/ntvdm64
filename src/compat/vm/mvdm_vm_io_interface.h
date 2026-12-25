#pragma once
#include "mvdm_vm_application_interface.h"
#include "../console/console_io_interface.h"
typedef struct compat_vm_io compat_vm_io;
typedef struct compat_vm_input {HANDLE ready; SRWLOCK lock; uint32_t count; compat_console_io_input keys[COMPAT_CONSOLE_IO_INPUT_CAPACITY];} compat_vm_input;
struct compat_vm_input_job {
    compat_vm_input_job *next;
    compat_vm_input *input;
    uint64_t token,generation;
    uint32_t vm;
    BOOL finishing;
    WORD pressed[256];
};
struct compat_console_endpoint;
typedef DWORD (*compat_vm_modal_fn)(struct compat_console_endpoint *,BOOL,DWORD);
void compat_vm_io_bind_modal(compat_vm_io *,compat_vm_modal_fn,struct compat_console_endpoint *);
DWORD compat_vm_input_return(compat_vm_input *,uint32_t,uint64_t);
DWORD compat_vm_io_create(compat_vm_text *,compat_vm_continuation *,const char *,compat_vm_io **);
compat_vm_input *compat_vm_io_input(compat_vm_io *);
HANDLE compat_vm_io_ready(compat_vm_io *);
DWORD compat_vm_io_dispatch(compat_vm_io *,const HANDLE *,const compat_console_io_request *,compat_console_io_reply *);
void compat_vm_io_destroy(compat_vm_io *);
void compat_vm_io_finish(compat_vm_io *);
DWORD compat_vm_input_mouse(compat_vm_input *,const MOUSE_EVENT_RECORD *);
DWORD compat_vm_input_keys(compat_vm_input *,const KEY_EVENT_RECORD *,uint32_t);
DWORD compat_vm_input_bios_key_bop(compat_vm_rundown *,uint32_t,uint32_t,uint32_t);
DWORD compat_vm_input_mouse_bop(compat_vm_rundown *,uint32_t,uint32_t,uint32_t);
DWORD compat_vm_input_operation(compat_vm_input *,const compat_console_io_request *,compat_console_io_reply *);
