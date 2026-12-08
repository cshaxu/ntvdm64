%include "mltitask.asm"
segment _LDATA
    dd api, vm_offset, vm_executable, vm_generation_low, vm_generation_high, vm_semaphore
