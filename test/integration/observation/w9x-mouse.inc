; Win16 USER witness for real frontend input. Included in both NE segments.
%ifndef MOUSE_ACTIONS_DEFINED
%define MOUSE_ACTIONS_DEFINED
%macro sample 3
%%wait:
    api 1,29                     ; Yield
    push word 1
    api 2,249                    ; GetAsyncKeyState(VK_LBUTTON)
    and ax,8000h
    cmp ax,%2
    jne %%wait
    mov [mouse_state-data+4],ax
    push ds
    push word mouse_state-data
    api 2,17                     ; GetCursorPos
%if %3
    mov eax,[mouse_state-data]
    cmp eax,[initial-data]
    je %%wait
%else
    mov eax,[mouse_state-data]
    mov [initial-data],eax
%endif
    push ds
    push word %1-data
    push word 0
    api 1,83
    cmp ax,-1
    je fatal
    mov [file-data],ax
    push ax
    push ds
    push word mouse_state-data
    push word 6
    api 1,86
    cmp ax,6
    jne fatal
    push word [file-data]
    api 1,81
%endmacro
%include "w9x-indicator.inc"
sample before,0,0
sample pressed,8000h,1
sample released,0,1
; Keep the original transition receipts. Exercise a responsive desktop after
; release for the same five guest seconds used by the audio fixture.
api 2,13                         ; GetTickCount
mov [release_tick-data],ax
.settle:
api 1,29                         ; Yield
api 2,13
sub ax,[release_tick-data]
cmp ax,5000
jb .settle
push ds
push word class_name-data
push word 0
push word 0
api 2,50                         ; FindWindow("Progman", NULL)
cmp ax,[hwnd-data]
jne fatal
push ax
push word 0
push word 0
push word 0
push word 0
api 2,111                        ; SendMessage(WM_NULL)
%else
release_tick: dw 0
mv_indicator db 'Indicator',0
mv_synced db '0'
initial: dd 0
mouse_state: times 3 dw 0
before: db W31_INSTALL,'\PATCH\MREADY.BIN',0
pressed: db W31_INSTALL,'\PATCH\MDOWN.BIN',0
released: db W31_INSTALL,'\PATCH\MUP.BIN',0
%endif
