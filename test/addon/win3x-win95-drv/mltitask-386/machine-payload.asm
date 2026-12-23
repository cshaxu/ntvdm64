%include "mltitask.asm"
segment _LDATA
    dd api, vm_offset, vm_executable, vm_generation_low, vm_generation_high, vm_semaphore
    dd vm_waiting, irq_error, irq_descriptor, irq_serial_low, irq_serial_high, irq_count
    dd command_apply_work.screen_applied, command_apply_work.acknowledge
    dd control, notification_interrupt, command_apply_work, bios_return, mouse_restore, irq_handle
    dd vm_codepage, vm_mouse_saved, vm_mouse_shows, vm_mouse_mask, vm_mouse_address
    dd command_screen_apply, packed_cells
