; Prepare private state only; no IVT, device-chain or IOS-slot writes.
ios_prepare:
 mov ax,0e7a3h
 mov bx,4956h
 int 2fh
 cmp ax,4956h
 je .reject
 call ios_check_handles
 jc .reject
 call ios_check_headers
 jc .reject
 call ios_check_cdev
 jc .reject
 add di,1fh
 mov [io_continue],di
 mov [io_continue+2],es
 mov ax,cs
 add ax,(io_data-$$)/16
 mov [io_ds],ax
 mov ax,70h
 mov es,ax
 mov ax,[es:0a8h]
 cmp ax,[es:0bah]
 jne .reject
 mov [native_strategy],ax
 mov word [native_strategy+2],70h
 mov ax,[es:0aah]
 mov [native_lpt],ax
 mov word [native_lpt+2],70h
 mov ax,[es:0bch]
 mov [native_com],ax
 mov word [native_com+2],70h
 ; Validate DOS actually reaches the predecessor in its current device chain.
 mov ax,5200h
 int 21h
 lea di,[bx+22h]
 mov cx,256
.walk:
 mov ax,es
 cmp ax,70h
 jne .advance
 cmp di,90h
 je .found
.advance:
 cmp word [es:di],0ffffh
 je .reject
 les di,[es:di]
 loop .walk
 jmp .reject
.found:
 mov ax,70h
 mov ds,ax
 mov si,0a2h
 push cs
 pop es
 mov di,lpt_header
 mov cx,36
 rep movsb
 push cs
 pop ds
 mov word [lpt_header],com_header
 mov [lpt_header+2],cs
 mov word [lpt_header+6],lpt_strategy
 mov word [lpt_header+8],lpt_interrupt
 mov word [com_header+6],lpt_strategy
 mov word [com_header+8],com_interrupt
 clc
 ret
.reject:
 push cs
 pop ds
 stc
 ret

ios_check_handles:
 ; Refuse live references; no silent migration of existing open handles.
 xor bp,bp
.scan:
 mov bx,bp
 mov ax,1216h
 int 2fh
 jc .done
 cmp word [es:di],0
 je .next
 test byte [es:di+5],80h
 jz .next
 test word [es:di+5],8000h
 jnz .next
 cmp word [es:di+9],70h
 jne .next
 cmp word [es:di+7],0a2h
 je .reject
 cmp word [es:di+7],0b4h
 je .reject
.next:
 inc bp
 cmp bp,255
 jb .scan
 stc
 ret
.done:
 clc
 ret
.reject:
 stc
 ret

ios_check_headers:
 mov ax,70h
 mov es,ax
 cmp dword [es:90h],007000a2h
 jne .reject
 cmp dword [es:0a2h],007000b4h
 jne .reject
 cmp dword [es:0b4h],007000c6h
 jne .reject
 cmp word [es:0a6h],0a8c0h
 jne .reject
 cmp word [es:0b8h],8000h
 jne .reject
 mov si,.lpt
 mov di,0ach
 mov cx,8
 repe cmpsb
 jne .reject
 mov di,0beh
 mov cx,8
 repe cmpsb
 jne .reject
 clc
 ret
.lpt db 'LPT3    ','COM2    '
.reject:
 stc
 ret

ios_check_cdev:
 ; Bind only to XP NTIO's known cdev ABI. seg_reinit can move BIOS_CODE
 ; to the HMA, so follow the resident far pointer rather than a fixed CS.
 cmp word [es:1fah],0e4h
 jne .reject
 cmp word [es:1ffh],0fbh
 jne .reject
 cmp word [es:17dh],43h
 jne .reject
 les di,[es:17dh]
 mov si,.signature
 mov cx,14
 repe cmpsb
 jne .reject
 sub di,14
 cmp dword [es:di+19h],01082688h
 jne .reject
 cmp dword [es:di+1fh],00181ec4h
 jne .reject
 cmp dword [es:di+51h],00301e8eh
 jne .reject
 cmp dword [es:di+65h],0cb02c483h
 jne .reject
 clc
 ret
.signature:
 dd 52515056h,061e5557h,8bec8b53h
 dw 1276h
.reject:
 stc
 ret
