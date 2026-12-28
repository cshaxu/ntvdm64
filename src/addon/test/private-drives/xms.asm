; Real HIMEM and COMPAT95 under an isolated DOS profile. Keep each XMS
; result in the receipt so the host can check units, ordering and reuse.
bits 16
org 100h
    ; NTDOS does not preload SYSTEM.DAT. Leave the fallback to Windows.
    mov ax,4b29h
    mov bx,1234h
    int 2fh
    test ax,ax
    jnz fail
    cmp bx,1234h
    jne fail
    mov ax,4300h
    int 2fh
    cmp al,80h
    jne fail
    mov ax,4310h
    int 2fh
    mov [entry],bx
    mov [entry+2],es
    mov di,records
    call query
    mov edx,1024
    call allocate
    mov [first],dx
    mov edx,1024
    call allocate
    mov [second],dx
    mov dx,[first]
    call release
    call query
    mov edx,65537
    mov ah,89h
    call record
    mov edx,512
    call allocate
    call release
    mov dx,[second]
    call release
    call query
    ; Exhaust the provider and verify the same ceiling even with no free RAM.
    mov edx,eax
    call allocate
    mov [first],dx
    call query
    mov edx,1
    mov ah,89h
    call record
    mov dx,[first]
    call release
    call query
    mov dx,file
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,records
    mov cx,di
    sub cx,dx
    mov ah,40h
    int 21h
    jc fail
    cmp ax,cx
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov ax,4c00h
    int 21h
fail:
    mov ax,4c01h
    int 21h
allocate:
    mov ah,89h
    jmp check
release:
    mov ah,0ah
check:
    call record
    cmp ax,1
    jne fail
    ret
query:
    mov ah,08h
    call record
    mov ah,88h
record:
    mov [di],ah
    xor ebx,ebx
    xor ecx,ecx
    call far [entry]
    mov [di+1],eax
    mov [di+5],bl
    mov [di+6],ecx
    mov [di+10],edx
    add di,14
    ret
entry dd 0
first dw 0
second dw 0
file db 'C:\XMS.BIN',0
records times 20*14 db 0
