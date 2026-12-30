; Move the white tile onto the yellow goal with A/D. Esc returns to DOS.
bits 16
cpu 386
org 100h

    mov ax, 13h
    int 10h
    mov ax, 0a000h
    mov es, ax
    cld
    mov bx, 144
.draw:
    mov di, 176
    mov al, 14
    call tile
    mov di, bx
    mov al, 15
    call tile
    cmp bx, 176
    je .win
.key:
    xor ah, ah
    int 16h
    cmp al, 27
    je .exit
    mov dx, 32
    cmp al, 'd'
    je .move
    cmp al, 'a'
    jne .key
    cmp bx, 16
    je .key
    neg dx
.move:
    mov di, bx
    xor al, al
    call tile
    add bx, dx
    jmp .draw
.win:
    call sound
    mov ax, 0a000h
    mov es, ax
    mov di, 176
    mov al, 10
    call tile
.escaped:
    xor ah, ah
    int 16h
    cmp al, 27
    jne .escaped
.exit:
    mov ax, 3
    int 10h
    mov ax, 4c00h
    int 21h

tile:
    add di, 92*320
    mov si, 16
.row:
    mov cx, 16
    rep stosb
    add di, 304
    dec si
    jnz .row
    ret

; One 8-bit Sound Blaster DMA transfer at 10 kHz. Use a 16 KiB aligned
; buffer inside the COM allocation so no transfer crosses a DMA bank.
; Two 360 ms notes, still crossing a 4 KiB page. The observer requires
; two consecutive 100 ms windows per frequency and the game waits for IRQ5.
samples_per_note equ 3600
dma_limit equ 2*samples_per_note-1
sound:
    mov ax, ds
    add ax, 7ffh
    and ax, 0fc00h
    mov es, ax
    xor di, di
    mov bx, 10
    mov dx, samples_per_note/20
    call pulse
    mov bx, 5
    mov dx, samples_per_note/10
    call pulse
    mov ax, 350dh
    int 21h
    mov [old], bx
    mov [old+2], es
    mov dx, irq
    mov ax, 250dh
    int 21h
    in al, 21h
    push ax
    and al, 0dfh
    out 21h, al
    mov dx, 226h
    mov al, 1
    out dx, al
    mov cx, 32
.reset:
    in al, dx
    loop .reset
    xor al, al
    out dx, al
    mov dx, 22eh
.ready:
    in al, dx
    test al, 80h
    jz .ready
    mov dx, 22ah
    in al, dx
    mov al, 5
    out 0ah, al
    out 0ch, al
    mov al, 49h
    out 0bh, al
    mov ax, ds
    add ax, 7ffh
    and ax, 0fc00h
    movzx eax, ax
    shl eax, 4
    out 2, al
    mov al, ah
    out 2, al
    shr eax, 16
    out 83h, al
    mov ax, dma_limit
    out 3, al
    mov al, ah
    out 3, al
    mov al, 1
    out 0ah, al
    mov si, playback
    mov cx, end_cmd - playback
    mov dx, 22ch
.send:
    in al, dx
    test al, 80h
    jnz .send
    lodsb
    out dx, al
    loop .send
.playing:
    mov ah, 0bh
    int 21h
    cmp byte [complete], 0
    je .playing
    pop ax
    out 21h, al
    push ds
    lds dx, [old]
    mov ax, 250dh
    int 21h
    pop ds
    ret

pulse:
    mov al, 144
.half:
    mov cx, bx
    rep stosb
    xor al, 0e0h
    test al, 32
    jnz .half
    dec dx
    jnz .half
    ret

irq:
    push ax
    push dx
    mov dx, 22eh
    in al, dx
    mov byte [cs:complete], 1
    mov al, 20h
    out 20h, al
    pop dx
    pop ax
    iret

old dd 0
complete db 0
playback db 0d1h,40h,156,14h
         dw dma_limit
end_cmd:
