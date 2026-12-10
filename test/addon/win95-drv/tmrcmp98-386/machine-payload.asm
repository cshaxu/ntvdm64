%include "tmrcmp98.asm"
segment _LDATA
dd control,clock_hook,stats,anchor_low,register_ptr,read_ptr,unregister_ptr,bridge16,bridge_end
