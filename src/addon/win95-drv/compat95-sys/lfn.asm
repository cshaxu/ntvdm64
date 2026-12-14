; Startup handoff for LFNCMP95. Load COMPAT95 before IFSHLP.
; INT2F AX=E7A5 BX=4C46: CX=1 queries original DOS; CX=2 requests Unicode VDD.
; DX:BX is an interrupt-style callback. Version 2 is advertised only after
; successful registration; ordinary COMPAT95 users do not load this DLL.
lfn_query:
 cmp ax,0e7a5h
 jne multiplex_services
 cmp bx,4c46h
 jne multiplex_services
 cmp byte [cs:initialized],1
 jne .unavailable
 cmp cx,3
 je .jft
 cmp cx,2
 je .unicode
 cmp cx,1
 jne .unavailable
 mov bx,[cs:a_old_21]
 mov dx,[cs:a_old_21+2]
 mov ax,4c46h
 iret
.jft:
 mov ax,4c46h
 mov bx,jft_control
 mov dx,cs
 mov si,jft_instance_start
 mov di,jft_instance_end-jft_instance_start
 mov cx,1
 iret
.unicode:
 cmp word [cs:lfn_handle],0ffffh
 jne .registered
 push ds
 push es
 push si
 push di
 push cs
 pop ds
 push cs
 pop es
 mov si,lfn_dll
 mov di,lfn_init
 mov bx,lfn_dispatch
 db 0c4h,0c4h,58h,0
 pop di
 pop si
 pop es
 pop ds
 jc .unavailable
 mov [cs:lfn_handle],ax
.registered:
 mov ax,4c46h
 mov cx,2
 mov bx,lfn_open
 mov dx,cs
 iret
.unavailable:
 xor ax,ax
 mov cx,1
 iret
lfn_handle dw 0ffffh
lfn_dll db 'LFNCMP95.DLL',0
lfn_init db 'LfnInit',0
lfn_dispatch db 'LfnDispatch',0

; DS:SI points to a 1156-byte versioned request. Ask original DOS for the
; current PSP in this same nested execution context; never infer from focus.
lfn_open:
 push bp
 mov bp,sp
 push bx
 push ds
 push si
 mov ax,5100h
 pushf
 call far [cs:a_old_21]
 pop si
 pop ds
 mov word [si+12],0
 mov [si+14],bx
 cmp word [si+4],1
 jne .capacity_ready
 call jft_ensure_open
 jc .capacity_error
 call sft_prepare_open
 jc .capacity_error
.capacity_ready:
 cmp word [si+4],11
 je .cwd
 mov ax,[cs:lfn_handle]
 db 0c4h,0c4h,58h,2
 jc .error
 mov ax,[si+20]
 mov cx,[si+22]
 and word [ss:bp+6],0fffeh
 jmp .done
; Path queries obtain the selected drive's real DOS cwd before Unicode
; conversion. This request does not call the VDD and returns OEM bytes in
; second_path. AH47 owns drive-relative state; host cwd is never consulted.
.cwd:
 mov ax,[si+24]
 cmp word [si+26],':'
 jne .default_drive
 and al,0dfh
 cmp al,'A'
 jb .invalid_drive
 cmp al,'Z'
 ja .invalid_drive
 sub al,'A'-1
 jmp .drive_ready
.default_drive:
 mov ah,19h
 push ds
 push si
 pushf
 call far [cs:a_old_21]
 pop si
 pop ds
 inc al
.drive_ready:
 xor ah,ah
 mov dx,ax
 push dx
 push ds
 push si
 add si,548
 mov byte [si],0
 mov ax,4700h
 pushf
 call far [cs:a_old_21]
 pop si
 pop ds
 pop dx
 jc .cwd_error
 mov [si+20],dx
 mov word [si+18],0
 mov ax,dx
 xor cx,cx
 and word [ss:bp+6],0fffeh
 jmp .done
.capacity_error:
 mov [si+18],ax
 jmp .error
.invalid_drive:
 mov ax,15
.cwd_error:
 mov [si+18],ax
.error:
 or word [ss:bp+6],1
.done:
 pop bx
 pop bp
 iret
