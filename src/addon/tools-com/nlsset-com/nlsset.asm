cpu 386
bits 16
org 100h
; NLSSET country codepage: transient caller of original DOS/NLSFUNC services.
    cld
    mov si,81h
    xor cx,cx
    mov cl,[80h]
    add cx,si
    mov di,cx
    call number
    jc usage
    mov [country],ax
    call number
    jc usage
    mov [codepage],ax
    call spaces
    cmp si,di
    jne usage
    mov ax,1400h
    int 2fh
    cmp al,0ffh
    jne failed
    mov ax,38ffh
    mov bx,[country]
    mov dx,0ffffh
    int 21h
    jc failed
    mov ax,6602h
    mov bx,[codepage]
    int 21h
    jc failed
    mov ax,3800h
    mov dx,buffer
    int 21h
    jc failed
    cmp bx,[country]
    jne failed
    mov ax,6601h
    int 21h
    jc failed
    cmp bx,[codepage]
    jne failed
    mov ax,4c00h
    int 21h
usage:
    mov dx,usage_text
    mov ah,9
    int 21h
    mov ax,4c40h
    int 21h
failed:
    mov dx,error_text
    mov ah,9
    int 21h
    mov ax,4c01h
    int 21h
spaces:
    cmp si,di
    jae .done
    cmp byte [si],' '
    je .next
    cmp byte [si],9
    jne .done
.next:
    inc si
    jmp spaces
.done:
    ret
number:
    call spaces
    xor ax,ax
    xor bp,bp
.loop:
    cmp si,di
    jae .end
    mov bl,[si]
    cmp bl,' '
    je .end
    cmp bl,9
    je .end
    sub bl,'0'
    cmp bl,9
    ja .bad
    xor bh,bh
    mov cx,10
    mul cx
    or dx,dx
    jnz .bad
    add ax,bx
    jc .bad
    inc si
    inc bp
    jmp .loop
.end:
    test bp,bp
    jz .bad
    test ax,ax
    jz .bad
    clc
    ret
.bad:
    stc
    ret
country dw 0
codepage dw 0
buffer times 64 db 0
usage_text db 'Usage: NLSSET country codepage',13,10,'$'
error_text db 'Cannot apply DOS country/codepage.',13,10,'$'
