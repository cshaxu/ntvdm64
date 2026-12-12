; A preloaded registry cache is optional. WinMe consumes ES:BX when AX
; is nonzero. NTDOS leaves an unknown multiplex request unchanged.
a_registry_cache:
    popf
    push es
    push bx
    pushf
    call far [cs:a_old_2f]
    pushf
    push bp
    mov bp,sp
    cmp ax,4b29h
    jne .answered
    cmp bx,[bp+4]
    jne .answered
    push ax
    mov ax,es
    cmp ax,[bp+6]
    pop ax
    jne .answered
    xor ax,ax
.answered:
    push word [bp+2]
    pop word [bp+12]             ; predecessor FLAGS to caller's IRET frame
    pop bp
    add sp,6                     ; saved FLAGS and original BX, ES
    iret

; The XMS entry must retain the standard five-byte patchable prologue.
; Keep the captured HIMEM entry for every allocation and handle operation.
a_xms:
    jmp short .dispatch
    nop
    nop
    nop
.dispatch:
    pushf
    cmp ah,08h
    je .legacy
    cmp ah,88h
    je .query
    cmp ah,89h
    je .alloc
.chain:
    popf
    jmp far [cs:a_xms_entry]
.legacy:
    call .free
    popf
    retf
.free:
    xor bl,bl
    mov ah,08h
    call far [cs:a_xms_entry]
    ; XP xmsQueryFreeExtMem returns total first. A conforming provider
    ; already has largest <= total, including when both are zero.
    cmp ax,dx
    jbe .ordered
    xchg ax,dx
.ordered:
    ret
.query:
    xor bl,bl
    call far [cs:a_xms_entry]
    cmp bl,80h
    jne .done
    ; XMSSVC XMS_EXTMEM returns the configured KiB above 1 MiB,
    ; including the HMA. Free space cannot tell us this upper bound.
    db 0c4h,0c4h,52h,05h
    movzx ecx,ax
    shl ecx,10
    add ecx,100000h-1
    call .free
    movzx eax,ax
    movzx edx,dx
.done:
    popf
    retf
.alloc:
    push edx
    call far [cs:a_xms_entry]
    test ax,ax
    jnz .native
    cmp bl,80h
    jne .native
    pop edx
    cmp edx,0ffffh
    ja .too_big
    mov ah,09h
    jmp .chain
.too_big:
    mov bl,0a0h
    jmp .done
.native:
    add sp,4
    jmp .done
