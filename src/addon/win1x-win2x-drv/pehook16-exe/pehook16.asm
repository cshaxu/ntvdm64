cpu 386
; PE execution adapter for Windows 1.01 and 2.03.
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
dw code_file/512,code_size,0d00h,code_size
dw data_file/512,data_size,0c01h,data_size
resources:
resident:
db 8,'PEHKW101'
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
    jz die
    mov [argument],bx
    mov [argument+2],es
    xor ax,ax
    push ax
    api 2
    mov [instance],di
    push di
    api 3
    or ax,ax
    jz die
    call locate_installation
    jc die
    call selected_path
    jnc launch_selected_pe

resident_entry:
    xor ax,ax
    mov es,ax
    mov ax,[es:84h]
    mov [receipt],ax
    mov ax,[es:86h]
    mov [receipt+2],ax
    mov [cs:module_ds],ds
    mov ax,[receipt]
    mov [cs:old21],ax
    mov ax,[receipt+2]
    mov [cs:old21+2],ax
    ; Allocate a fixed block owned by this probe; no original code is written.
    xor ax,ax
    push ax
    push ax
    mov ax,96
    push ax
    api 4
    mov [handles],ax
    test ax,ax
    jz .write
    push ax
    api 5
    mov [receipt+12],ax
    mov [receipt+14],dx
    mov bx,dx
    sub bx,[receipt+2]
    jc .freeone
    cmp bx,0fffh
    ja .freeone
    shl bx,4
    add bx,ax
    jc .freeone
    cmp bx,0fff0h
    ja .freeone
    mov [relayoffset],bx
    mov es,dx
    mov di,ax
    mov si,relay
    push ds
    push cs
    pop ds
    mov cx,relay_end-relay
    cld
    rep movsb
    pop ds
    mov di,[receipt+12]
    mov ax,[relayoffset]
    add ax,relay_count-relay
    mov [es:di+relay_counter_disp-relay],ax
    mov word [es:di+relay_jump_ptr-relay],observe
    mov [es:di+relay_jump_ptr-relay+2],cs
    xor ax,ax
    mov es,ax
    pushf
    cli
    mov ax,[receipt]
    cmp [es:84h],ax
    jne .unarmflags
    mov ax,[receipt+2]
    cmp [es:86h],ax
    jne .unarmflags
    mov ax,[relayoffset]
    mov [es:84h],ax
    mov word [receipt+24],1
    popf
.wait:
    push ds
    push word message
    xor ax,ax
    push ax
    push ax
    push ax
    api 8
    or ax,ax
    jnz .wait
.restore_hook:
    xor ax,ax
    mov es,ax
    pushf
    cli
    mov ax,[relayoffset]
    cmp [es:84h],ax
    jne .unarmflags
    mov ax,[receipt+2]
    cmp [es:86h],ax
    jne .unarmflags
    mov ax,[receipt]
    mov [es:84h],ax
    popf
    jmp .freeone
.unarmflags:
    popf
    cmp word [receipt+24],0
    jne .write
.freeone:
    push word [handles]
    api 6
    push word [handles]
    api 7
.write:
    mov ax,4c00h
    int 21h
die:
    mov ax,4c01h
    int 21h
relay:
    pushf
    db 02eh,0ffh,006h
relay_counter_disp:
    dw 0
    popf
    db 0eah
relay_jump_ptr:
    dw 0,0
relay_count:
    dw 0
relay_end:

; The relay arrives here with the original DOS interrupt frame.
observe:
    pushf
    cmp ax,4b00h
    jne .pass
    cmp byte [cs:busy],0
    jne .pass
    mov byte [cs:busy],1
    pusha
    push ds
    push es
    mov bp,sp
    push bp
    call inspect_exec
    pop bp
    jc .restore
    mov ax,[cs:module_ds]
    mov [bp],ax
    mov [bp+2],ax
    mov word [bp+12],new_params
    mov word [bp+14],bridge
.restore:
    pop es
    pop ds
    popa
    mov byte [cs:busy],0
.pass:
    popf
    jmp far [cs:old21]

dos:
    push bp
    pushf
    call far [cs:old21]
    pop bp
    ret

inspect_exec:
    ; Preserve the original parameter block contents other than the tail.
    mov es,[cs:module_ds]
    mov si,dx
    mov di,new_tail+1
    mov cx,120
    cld
.copy_name:
    lodsb
    test al,al
    jz .copied
    stosb
    loop .copy_name
    stc
    ret
.copied:
    mov ax,di
    sub ax,new_tail+1
    jz .decline
    mov [es:new_tail],al
    mov byte [es:di],13
    mov cx,7
    mov si,[bp+12]
    mov ds,[bp]
    mov di,new_params
    rep movsw

    ; This isolated proof accepts targets without a command tail.
    lds si,[es:new_params+2]
    cmp byte [si],0
    jne .decline
    mov ds,[cs:module_ds]
    mov word [new_params+2],new_tail
    mov [new_params+4],ds
    mov byte [new_tail+1+119],0
    mov si,new_tail+1
    xor bx,bx
    mov bl,[new_tail]
    mov byte [bx+si],0
    mov dx,si
    mov ax,3d00h
    call dos
    jc .decline
    mov bx,ax
    mov dx,header
    mov cx,64
    mov ah,3fh
    call dos
    jc .close_fail
    cmp ax,64
    jne .close_fail
    cmp word [header],5a4dh
    jne .close_fail
    mov dx,[header+60]
    mov cx,[header+62]
    or cx,cx
    jnz .seek
    cmp dx,64
    jb .close_fail
