; Independent Win16 test helper: acknowledge only the known sequencer warning.
; Never alter MIDI mapping or the dialog's "don't display" checkbox.
%macro warning_actions 0
 push ds
 push word warning_log-data
 push word 0
 api 1,83
 cmp ax,-1
 je fatal
 mov [warning_file-data],ax
 api 2,13
 mov [warning_tick-data],ax
%%again:
 api 1,29
 api 2,13
 sub ax,[warning_tick-data]
 cmp ax,30000
 jae %%done
 push ds
 push word warning_end-data
 push word 0
 api 1,85
 cmp ax,-1
 je %%find
 push ax
 api 1,81
 jmp %%done
%%find:
 push ds
 push word warning_class-data
 push ds
 push word warning_title-data
 api 2,50
 test ax,ax
 jnz %%present
 mov word [warning_last-data],0
 jmp %%again
%%present:
 cmp ax,[warning_last-data]
 je %%again
 mov [warning_dialog-data],ax
 push ax
 push word 5                     ; GW_CHILD
 api 2,262
%%child:
 test ax,ax
 jz %%again
 mov [warning_child-data],ax
 mov byte [warning_buffer-data],0
 push ax
 push ds
 push word warning_buffer-data
 push word 128
 api 2,36                       ; GetWindowText
 mov si,warning_text-data
 mov di,warning_buffer-data
 call %%match
 test ax,ax
 jnz %%button
 push word [warning_child-data]
 push word 2                    ; GW_HWNDNEXT
 api 2,262
 jmp %%child
%%button:
 push word [warning_dialog-data]
 push word 1                    ; IDOK
 api 2,91
 test ax,ax
 jz %%again
 mov [warning_child-data],ax
 push ax
 api 2,35                       ; IsWindowEnabled
 test ax,ax
 jz %%again
 push word [warning_child-data]
 push ds
 push word warning_buffer-data
 push word 128
 api 2,36
 mov si,warning_ok-data
 mov di,warning_buffer-data
 call %%match
 test ax,ax
 jz %%again
 push word [warning_dialog-data]
 push word 0111h                ; WM_COMMAND / IDOK / BN_CLICKED
 push word 1
 push word 0
 push word [warning_child-data]
 api 2,110                      ; PostMessage; modal owner processes its button
 test ax,ax
 jz %%again
 mov ax,[warning_dialog-data]
 mov [warning_last-data],ax
 push word [warning_file-data]
 push ds
 push word warning_dialog-data
 push word 2
 api 1,86
 jmp %%again
%%match:
 ; Resource line wrapping/whitespace is immaterial; all text must match.
 mov al,[di]
 inc di
 test al,al
 jz %%compare
 cmp al,32
 jbe %%match
%%compare:
 cmp al,[si]
 jne %%different
 inc si
 test al,al
 jnz %%match
 mov ax,1
 ret
%%different:
 xor ax,ax
 ret
%%done:
 push word [warning_file-data]
 api 1,81
 mov ax,4c00h
 int 21h
%endmacro

%macro warning_data 0
warning_class: db '#32770',0
warning_title: db 'MIDI Sequencer',0
warning_text: db 'ThisfilemaynotplaycorrectlywiththedefaultMIDIsetup.',0
warning_ok: db 'OK',0
warning_buffer: times 128 db 0
warning_dialog: dw 0
warning_child: dw 0
warning_last: dw 0
warning_tick: dw 0
warning_file: dw -1
warning_log: db W31_INSTALL,'\MIDIACK.BIN',0
warning_end: db W31_INSTALL,'\MIDIACK.END',0
%endmacro
