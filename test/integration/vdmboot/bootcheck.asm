; MS-DOS 3.30 and 6.22 probe. Return to the new COMMAND, never to the previous DOS.
cpu 386
bits 16
org 100h

    cmp byte [80h], 0
    je check
    ; A separate host file releases the owner after the competing launch.
    movzx bx, byte [80h]
    mov byte [bx+81h], 0
.wait:
    sti
    hlt
    nop
    nop
    mov dx, 82h
    mov ax, 3d00h
    int 21h
    jc .wait
    mov bx, ax
    mov ah, 3eh
    int 21h
    jc fail
    mov ax, 4c00h
    int 21h
check:
    ; Check geometry reported through INT 13h and DOS independently.
    mov ah, 30h
    int 21h
    mov si, 20
    mov di, 4
    cmp ax, 1e03h
    je .geometry
    cmp ax, 1606h
    jne fail
    mov si, 1024
    mov di, 64
.geometry:
    mov dl, 80h
    mov ah, 08h
    int 13h
    jc fail
    cmp dx, 1f01h
    jne fail
    mov ax, si
    dec ax
    xchg al, ah
    shl al, 6
    or al, 63
    cmp cx, ax
    jne fail
    mov dl, 80h
    mov ah, 15h
    int 13h
    jc fail
    cmp ah, 3
    jne fail
    movzx eax, si
    imul eax, 32 * 63
    cmp ax, dx
    jne fail
    shr eax, 16
    cmp ax, cx
    jne fail

    ; Read nine sectors into an unaligned buffer. The ninth sector is
    ; a separate VDD transfer and lies in unused FAT space on these roots.
    mov bx, 1f00h
    mov word [bx+4096], -1
    mov ax, 0209h
    mov cx, 1
    mov dx, 0180h
    int 13h
    jc fail
    cmp word [bx+510], 0aa55h
    jne fail
    cmp word [bx+512], 0fff8h
    jne fail
    cmp word [bx+4096], 0
    jne fail
    movzx ax, byte [bx+13]
    cmp ax, di
    jne fail
    mov sp, stack_top - $$ + 100h
    mov bx, (stack_top - $$ + 100h + 15) / 16
    mov ah, 4ah
    int 21h
    jc fail
    ; Check free space for the BIOS volume and redirected launch volume.
    mov ah, 36h
    mov dl, 3
    int 21h
    cmp ax, di
    jne fail
    cmp cx, 512
    jne fail
    test bx, bx
    jz fail
    cmp bx, dx
    jae fail
    cmp si, 20
    je passed
    mov ah, 36h
    mov dl, 'O'-'A'+1
    int 21h
    cmp ax, -1
    je fail
    int 12h
    cmp ax, 640
    jne fail
    mov bx, 0ffffh
    mov ah, 48h
    int 21h
    jnc fail
    cmp bx, 8000h
    jb fail
    mov ah, 48h
    int 21h
    jc fail
    mov es, ax
    add ax, bx
    cmp ax, 0a000h
    jne fail
    mov ax, 9fffh
    mov ds, ax
    mov word [0], 622h
    cmp word [0], 622h
    jne fail
    mov ah, 49h
    int 21h
    jc fail

    push word 0
    pop ds
    cmp word [12h*4+2], 0c000h
    jb fail
    xor ah, ah
    int 1ah
    mov si, dx
.tick:
    sti
    hlt
    nop
    nop
    xor ah, ah
    int 1ah
    cmp dx, si
    je .tick

    ; Seed one key at the BIOS boundary, check peek and consumption.
    cli
    mov word [41ah], 1eh
    mov word [41ch], 20h
    mov word [41eh], 1e61h
    sti
    mov ah, 1
    int 16h
    jz fail
    cmp ax, 1e61h
    jne fail
    xor ah, ah
    int 16h
    cmp ax, 1e61h
    jne fail
    mov ah, 1
    int 16h
    jnz fail

    mov word [450h], 0
    mov ax, 0e58h
    int 10h
    push word 0b800h
    pop es
    cmp byte [es:0], 'X'
    jne fail
passed:
    mov ax, 4c00h
    int 21h
fail:
    mov ax, 4c01h
    int 21h

    times 512 db 0
stack_top:
