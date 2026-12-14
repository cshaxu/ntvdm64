%include "mltitask.asm"
segment _LDATA
    dd api, vm_offset, vm_executable, vm_generation_low, vm_generation_high, vm_semaphore
    dd vm_waiting, irq_error, irq_descriptor, irq_serial_low, irq_serial_high, irq_count
    dd command_apply_work.screen_applied, command_apply_work.acknowledge
