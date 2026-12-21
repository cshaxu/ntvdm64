#pragma once
#include "mvdm_vm_text.h"
DWORD mvdm_vm_continuation_consume(uint64_t,uint32_t,mvdm_vm_completion *);
void mvdm_vm_continuation_retire(uint32_t,uint64_t);
DWORD mvdm_vm_continuation_read_io(uint64_t,uint32_t,uint64_t *,void *,uint32_t,uint32_t *);
DWORD mvdm_vm_continuation_ack_io(uint64_t,uint32_t,uint64_t,DWORD);
DWORD mvdm_vm_continuation_post_io(mvdm_vm_continuation *,const ntvdm_vm_text_publication *,uint64_t *,HANDLE *);
DWORD mvdm_vm_continuation_finish_io(mvdm_vm_continuation *,uint64_t,DWORD);
