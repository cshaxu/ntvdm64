%include "pehook16.asm"
section .unit follows=.names align=1 vstart=0
    dw image_kind-entry,code_file,code_size,data_file,data_size,target-data_start
    dw launch_selected_pe-entry,cmd_launcher-data_start
    dw selected_path-entry,argument-data_start
    dw observe-entry,owner-entry,previous-entry,busy-entry
