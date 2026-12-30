; Historical test control, superseded by COMPAT95's DOS version table.
; Run in the installed Windows directory. The original WININIT.EXE performs
; all renames and VMM32 assembly. Supply DOS 7's actual-version result only
; while that child is alive, then restore INT 21h on both EXEC outcomes.
bits 16
org 100h

    cli
    mov ax,cs
    mov ss,ax
    mov sp,stack_top
    sti
    mov ds,ax
    mov es,ax
    mov bx,(image_end-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jc failed
    mov ax,cs
    mov [parameters+4],ax
    mov [parameters+8],ax
    mov [parameters+12],ax
    ; WININIT derives its INI location from argv[0]. Supply the full DOS
    ; path of the executable in the selected current Windows directory.
    mov si,program
    mov di,full_path
    mov ax,6000h
    int 21h
    jc failed

    mov ax,3521h
    int 21h
    mov [previous],bx
    mov [previous+2],es
    mov dx,version_query
    mov ax,2521h
    int 21h
    push cs
    pop es
    mov dx,full_path
    mov bx,parameters
    mov ax,4b00h
    int 21h
    push cs
    pop ds
    jc .restore
    mov ah,4dh
    int 21h
    test ah,ah
    jnz .restore
    mov [result],al
.restore:
    lds dx,[previous]
    mov ax,2521h
    int 21h
    push cs
    pop ds
    mov al,[result]
    mov ah,4ch
    int 21h

failed:
    mov ax,4c01h
    int 21h

version_query:
    cmp ax,3306h
    jne .chain
    pushf
    call far [cs:previous]
    mov bx,7
    iret
.chain:
    jmp far [cs:previous]

previous dd 0
result db 1
program db 'WININIT.EXE',0
full_path times 128 db 0
parameters dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
align 2
times 256 db 0
stack_top:
image_end:
