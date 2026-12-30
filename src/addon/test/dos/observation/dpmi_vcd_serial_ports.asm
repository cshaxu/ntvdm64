; Real-worker checks of the DOSX VCD protected-mode entry.
; Pass the expected mask from the public host DOS-device namespace in decimal;
; neither this probe nor the product reads or changes the Windows Registry.
bits 16
org 100h

    mov sp, stack_top
    mov si,81h
.space:
    lodsb
    cmp al,' '
    je .space
    xor dx,dx
.digit:
    sub al,'0'
    cmp al,9
    ja failed
    xor ah,ah
    imul dx,10
    add dx,ax
    cmp dx,511
    ja failed
    lodsb
    cmp al,13
    jne .digit
    mov [expected],dx
    mov bx, (image_end - $$ + 100h + 15) / 16
    mov ah, 4Ah
    int 21h
    jc failed
    mov ax, 1687h
    int 2Fh
    test ax, ax
    jnz failed
    mov [entry], di
    mov [entry+2], es
    mov bx, si
    test bx, bx
    jz .enter
    mov ah, 48h
    int 21h
    jc failed
    mov es, ax
.enter:
    xor ax, ax
    call far [entry]
    jc failed
    mov ax, 1684h
    mov bx, 0Eh
    xor di, di
    int 2Fh
    mov ax, es
    test ax, ax
    jz failed
    mov [service], di
    mov [service+2], ax
    xor dx, dx
    call far [service]
    cmp ax, 030Ah
    jne failed
    mov dx, 1
    call far [service]
    cmp ax, [expected]
    jne failed
    mov dx, 0FFFFh
    clc
    call far [service]
    jnc failed
    mov ax, 4C00h
    int 21h
failed:
    mov ax, 4C01h
    int 21h

expected dw 0
entry dd 0
service dd 0
times 4096 db 0
stack_top:
image_end:
