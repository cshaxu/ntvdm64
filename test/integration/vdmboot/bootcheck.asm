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
    ; The original BIOS queries reflect the live BDA, not boot constants.
    push word 0
    pop es
    cli
    xor word [es:410h], 2
    int 11h
    xor word [es:410h], 2
    xor ax, 2
    cmp ax, [es:410h]
    jne fail_bda
    dec word [es:413h]
    int 12h
    inc word [es:413h]
    inc ax
    cmp ax, [es:413h]
    jne fail_bda
    mov byte [es:470h], 1
    xor ah, ah
    int 1ah
    cmp al, 1
    jne fail_bda
    cmp byte [es:470h], 0
    jne fail_bda
    sti
    push ds
    pop es
    ; Read only. The old RTC stub reported 1992-01-01.
    mov ah, 4
    clc
    int 1ah
    jc fail
    cmp ch, 20h
    jne fail
    mov ah, 2
    clc
    int 1ah
    jc fail
    cmp ch, 23h
    ja fail
    cmp cl, 59h
    ja fail
    cmp dh, 59h
    ja fail
    ; No HIMEM installed here. INT 15h must expose the same extended
    ; memory as the NTVDM XMS allocator, not a separate CMOS budget.
    mov ah, 88h
    int 15h
    jc fail
    mov bx, ax
    db 0c4h, 0c4h, 52h, 5
    cmp ax, bx
    jne fail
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
    push ds
    push word 0
    pop ds
    les bx, [41h*4]
    cmp [es:bx], si
    jne fail
    cmp byte [es:bx+2], 32
    jne fail
    cmp byte [es:bx+14], 63
    jne fail
    les bx, [1eh*4]
    cmp byte [es:bx+3], 2
    jne fail
    cmp byte [es:bx+6], 0ffh
    jne fail
    pop ds
    push ds
    pop es
    mov ah, 08h
    xor dx, dx
    xor cx, cx
    int 13h
    jc fail
    test dl, dl
    jnz fail
    test cl, cl
    jz fail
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
    push word [714h]          ; belongs to the new DOS, not NTVDM flags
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

    ; Drive IRQ1 through the BIOS intercept. No host keyboard input required.
    cli
    mov eax, [15h*4]
    mov [cs:old15], eax
    mov word [15h*4], intercept
    mov [15h*4+2], cs
    mov si, scans
.scan:
    mov al, [cs:si]
    inc si
    mov [cs:scan], al
    mov ah, 55h              ; interrupted caller's AH is not a KEYB16 request
    int 9
    cmp si, held
    jne .next
    mov ah, 12h
    int 16h
    and ax, 0f0fh
    mov [cs:modifiers], ax
.next:
    cmp si, scans_end
    jb .scan
    mov eax, [cs:old15]
    mov [15h*4], eax
    sti
    cmp byte [cs:seen], scans_end-scans
    jne fail
    cmp byte [cs:done], 1
    jne fail
    cmp word [cs:modifiers], 060ch ; right Ctrl and left Alt held
    jne fail
    cmp word [41ch], 20h       ; completion consumed the only translated key
    jne fail
    mov ah, 12h
    int 16h
    test ax, 0f0fh
    jnz fail
    pop bx
    cmp bx, [714h]
    jne fail
    mov cx, 48e0h           ; enhanced Up stays enhanced until legacy read
    mov ah, 5
    int 16h
    test al, al
    jnz fail
    mov ah, 11h
    int 16h
    jz fail
    cmp ax, 48e0h
    jne fail
    xor ah, ah
    int 16h
    cmp ax, 4800h
    jne fail

    mov word [450h], 0
    push word 0b800h
    pop es
    mov byte [es:1], 1eh
    mov ax, 0e58h
    xor bx,bx
    int 10h
    cmp word [es:0], 1e58h
    jne fail
    ; Use actual 40-column stride and scroll a line with its attribute.
    mov ax, 1
    int 10h
    mov word [es:80], 2e59h
    mov dx, 1827h
    xor bx, bx
    mov ah, 2
    int 10h
    mov ax, 0e5ah
    int 10h
    cmp word [es:0], 2e59h
    jne fail
    cmp byte [es:23*80+78], 'Z'
    jne fail
    mov ax, 3
    int 10h
    mov ax, 1112h
    xor bx, bx
    int 10h
    cmp byte [484h], 49
    jne fail
    mov dx, 314fh
    mov ah, 2
    int 10h
    mov ax, 0e51h
    int 10h
    cmp byte [es:48*160+158], 'Q'
    jne fail
    mov ax, 3
    int 10h
passed:
    mov ax, 4c00h
    int 21h
fail_bda:
    sti
fail:
    mov ax, 4c01h
    int 21h

old15 dd 0
scan db 0
seen db 0
done db 0
modifiers dw 0
scans db 30h, 2ah, 36h, 0aah, 1eh, 9eh, 0b6h, 0e0h, 1dh, 38h
held db 0b8h, 0e0h, 9dh
scans_end:
intercept:
    cmp ah, 4fh
    jne .notify
    inc byte [cs:seen]
    mov al, [cs:scan]
    cmp al, 30h              ; consume B, replace all other incoming bytes
    je .consume
    stc
    retf 2
.consume:
    clc
    retf 2
.notify:
    cmp ax, 9102h
    jne .chain
    inc byte [cs:done]
    push ds
    push word 40h
    pop ds
    cmp word [1ch], 22h
    jne .bad
    cmp word [20h], 1e41h   ; right Shift still held after left Shift release
    jne .bad
    mov word [1ch], 20h
    pop ds
    iret
.bad:
    pop ds
    mov byte [cs:done], 80h
    iret
.chain:
    jmp far [cs:old15]

    times 512 db 0
stack_top:
