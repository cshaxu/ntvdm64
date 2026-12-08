%include "lfncmp95.asm"
segment _LDATA
    dd prepare_request, path_buffer, operation, volume_capacity
