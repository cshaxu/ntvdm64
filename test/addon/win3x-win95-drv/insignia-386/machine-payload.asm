%include "insignia.asm"
segment _LDATA
    dd control, real_init, insignia_ddb
