; Test-only rendezvous with the private NTCON frontend input probe.
; No original guest binary or production input path is modified.
%if EDITOR_CHECK_SCREEN
; Project the actual text client's origin into the captured desktop.
editor_frame:
pushad
push ax
%if EDITOR_CHILD_GEOMETRY
call mouse_find_text
push word [mouse_hwnd-data]
%else
push word [active-data]
%endif
mov dword [mouse_delta-data],0
push ds
push word mouse_delta-data
api 2,28
pop ax
call mouse_input
popad
ret
%endif
%if EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN
%if EDITOR_SELECT_MOUSE
frontend_alt_keys:
pushad
mov word [frontend_request-data+6],0x5002
jmp frontend_batch
%endif
frontend_request_send_keys:
pushad
mov word [frontend_request-data+6],0x5000
frontend_batch:
mov [frontend_request-data+2],bx
inc word [frontend_request-data]
add bx,8
push bx
jmp frontend_write
%endif
frontend_key:
pushad
inc word [frontend_request-data]
mov [frontend_request-data+2],bx
movzx bx,al
mov [frontend_request-data+4],bx
cmp ah,1
sete al
mov ah,0x40
mov [frontend_request-data+6],ax
jmp frontend_request_send
mouse_input:
pushad
inc word [frontend_request-data]
%if EDITOR_CHECK_SCREEN
cmp ax,0x3000
jae .operation
%else
cmp ax,0x8000
je .operation
%endif
and ax,1
.operation:
mov [frontend_request-data+6],ax
mov ax,[mouse_delta-data]
mov [frontend_request-data+2],ax
mov ax,[mouse_delta-data+2]
mov [frontend_request-data+4],ax
frontend_request_send:
push word 8
frontend_write:
; Each request polls a new name. Never hold the preceding reply open.
mov bx,[frontend_request-data]
; Installation shortens the placeholder path in place.
mov di,frontend_ack_name-data
.tail:
inc di
cmp byte [di],0
jne .tail
sub di,8
mov cx,4
.digit:
rol bx,4
mov al,bl
and al,15
cmp al,10
jb .decimal
add al,7
.decimal:
add al,'0'
mov [di],al
inc di
loop .digit
push ds
push word frontend_request_name-data
push word 0
api 1,83
cmp ax,-1
je fatal
mov [file-data],ax
pop bx
push bx
push ax
push ds
push word frontend_request-data
push bx
api 1,86
pop bx
cmp ax,bx
jne fatal
push word [file-data]
api 1,81
%ifdef WIN_VERSION
; Let the native input endpoint service this request while the guest
; dispatches messages. A late acknowledgement still blocks on a timer.
api 1,29
%endif
jmp .read
.wait:
; Poll for acknowledgement only. The sender yields after acceptance.
call wait_reply
.read:
push ds
push word frontend_ack_name-data
push word 0
api 1,85
cmp ax,-1
je .wait
mov [file-data],ax
push ax
push ds
push word frontend_ack-data
push word 2
api 1,82
mov [read_count-data],ax
push word [file-data]
api 1,81
cmp word [read_count-data],2
jne .wait
mov ax,[frontend_ack-data]
cmp ax,[frontend_request-data]
jne .wait
popad
ret
