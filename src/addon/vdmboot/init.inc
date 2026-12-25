old50 dd 0
arm50:
    pushf
    cmp word [cs:old50+2],0
    je .probe
    popf
    ret
.probe:
    push ds
    push ax
    xor ax,ax
    mov ds,ax
    mov ax,[2eh*4+2]
    test ax,ax
    jz .done
    cmp ax,0c000h
    jae .done
    cmp word [2eh*4],0
    je .bound
    cmp ax,[23h*4+2]
    jne .psp
    cmp ax,[22h*4+2]
    je .bound
.psp:
    mov ds,ax
    cmp word [0],20cdh
    push word 0
    pop ds
    jne .done
.bound:
    mov ax,[86h]
    cmp ax,0ffffh
    je .high
    cmp ax,0c000h
    jae .done
.high:
    test ax,ax
    jz .done
    cli
    mov [cs:old50+2],ax
    mov ax,[84h]
    mov [cs:old50],ax
    mov word [84h],init50
    mov [86h],cs
.done:
    pop ax
    pop ds
    popf
    ret
init50:
    cmp ax,4b00h
    je .activate
    jmp far [cs:old50]
.activate:
    pushf
    pushad
    push ds
    push es
    push word 0
    pop ds
    cli
    mov eax,[cs:old50]
    mov [84h],eax

    sti
    mov ah,52h
    int 21h
    push es
    push bx
    mov ax,5d06h
    int 21h
    pop bx
    pop es

    call setup
    pop es
    pop ds
    popad
    popf
    jmp far [cs:old50]
