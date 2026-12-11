bits 16
org 100h
; NLSSET country codepage: transient caller of original DOS/NLSFUNC services.
    cld
    mov sp,stack_top
    mov bx,(stack_top-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jc failed
    mov ax,cs
    mov [parameters+4],ax
    mov [parameters+8],ax
    mov [parameters+12],ax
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
    mov [programs],si
    mov byte [di],0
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
    mov si,[programs]
next_program:
    call spaces
    cmp si,di
    jae success
    mov dx,si
.find_end:
    cmp si,di
    jae .ready
    cmp byte [si],' '
    je .terminate
    cmp byte [si],9
    je .terminate
    inc si
    jmp .find_end
.terminate:
    mov byte [si],0
    inc si
.ready:
    mov [programs],si
    mov [tail_end],di
    push cs
    pop es
    mov si,dx
    mov di,program_path
    mov ax,6000h
    int 21h
    jc failed
    mov dx,program_path
    mov [saved_sp],sp
    mov bx,parameters
    mov ax,4b00h
    int 21h
    cli
    mov bx,cs
    mov ss,bx
    mov sp,[cs:saved_sp]
    sti
    push cs
    pop ds
    push cs
    pop es
    jc failed
    mov ah,4dh
    int 21h
    or ax,ax
    jnz child_failed
    mov si,[programs]
    mov di,[tail_end]
    jmp next_program
success:
    mov ax,4c00h
    int 21h
child_failed:
    test al,al
    jnz .exit
    mov al,1
.exit:
    mov ah,4ch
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
programs dw 0
tail_end dw 0
saved_sp dw 0
parameters dw 0,empty_tail,0,5ch,0,6ch,0
empty_tail db 0,13
country dw 0
codepage dw 0
buffer times 64 db 0
program_path times 128 db 0
usage_text db 'Usage: NLSSET country codepage [program ...]',13,10,'$'
error_text db 'Cannot apply DOS country/codepage.',13,10,'$'

align 16
times 512 db 0
stack_top:
