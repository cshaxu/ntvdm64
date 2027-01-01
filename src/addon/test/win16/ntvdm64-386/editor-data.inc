%ifdef EDITOR_PLAY_MCI
sequencer_ready: db W31_EDITOR_DEST,'\SEQ.RDY',0
audio_done: db W31_EDITOR_DEST,'\PLAY.END',0
%endif
%if EDITOR_BOOT9X
mv_indicator db 'Indicator',0
%ifdef EDITOR_VERSION
indicator_ticks times 3 dd 0
%else
mv_synced db '0'
%endif
indicator_ready db W31_EDITOR_DEST,'\PATCH\IND.BIN',0
prompts_ready db W31_EDITOR_DEST,'\PATCH\BOUND.BIN',0
pair_ready db W31_EDITOR_DEST,'\PATCH\PAIR.BIN',0
%endif
%if EDITOR_FRONTEND
frontend_request: times 4 dw 0
%if EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN
frontend_keys: times 8 dw 0
%endif
frontend_ack: dw 0
frontend_request_name: db W31_EDITOR_DEST,'\PATCH\MREQ.BIN',0
frontend_ack_name: db W31_EDITOR_DEST,'\PATCH\MACK0000.BIN',0
%endif
mouse_half_row: dw 0
mouse_rect: times 4 dw 0
mouse_point: times 2 dw 0
mouse_actual: times 2 dw 0
vmd_api: dd 0
vmd_version: dw 0
vmd_reply: times 50 db 0
vmd_query_error: dw 0
mouse_scroll: times 2 dw 0
mouse_delta: times 2 dw 0
mouse_extent: times 2 dw 0
%ifdef EDITOR_VERSION
mouse_receipt_name: db W31_EDITOR_DEST,'\PATCH\MOUSE0.BIN',0
mouse_receipt_digit: db '0'
%else
mouse_receipt_name: db W31_EDITOR_DEST,'\PATCH\MOUSE'
mouse_receipt_digit: db '0'
db '.BIN',0
%endif
timer_id: dw 0
timer_msg: times 18 db 0
completed_count: dd 0
wanted_count: dd 0
read_count: dw 0
editors_name: db W31_EDITOR_DEST,'\PATCH\EDITORS.BIN',0
readers_name: db W31_EDITOR_DEST,'\PATCH\READERS.BIN',0
%if DOSONLY
completion_name: db W31_EDITOR_DEST,'\PATCH\TOTAL.BIN',0
%else
completion_name: db W31_EDITOR_DEST,'\PATCH\DONE.BIN',0
%endif
input_api: dd 0
stamp: dw 0
active: dw 0
which: dw 0
prompt_text: times 15 db 0
title_a: dw 0
    db 'Prompt probe A',0
title_b: dw 0
    db 'Prompt probe B',0
%if !EDITOR_WINDOWS95
launch_a: db W31_EDITOR_DEST,'\PATCH\A.PIF',0
%endif
%if EDITOR_CHECK_SCREEN
%ifndef EDITOR_BATCH
%ifndef EDITOR_VERSION
prefix_a dw 0x1245,0x1e41,0x3920,0     ; EA and EB are real DOS editor batches
prefix_b dw 0x1245,0x3042,0x3920,0
%endif
ready_b db W31_EDITOR_DEST,'\PATCH\B.RDY',0
%endif
ready_a db W31_EDITOR_DEST,'\PATCH\A.RDY',0
start_a db W31_EDITOR_DEST,'\PATCH\A.RUN',0
start_b db W31_EDITOR_DEST,'\PATCH\B.RUN',0
return_a db W31_EDITOR_DEST,'\PATCH\A.END',0
return_b db W31_EDITOR_DEST,'\PATCH\B.END',0
%endif
%include W31_EDITOR_EVENTS
%if !EDITOR_WINDOWS95
menu_stage_name: db W31_EDITOR_DEST,'\PATCH\MENUSTG.BIN',0
%endif
%if EDITOR_GUEST_INPUT
production_buttons: dw 0
production_pending_button: dw 0
%endif
%if EDITOR_WINDOWS95 && MOUSE_MENU
mouse_hwnd: dw 0
mouse_class: times 64 db 0
%endif
%if EDITOR_DISMISS
welcome_title: db EDITOR_WELCOME_BYTES,0
%endif

%if EDITOR_WIN95_FILES || (EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X)
boot_prompt_0 db 'C:\WINDOWS\A.PIF',0
boot_prompt_1 db 'C:\WINDOWS\B.PIF',0
%endif
%if EDITOR_CHECK_SCREEN && EDITOR_BOOT9X
pair_a db 'C:\A.END',0
pair_b db 'C:\B.END',0
%endif
%if EDITOR_WIN95_FILES
exit_path db W31_EDITOR_DEST,'\PATCH\VMEXIT.BIN',0
exit_api dd 0
exit_phase dw 0
exit_samples times 10*12 db 0
lfn_command db 'C:\LFN\LFNTEST.EXE /lfn-smoke',0
lfn_done db 'C:\LFN\LFS.DON',0
%endif