.seek:
    mov ax,4200h
    call dos
    jc .close_fail
    mov dx,header
    mov cx,26
    mov ah,3fh
    call dos
    jc .close_fail
    cmp ax,26
    jne .close_fail
    cmp dword [header],4550h
    jne .close_fail
    mov ax,[header+22]
    and ax,2002h
    cmp ax,2
    jne .close_fail
    cmp word [header+4],014ch
    jne .amd64
    cmp word [header+24],010bh
    jne .close_fail
    jmp .valid
.amd64:
    cmp word [header+4],8664h
    jne .close_fail
    cmp word [header+24],020bh
    jne .close_fail
.valid:
    mov ah,3eh
    call dos
    mov ax,5307h
    xor si,si
    push bp
    xor bp,bp
    call dos
    pop bp
    jc .decline
    test al,al
    jnz .decline
    mov si,new_tail+1
    call qualify_path
    jc .decline
    mov [new_tail],cl
    mov di,new_tail+1
    rep movsb
    mov byte [es:di],13
    clc
    ret
.close_fail:
    mov ah,3eh
    call dos
.decline:
    stc
    ret

module_ds dw 0
old21 dd 0
busy db 0

locate_installation:
    push word [instance]
    push ds
    push word bridge
    push word 128
    api 9                         ; KERNEL GetModuleFileName
    test ax,ax
    jz .invalid
    cmp ax,128
    jae .invalid
    mov si,bridge
    mov di,bridge
    add si,ax
    mov byte [si],0
.find_directory:
    cmp si,di
    jbe .invalid
    dec si
    cmp byte [si],92
    jne .find_directory
    inc si
    sub si,di
    cmp si,116
    ja .invalid
    mov cx,si
    mov si,bridge
    push ds
    pop es
    mov di,cmd_launcher
    cld
    rep movsb
    mov si,command_file
    mov cx,command_file_size
    rep movsb
    clc
    ret
.invalid:
    stc
    ret

launch_selected_pe:
    call image_kind
    cmp al,2
    jne die
    xor bp,bp
    xor si,si
    mov ax,5307h
    int 21h
    jc die
    test al,al
    jnz die

    mov si,target
    call qualify_path
    jc die
    mov al,cl
    add al,3
    mov [pe_tail],al
    mov di,pe_tail+4
    rep movsb
    mov byte [es:di],13
    mov [dos_params+4],ds
    mov [dos_params+8],ds
    mov [dos_params+12],ds
    mov dx,cmd_launcher
    mov bx,dos_params
    mov ax,4b00h
    int 21h
    jc die
    mov ax,4c00h
    int 21h

; Qualify the selected path before the COMMAND PIF changes directories.
; DOS Name Translate writes up to 128 bytes including the NUL.
; Return DS:SI at the qualified path and CX as its command-tail length.
qualify_path:
    push ds
    pop es
    mov di,qualified_path
    mov ax,6000h
    int 21h
    jc .done
    cld
    mov di,qualified_path
    mov cx,120
    xor al,al
    repne scasb
    jne .long
    mov si,qualified_path
    mov cx,di
    sub cx,qualified_path+1
    clc
.done:
    ret
.long:
    stc
    ret
selected_path:
    push ds
    push es
    push ds
    pop es
    lds si,[argument]
    mov ax,ds
    test ax,ax
    jz .bad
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
    jne .amd64
    cmp word [header+24],010bh
    jne .close
    jmp .executable
.amd64:
    cmp word [header+4],8664h
    jne .close
    cmp word [header+24],020bh
    jne .close
.executable:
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

code_end:
dw 9
%macro fixup 3
    db 3, 1
    dw ..@call_%1+1, %2, %3
%endmacro
fixup 1, 1, 91
fixup 2, 1, 30
fixup 3, 2, 5
fixup 4, 1, 15
fixup 5, 1, 18
fixup 6, 1, 19
fixup 7, 1, 17
fixup 8, 2, 108
fixup 9, 1, 49
code_storage_end:

section .data follows=.code align=512 vstart=0
data_start:
    times 32 db 0
message times 24 db 0
bridge times 128 db 0
new_params times 14 db 0
new_tail times 128 db 0
header times 64 db 0
relayoffset dw 0
sizes dw 96,96,96,96,256,512,1024,2048
handles times 8 dw 0
receipt times 44 db 0
argument dd 0
instance dw 0
cmd_launcher times 128 db 0
command_file db 'PEHOST.PIF',0
command_file_size equ $-command_file
qualified_path times 128 db 0
target times 120 db 0
dos_params dw 0,pe_tail,0,fcb1,0,fcb2,0
pe_tail db 0,'/z '
    times 120 db 0
fcb1 times 37 db 0
fcb2 times 37 db 0
data_end:

section .names follows=.data align=1 vstart=0
names_start:
db 8,'PEHKW101'
dw 0
db 0
names_end:
