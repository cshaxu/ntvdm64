#pragma once
#include "mvdm_vm_text_interface.h"
DWORD compat_vm_continuation_consume(uint64_t,uint32_t,compat_vm_completion *);
void compat_vm_continuation_retire(uint32_t,uint64_t);
DWORD compat_vm_continuation_read_io(uint64_t,uint32_t,uint64_t *,void *,uint32_t,uint32_t *);
DWORD compat_vm_continuation_ack_io(uint64_t,uint32_t,uint64_t,DWORD);
DWORD compat_vm_continuation_post_io(compat_vm_continuation *,const compat_vm_text_publication *,uint64_t *,HANDLE *);
DWORD compat_vm_continuation_finish_io(compat_vm_continuation *,uint64_t,DWORD);
