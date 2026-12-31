; Progman can appear before Explorer starts the registered input indicator.
; Yield until its window exists. The desktop observer owns the deadline.
.mv_indicator:
push ds
push word mv_indicator-data
push word 0
push word 0
api 2,50                         ; FindWindow
test ax,ax
%ifdef MV_WAIT_INDICATOR
jnz .mv_sync
api 1,29                         ; Yield
jmp .mv_indicator
%else
jz .mv_report
%endif
.mv_sync:
push ax
%ifmacro indicator_tick 1
indicator_tick 1
%endif
push word 0
push word 0
push word 0
push word 0
api 2,111                        ; SendMessage(WM_NULL)
%ifnmacro indicator_tick 1
mov byte [mv_synced-data],'1'
%endif
.mv_report:
