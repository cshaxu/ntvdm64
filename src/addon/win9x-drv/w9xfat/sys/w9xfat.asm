cpu 386
; Independent FATCMP95 CONFIG.NT character device and BOP58 VDD bridge.
; Disk state belongs to W9XFAT.DLL. Unknown disks never chain to host handlers.
bits 16
org 0
    dd 0ffffffffh
    dw 8000h                    ; character device, no DOS drive allocation
    dw strategy,device_interrupt
    db 'FATCMP95'
request_pointer dd 0
strategy:
    mov [cs:request_pointer],bx
    mov [cs:request_pointer+2],es
    retf
device_interrupt:
    pushf
    pusha
    push ds
    push es
    push cs
    pop ds
    les bx,[request_pointer]
    mov word [es:bx+3],8103h      ; done + unsupported command
    cmp byte [es:bx+2],0
    jne .return
    call install
    les bx,[request_pointer]
    jc .failed
    mov word [es:bx+3],0100h
    mov word [es:bx+14],resident_end
    mov [es:bx+16],cs
    jmp .return
.failed:
    mov word [es:bx+3],810ch      ; initialization failed: retain no memory
    mov word [es:bx+14],0
    mov [es:bx+16],cs
.return:
    pop es
    pop ds
    popa
    popf
    retf
old21 dd 0
old2f dd 0
vdd_handle dw 0ffffh
vdd_request times 8 dw 0
vdd_name db 'W9XFAT.DLL',0
vdd_init db 'FatInit',0
vdd_dispatch db 'FatDispatch',0
log_data db 'I13A'
    dw 2,record_size
used dw 12
dropped dw 0
records times 32*32 db 0
record_size equ 32
log_end:
%macro log_request 1
    pushf
    pusha
    push ds
    push es
    push cs
    pop ds
    mov bp,sp
    mov di,[used]
    cmp di,log_end-log_data-record_size
    ja %%overflow
    add di,log_data
    ; AX BX CX DX ES, caller IP CS FLAGS, SMSW, BDA ticks, reserved.
    mov ax,[ss:bp+18]
    mov [di],ax
    mov ax,[ss:bp+12]
    mov [di+2],ax
    mov ax,[ss:bp+16]
    mov [di+4],ax
    mov ax,[ss:bp+14]
    mov [di+6],ax
    mov ax,[ss:bp]
    mov [di+8],ax
    mov ax,[ss:bp+22]
    mov [di+10],ax
    mov ax,[ss:bp+24]
    mov [di+12],ax
    mov ax,[ss:bp+26]
    mov [di+14],ax
    smsw ax
    mov [di+16],ax
    mov ax,40h
    mov es,ax
    mov ax,[es:6ch]
    mov [di+18],ax
    mov ax,[es:6eh]
    mov [di+20],ax
    mov word [di+22],%1
    mov ax,[ss:bp+2]
    mov [di+24],ax
%if %1 = 25h
    mov es,ax
    mov ax,[ss:bp+14]
    mov [di+26],ax
    mov word [di+28],0
    mov ax,[ss:bp+16]
    mov [di+30],ax
    cmp ax,0ffffh
    jne %%packet_done
    mov si,[ss:bp+12]
    mov ax,[es:si]
    mov [di+26],ax
    mov ax,[es:si+2]
    mov [di+28],ax
    mov ax,[es:si+4]
    mov [di+30],ax
%%packet_done:
%endif
    add word [used],record_size
    jmp %%logged
%%overflow:
    inc word [dropped]
%%logged:
    pop es
    pop ds
    popa
    popf
%endmacro
; NTDOS BadCall clears AL but leaves the caller buffer untouched. AX=7300h
; is not a successful extended DPB response, regardless of buffer contents.
; Report it as unsupported so callers use the standard drive-parameter query.
int21_handler:
    pushf
    cmp ax,7302h
    jne .chain_saved
    popf
    pushf
    call far [cs:old21]
    pushf
    push bp
    mov bp,sp
    test word [ss:bp+2],1
    jnz .done
    cmp ax,7300h
    jne .done
    mov ax,1
    or word [ss:bp+2],1
.done:
    pop bp
    popf
    retf 2
.chain_saved:
    popf
    jmp far [cs:old21]
int13_handler:
    log_request 13h
    mov word [cs:vdd_request],13h
    call vdd_call
    retf 2
int25_handler:
    log_request 25h
    mov word [cs:vdd_request],25h
    call vdd_call
    retf
int26_handler:
    log_request 26h
    mov word [cs:vdd_request],26h
    call vdd_call
    retf
vdd_call:
    cmp word [cs:vdd_handle],0ffffh
    jne .available
    mov ax,8002h                 ; DOS absolute I/O: drive not ready
    cmp word [cs:vdd_request],13h
    jne .unavailable
    mov ax,0aa00h                ; BIOS disk not ready
.unavailable:
    stc
    ret
.available:
    mov [cs:vdd_request+2],ax
    mov [cs:vdd_request+4],bx
    mov [cs:vdd_request+6],cx
    mov [cs:vdd_request+8],dx
    mov [cs:vdd_request+10],ds
    mov [cs:vdd_request+12],es
    push ds
    push si
    push cs
    pop ds
    mov si,vdd_request
    mov ax,[cs:vdd_handle]
    db 0c4h,0c4h,58h,2
    pop si
    pop ds
    mov ax,[cs:vdd_request+2]
    mov cx,[cs:vdd_request+6]
    mov dx,[cs:vdd_request+8]
    cmp word [cs:vdd_request+14],0
    jne .fail
    clc
    ret
.fail:
    stc
    ret
int2f_handler:
    cmp ax,0d7a1h
    jne .chain
    cmp bx,134dh
    jne .chain
    push cs
    pop es
    mov di,log_data
    mov cx,[cs:used]
    mov ax,4d13h
    mov bx,[cs:vdd_handle]        ; FFFF means resident but backend unavailable
    iret
.chain:
    jmp far [cs:old2f]
resident_end:
install:
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
    je .failed
    push cs
    pop es
    mov si,vdd_name
    mov di,vdd_init
    mov bx,vdd_dispatch
    db 0c4h,0c4h,58h,0
    jc .hook                     ; keep raw I/O blocked even without a backend
    mov [vdd_handle],ax
.hook:
    mov ax,3521h
    int 21h
    mov [old21],bx
    mov [old21+2],es
    mov dx,int21_handler
    mov ax,2521h
    int 21h
    mov ax,352fh
    int 21h
    mov [old2f],bx
    mov [old2f+2],es
    mov dx,int25_handler
    mov ax,2525h
    int 21h
    mov dx,int26_handler
    mov ax,2526h
    int 21h
    mov dx,int13_handler
    mov ax,2513h
    int 21h
    mov dx,int2f_handler
    mov ax,252fh
    int 21h
    ; WIN.COM resets each BIOS disk using the BDA count. Its LOOP wraps at zero.
    mov ax,0800h
    mov dx,0080h
    int 13h
    jc .done
    push word 40h
    pop es
    mov [es:75h],dl
.done:
    clc
    ret
.failed:
    stc
    ret
