%include "lfncmp95.asm"
segment _LDATA
    dd prepare_request, path_buffer, operation, volume_capacity
    dd exec_pm, previous_pm, last_ax, last_cf
