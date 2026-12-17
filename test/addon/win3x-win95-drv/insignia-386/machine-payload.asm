%include "insignia.asm"
segment _LDATA
    dd control, mouse_broadcast, vm_offset, mouse_segment, real_init, insignia_ddb
