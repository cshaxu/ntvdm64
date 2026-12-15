; Flat instruction fixtures expose test offsets without changing the release DDB.
bits 32
%ifndef RMM_TEST
org 200000h
%endif
%ifdef CORE_TEST
%define PDB_TEST 1
%include "w9xcore.asm"
%else
%macro vmm_call 1
 int 20h
 dd 10000h+%1
%endmacro
segment _LTEXT public align=16 class=CODE use32
segment _LDATA public align=16 class=DATA use32
%ifdef RMM_TEST
%include "rmm.asm"
%elifdef TSR_TEST
%include "ios.asm"
%else
%include "pdb.asm"
%endif
%endif
%ifdef RMM_TEST
    dd rmm_control,exec_int,view,list_return,owner_vm,old_exec
%endif
%ifdef TSR_TEST
dd observe,calls,previous,owned_table,ios_diagnostic,ios_control,table_seen,caller
%endif
%ifdef PDB_TEST
align 4
%ifdef CORE_TEST
dd control,cb_area,thread_handle,psp_service,diagnostic
%else
dd pdb_control,cb_area,thread_handle,psp_service,pdb_diagnostic
%endif
dd ready,fault,psp_calls,previous_psp,previous_area,previous_thread
dd int_registration,callback_registration,int2f_handler,application_callback
dd debug_input,display_pdbs,previous_debug_input,debug_calls,real_init,page_io,previous_io
%endif
