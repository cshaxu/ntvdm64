; Standalone test probe: original ROM/INT33/VGA path, no guest patches.
bits 16
org 100h
    mov ax, 13h
    int 10h
    call screen_clear
    jne failed
    xor ax, ax
    int 33h
    cmp ax, 0ffffh
    jne failed
    mov ax, 4
    mov cx, 160
    mov dx, 80
    int 33h
    mov ax, 1
    int 33h
    mov si, 1
    call wait_pixels
    jc failed
    mov ax, 2
    int 33h
    xor si, si
    call wait_pixels
    jc failed
    mov bp, success
    xor bx, bx
    jmp finish
failed:
    mov bp, failure
    mov bx, 1
finish:
    push bx
    mov ax, 3
    int 10h
    mov ah, 0fh
    int 10h
    cmp al, 3
    pop bx
    je report
    mov bp, failure
    mov bx, 1
report:
    mov dx, bp
    mov ah, 9
    int 21h
    mov ax, bx
    mov ah, 4ch
    int 21h
screen_clear:
    mov ax, 0a000h
    mov es, ax
    xor di, di
    xor ax, ax
    mov cx, 64000
    cld
    repe scasb
    ret
; Check actual VGA memory on BIOS ticks, retaining the 40-tick deadline.
; SI=1 expects drawn pixels, SI=0 requires all 64000 bytes to be clear.
wait_pixels:
    xor ah, ah
    int 1ah
    mov bx, dx
.next:
    mov bp, dx
.tick:
    xor ah, ah
    int 1ah
    cmp dx, bp
    je .tick
    call screen_clear
    setne al
    xor ah, ah
    cmp ax, si
    je .match
    mov ax, dx
    sub ax, bx
    cmp ax, 40
    jb .next
    stc
    ret
.match:
    clc
    ret
success db 'CURSOR-VIDEO-PASS',13,10,'$'
failure db 'CURSOR-VIDEO-FAIL',13,10,'$'
