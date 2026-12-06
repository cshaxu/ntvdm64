; Independent Windows 1.01 launch adapter. Build directly with NASM.
bits 16
code_file equ 1536
code_size equ code_end-entry
data_file equ (code_file+(code_storage_end-entry)+511) & ~511
data_size equ data_end-data_start
names_file equ data_file+data_size
image_size equ names_file+names_end-names_start

section .header vstart=0
db 'MZ'
dw image_size % 512, (image_size+511)/512, 0, 32
dw 32, 0ffffh, 0, 0200h, 0, 0, 0, 0040h, 0
times 03ch-($-$$) db 0
dd ne

times 512-($-$$) db 0
    mov ax,4c01h
    int 21h

times 1024-($-$$) db 0
ne:
db 'NE',5,0
dw entries-ne,entries_end-entries
dd 0
dw 2,2,0100h,1000h
dw 0,1,0,2
dw 2,2,names_end-names_start
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd names_file
dw 0,9,0
times 64-($-ne) db 0
segments:
dw code_file/512,code_size,0d10h,code_size
dw data_file/512,data_size,0c11h,data_size
resources:
resident:
db 8,'W1LAUNCH'
dw 0
db 0
modules:
dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0,0
entries_end:
times code_file-($-$$) db 0

%macro api 1
..@call_%1:
    db 09ah
    dw 0ffffh,0
%endmacro

section .code follows=.header align=512 vstart=0
entry:
    api 1
    or ax,ax
    jz fail
    mov [argument],bx
    mov [argument+2],es
    xor ax,ax
    push ax
    api 2
    push di
    api 3
    or ax,ax
    jz fail
    call selected_path
    jc fail
    call image_kind
    cmp al,1
    je load_ne
    mov dx,target
    cmp al,2
    jne dos_exec
    xor bp,bp
    xor si,si
    mov ax,5307h
    int 21h
    jc legacy_exec
    test al,al
    jnz legacy_exec
    call find_comspec
    jc fail
    push ds
    pop es
    mov si,target
    mov di,pe_tail+4
    mov cx,[target_length]
    cld
    rep movsb
    mov byte [es:di],13
    mov al,[target_length]
    add al,3
    mov [pe_tail],al
    mov word [dos_params+2],pe_tail
    mov dx,command_name
    jmp dos_exec
legacy_exec:
    mov dx,target
dos_exec:
    mov [dos_params+4],ds
    mov [dos_params+8],ds
    mov [dos_params+12],ds
    push ds
    pop es
    mov bx,dos_params
    mov ax,4b00h
    int 21h
    jc fail
    xor al,al
    jmp finish
load_ne:
    push ds
    push word kernel_name
    api 4
    or ax,ax
    jz fail
    push ax
    push word 0
    push word 45
    api 5
    mov [loader],ax
    mov [loader+2],dx
    or ax,dx
    jz fail
    mov [win_params+4],ds
    mov [win_params+8],ds
    push ds
    push word target
    push ds
    push word win_params
    call far [loader]
    cmp ax,32
    jb fail
    xor al,al
    jmp finish
fail:
    mov al,1
finish:
    mov ah,4ch
    int 21h

selected_path:
    push ds
    push es
    push ds
    pop es
    lds si,[argument]
    mov di,target
    xor ah,ah
    mov cx,124
    cld
.trim:
    lodsb
    cmp al,' '
    je .next_space
    cmp al,9
    je .next_space
    cmp al,'"'
    jne .copy
    mov ah,'"'
    lodsb
    dec cx
.copy:
    test al,al
    jz .end
    cmp al,13
    je .end
    cmp al,ah
    je .end
    test ah,ah
    jnz .store
    cmp al,' '
    je .end
    cmp al,9
    je .end
.store:
    stosb
    lodsb
.next_space:
    loop .advance
    jmp .bad
.advance:
    cmp di,target
    je .trim
    jmp .copy
