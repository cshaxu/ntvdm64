cpu 386
; Independently authored experimental NTDOS CON/SFT compatibility driver.
; NASM flat binary; CONFIG.NT: device=...\SFTCON.SYS (load low).
; Only the unused NTDOS sf_chain DWORD is written, only for live CON SFTs.
; This is NOT an MS-DOS SFT layout emulator. See README.md for scope.
bits 16
org 0
    dd 0ffffffffh
    dw 8000h
    dw strategy, request_interrupt
    db 'SFTCON$ '
request dd 0
old21 dd 0
old2f dd 0
stats:
    dw 1                       ; diagnostic ABI version
    dw 0                       ; number of newly marked entries
    dw 0                       ; nonzero, non-marker chain conflicts
    dw 0                       ; successful intercepted opens

strategy:
    mov [cs:request],bx
    mov [cs:request+2],es
    retf
request_interrupt:
    pushf
    pushad
    push ds
    push es
    push cs
    pop ds
    cld
    les bx,[request]
    cmp byte [es:bx+2],0
    je initialize
    mov word [es:bx+3],8103h
request_return:
    pop es
    pop ds
    popad
    popf
    retf

int2f_handler:
    pushf
    cmp ax,0e7a1h
    jne .chain
    cmp bx,5346h
    jne .chain
    popf
    mov ax,5346h
    push cs
    pop es
    mov di,stats
    iret
.chain:
    popf
    jmp far [cs:old2f]

int21_handler:
    pushf
    cmp ah,3dh                  ; open
    je .open
    cmp ah,3ch                  ; create (may name a device)
    je .open
    cmp ah,5bh                  ; create new
    je .open
    cmp ax,6c00h                ; extended open
    je .open
    popf
    jmp far [cs:old21]
.open:
    popf
    ; Feed the original caller flags to DOS, including its IF, not the
    ; interrupt entry's cleared IF. Return DOS's result flags unchanged.
    push bp
    mov bp,sp
    push word [ss:bp+6]
    popf
    pop bp
    pushf
    call far [cs:old21]
    jc .return
    pushf
    pushad
    push ds
    push es
    inc word [cs:stats+6]
    mov bx,ax
    mov ax,1220h                ; handle -> JFT byte
    int 2fh
    jc .done
    xor bx,bx
    mov bl,[es:di]
    cmp bl,0ffh
    je .done
    mov ax,1216h                ; SFN -> actual SFT address
    int 2fh
    jc .done
    call mark_con
.done:
    pop es
    pop ds
    popad
    popf
.return:
    retf 2                     ; discard original flags; retain DOS result

mark_con:
    cmp word [es:di],0
    je .done
    cmp word [es:di],0ffffh
    je .done
    test byte [es:di+5],80h     ; character device
    jz .done
    test word [es:di+5],8000h   ; never inspect remote device pointers
    jnz .done
    push ds
    push si
    lds si,[es:di+7]
    cmp word [si+10],4f43h      ; device header name: CON + five spaces
    jne .restore
    cmp word [si+12],204eh
    jne .restore
    cmp dword [si+14],20202020h
    jne .restore
    cmp dword [es:di+17h],204e4f43h
    je .restore
    cmp dword [es:di+17h],0
    jne .conflict
    mov dword [es:di+17h],204e4f43h
    inc word [cs:stats+2]
    jmp .restore
.conflict:
    inc word [cs:stats+4]
.restore:
    pop si
    pop ds
.done:
    ret

resident_end:
initialize:
    ; Refuse a duplicate and layouts other than this NTDOS's 33-byte SFT.
    mov ax,0e7a1h
    mov bx,5346h
    int 2fh
    cmp ax,5346h
    je .reject
    xor bx,bx
    mov ax,1216h
    int 2fh
    jc .reject
    mov si,di
    mov dx,es
    mov bx,1
    mov ax,1216h
    int 2fh
    jc .reject
    mov ax,es
    cmp ax,dx
    jne .reject
    sub di,si
    cmp di,21h
    jne .reject
    ; Initialize already-open CON handles, using DOS's own SFN lookup.
    xor bp,bp
.scan:
    mov bx,bp
    mov ax,1216h
    int 2fh
    jc .scanned
    call mark_con
    inc bp
    cmp bp,255
    jb .scan
.scanned:
    mov ax,3521h
    int 21h
    mov [old21],bx
    mov [old21+2],es
    mov ax,352fh
    int 21h
    mov [old2f],bx
    mov [old2f+2],es
    mov dx,int2f_handler
    mov ax,252fh
    int 21h
    mov dx,int21_handler
    mov ax,2521h
    int 21h
    les bx,[request]
    mov word [es:bx+3],0100h
    mov word [es:bx+14],resident_end
    mov [es:bx+16],cs
    jmp request_return
.reject:
    push cs
    pop ds
    les bx,[request]
    mov word [es:bx+3],810ch
    mov word [es:bx+14],0
    mov [es:bx+16],cs
    jmp request_return
