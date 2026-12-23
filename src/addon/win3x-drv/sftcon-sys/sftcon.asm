cpu 386
bits 16
dd -1
dw 8000h, strategy, interrupt
db 'SFTCON$ '
packet dd 0
previous dd 0

strategy:
    mov [cs:packet],bx
    mov [cs:packet+2],es
    retf
interrupt:
    pushf
    pushad
    push ds
    push es
    cld
    les bx,[cs:packet]
    cmp byte [es:bx+2],0
    je init
    mov ax,8103h
status:
    mov [es:bx+3],ax
    pop es
    pop ds
    popad
    popf
    retf

dispatch:
    pushf
    cmp ah,3dh
    je open
    cmp ah,3ch
    je open
    cmp ah,5bh
    je open
    cmp ax,6c00h
    je open
    popf
    jmp far [cs:previous]
open:
    popf
    push bp
    mov bp,sp
    push word [bp+6]            ; DOS must see the caller's IF
    popf
    pop bp
    pushf
    call far [cs:previous]
    jc .return
    pushf
    pushad
    push ds
    push es
    mov bx,ax
    mov ax,1220h
    int 2fh
    jc .done
    movzx bx,byte [es:di]
    cmp bl,0ffh
    je .done
    call lookup
    jc .done
    call mark
.done:
    pop es
    pop ds
    popad
    popf
.return:
    retf 2
lookup:
    mov ax,1216h
    int 2fh
    ret
mark:
    mov ax,[es:di]
    inc ax
    cmp ax,1                    ; skip busy (FFFFh) and free (0)
    jbe .out
    mov ax,[es:di+5]
    and ax,8080h
    cmp ax,80h
    jne .out
    cmp dword [es:di+17h],0
    jne .out
    lds si,[es:di+7]
    cmp dword [si+10],'CON '
    jne .out
    cmp dword [si+14],'    '
    jne .out
    mov dword [es:di+17h],'CON '
.out:
    ret

init:
    mov ah,52h
    int 21h
    add bx,22h                  ; NUL header in NTDOS SYSINITVAR
.next:
    cmp word [es:bx],-1
    je .layout
    les bx,[es:bx]
    test byte [es:bx+5],80h
    jz .next
    cmp dword [es:bx+10],'SFTC'
    jne .next
    cmp dword [es:bx+14],'ON$ '
    jne .next
.reject:
    xor dx,dx
    mov ax,810ch
    jmp .finish
.layout:
    mov bx,1
    call lookup
    jc .reject
    mov dx,es
    sub di,21h
    jc .reject
    mov bp,di
    xor bx,bx
    call lookup
    jc .reject
    mov ax,es
    cmp ax,dx
    jne .reject
    cmp di,bp
    jne .reject
    xor bp,bp
.scan:
    call mark
    inc bp
    cmp bp,255
    jae .install
    mov bx,bp
    call lookup
    jnc .scan
.install:
    mov ax,3521h
    int 21h
    push cs
    pop ds
    mov [previous],bx
    mov [previous+2],es
    mov dx,dispatch
    mov ax,2521h
    int 21h
    mov dx,init
    mov ax,0100h
.finish:
    les bx,[cs:packet]
    mov [es:bx+14],dx
    mov [es:bx+16],cs
    jmp status