.end:
    mov ax,di
    sub ax,target
    jz .bad
    cmp ax,119
    ja .bad
    mov [es:target_length],ax
    xor al,al
    stosb
    pop es
    pop ds
    clc
    ret
.bad:
    pop es
    pop ds
    stc
    ret

image_kind:
    xor si,si
    mov dx,target
    mov ax,3d00h
    int 21h
    jc .done
    mov bx,ax
    mov dx,header
    mov cx,64
    mov ah,3fh
    int 21h
    jc .close
    cmp ax,64
    jne .close
    cmp word [header],5a4dh
    jne .close
    mov dx,[header+60]
    mov cx,[header+62]
    or cx,cx
    jnz .seek
    cmp dx,64
    jb .close
.seek:
    mov ax,4200h
    int 21h
    jc .close
    mov dx,header
    mov cx,26
    mov ah,3fh
    int 21h
    jc .close
    cmp ax,2
    jb .close
    cmp word [header],454eh
    je .ne
    cmp ax,26
    jne .close
    cmp word [header],4550h
    jne .close
    cmp word [header+2],0
    jne .close
    cmp word [header+4],014ch
    jne .close
    cmp word [header+24],010bh
    jne .close
    mov ax,[header+22]
    and ax,2002h
    cmp ax,2
    jne .close
    mov si,2
    jmp .close
.ne:
    mov si,1
.close:
    mov ah,3eh
    int 21h
.done:
    mov ax,si
    ret

find_comspec:

    ; Use the DOS environment belonging to this Win16 task.
    api 6
    or ax,ax
    jz .missing
    mov es,ax
    mov ax,[es:2ch]
    cmp ax,1
    jbe .missing
    dec ax
    mov es,ax
    mov cx,[es:3]
    cmp cx,0800h
    ja .missing
    cmp byte [es:0],'M'
    je .bounded
    cmp byte [es:0],'Z'
    jne .missing
.bounded:
    shl cx,4
    inc ax
    mov es,ax
    xor di,di
.next:
    cmp cx,9
    jb .missing
    cmp byte [es:di],0
    je .missing
    mov si,comspec_key
    push cx
    mov cx,8
    repe cmpsb
    pop cx
    je .value
    sub di,si
    add di,comspec_key
    xor ax,ax
    repne scasb
    jne .missing
    jmp .next
.value:
    sub cx,8
    mov si,di
    xor ax,ax
    repne scasb
    jne .missing
    mov cx,di
    sub cx,si
    cmp cx,2
    jb .missing
    cmp cx,128
    ja .missing
    mov di,command_name
    push ds
    push es
    pop ds
    pop es
    rep movsb
    push es
    pop ds
    clc
    ret
.missing:
    stc
    ret

code_end:
dw 6
%macro fixup 3
    db 3, 1
    dw ..@call_%1+1, %2, %3
%endmacro
fixup 1, 1, 91                 ; KERNEL INITTASK
fixup 2, 1, 30                 ; KERNEL WAITEVENT
fixup 3, 2, 5                  ; USER INITAPP
fixup 4, 1, 47                 ; KERNEL GETMODULEHANDLE
fixup 5, 1, 50                 ; KERNEL GETPROCADDRESS
fixup 6, 1, 37                 ; KERNEL GETCURRENTPDB
code_storage_end:

section .data follows=.code align=512 vstart=0
data_start:
    times 32 db 0
argument dd 0
loader dd 0
kernel_name db 'KERNEL',0
comspec_key db 'COMSPEC='
command_name times 128 db 0
target_length dw 0
target times 120 db 0
header times 64 db 0
dos_params dw 0,empty_tail,0,fcb1,0,fcb2,0
win_params dw 0,empty_tail,0,show,0,0,0
empty_tail db 0,13
pe_tail db 0,'/z '
    times 120 db 0
show dw 2,1
fcb1 times 37 db 0
fcb2 times 37 db 0
data_end:

section .names follows=.data align=1 vstart=0
names_start:
db 8,'W1LAUNCH'
dw 0
db 0
names_end:
