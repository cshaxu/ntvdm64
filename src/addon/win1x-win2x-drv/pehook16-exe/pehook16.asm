cpu 386
bits 16
; Windows 1.01 / 2.03. Fixed shared code, one automatic data segment per task.
code_file equ 1536
code_size equ code_end-entry
data_file equ (code_file+code_size+fixup_bytes+511) & ~511
data_size equ data_end-data_start
image_size equ data_file+data_size+12
section .header vstart=0
db 'MZ'
dw image_size % 512,(image_size+511)/512,0,32,32,0ffffh,0,0200h,0,0,0,40h,0
times 3ch-($-$$) db 0
dd ne
times 512-($-$$) db 0
    mov ax,4c01h
    int 21h
times 1024-($-$$) db 0
ne:
db 'NE',5,0
dw entries-ne,2,0,0,2,2,100h,1000h,0,1,0,2,2,2,12
dw segments-ne,module-ne,module-ne,modules-ne,imports-ne
dd data_file+data_size
dw 0,9
times 64-($-ne) db 0
segments:
dw 3,code_size,0d00h,code_size
dw data_file/512,data_size,0c01h,data_size
module: db 8,'PEHKW101',0,0,0
modules: dw 1,8
imports: db 0,6,'KERNEL',4,'USER'
entries: dw 0
times code_file-($-$$) db 0

; Emit each ordinal fixup with the call it belongs to.
section .code follows=.header align=512 vstart=0
section .fixups follows=.code align=1 vstart=0
dw (fixup_bytes-2)/8
%macro api 2
    db 9ah
%%operand: dw 0ffffh,0
    section .fixups
    dw 103h,%%operand,%1,%2
    section .code
%endmacro
section .code
entry:
    api 1,91                    ; InitTask
    test ax,ax
    jz fail
    mov [argument],bx
    mov [argument+2],es
    push word 0
    api 1,30
    push di                     ; retained for GetModuleFileName
    push di
    api 2,5                     ; InitApp
    test ax,ax
    jz fail
    push ds
    push word cmd_launcher
    push word 128
    api 1,49                    ; GetModuleFileName
    dec ax
    cmp ax,126
    ja fail
    mov bx,ax
    mov byte [cmd_launcher+bx+1],0
    call selected_path
    jnc request
    test ax,ax
    jz resident
fail:
    mov ax,4c01h
    int 21h
done:
    mov ax,4c00h
    int 21h

; Only the request instance replaces its own basename.
request:
    push ds
    pop es
    lea di,[cmd_launcher+bx+1]
.scan:
    dec di
    cmp di,cmd_launcher
    jb fail
    cmp byte [di],92
    jne .scan
    inc di
    cmp di,cmd_launcher+128-11
    ja fail
    cld
    mov si,pif_name
    mov cx,11
    rep movsb
launch_selected_pe:
    call prepare
    jc fail
    jcxz .native
    add cl,3
    mov [tail],cl
    mov [params+4],ds
    mov [params+8],ds
    mov [params+12],ds
    mov dx,cmd_launcher
    mov bx,params
    mov ax,4b00h
    int 21h
    jc fail
    jmp done

.native:
    ; WINOLDAP loads MZ itself. Submit the request to the guest DOS
    ; provider while Windows still owns the desktop.
    push ds
    pop es
    mov [params+4],ds
    mov bx,params
    mov dx,target
    mov ax,0d74bh
    mov cx,'VD'
    mov si,'MB'
    stc
    int 2fh
    jc fail
    test ah,ah
    jnz fail
    mov ah,4ch
    int 21h

; Empty input requests residency. A malformed name must not install a second owner.
selected_path:
    push ds
    push es
    push ds
    pop es
    lds si,[argument]
    mov di,target
    mov ax,ds
    test ax,ax
    jz .reject
    mov cx,124
    xor ah,ah
    cld
.read:
    lodsb
    test al,al
    jz .end
    cmp al,13
    je .end
    cmp al,ah
    je .end
    test ah,ah
    jnz .store
    cmp al,' '
    je .space
    cmp al,9
    je .space
    cmp al,'"'
    jne .store
    cmp di,target
    jne .store
    mov ah,al
    jmp .next
.space:
    cmp di,target
    jne .end
    jmp .next
.store:
    cmp di,target+119
    jae .reject
    stosb
.next:
    loop .read
.reject:
    stc
    jmp .out
.end:
    cmp di,target
    jne .valid
    mov al,ah
    jmp .reject
.valid:
    mov byte [es:di],0
    clc
.out:
    pop es
    pop ds
    ret

; DOS queries in the resident frame bypass the current EXEC dispatcher.
dos:
    cmp byte [cs:busy],0
    je .task
    pushf
    call far [cs:previous]
    ret
.task:
    int 21h
    ret

; Same decision in each instance. Never pass a previously classified result.
prepare:
    call image_kind
    cmp ax,2
    jne .no
    ; True version 5.50 identifies NTDOS. DOS 3.30 lacks 3306h and
    ; interprets AH=53h as BPB conversion, never as a policy query.
    xor bx,bx
    mov ax,3306h
    call dos
    cmp bx,3205h
    jne .guest
    xor bp,bp
    xor si,si
    mov ax,5307h
    call dos
    jc .no
    test al,al
    jnz .no
    jmp .resolve
.guest:
    cmp byte [cs:busy],0
    jne .resolve
    xor cx,cx                    ; native request, no PIF tail
    ret
.resolve:
    push ds
    pop es
    mov si,target
    mov di,path
    mov ax,6000h
    int 21h
    jc .no
    cld
    mov di,path
    mov cx,120
    xor al,al
    repne scasb
    jne .no
    mov byte [di-1],13
    mov cx,di
    sub cx,path+1
    ret
.no:
    stc
    ret

image_kind:
    mov dx,target
    mov ax,3d00h
    call dos
    jc .none
    mov bx,ax
    mov dx,header
    mov cx,64
    mov ah,3fh
    call dos
    jc .reject
    cmp ax,64
    jne .reject
    cmp word [header],5a4dh
    jne .reject
    cmp dword [header+60],64
    jb .reject
    mov dx,[header+60]
    mov cx,[header+62]
    mov ax,4200h
    call dos
    jc .reject
    mov dx,header
    mov cx,26
    mov ah,3fh
    call dos
    jc .reject
    cmp ax,2
    jb .reject
    mov si,1
    cmp word [header],454eh
    je .close
    cmp ax,26
    jne .reject
    cmp dword [header],4550h
    jne .reject
    mov ax,[header+22]
    and ax,2002h
    cmp ax,2
    jne .reject
    mov ax,[header+24]
    mov dx,[header+4]
    cmp dx,14ch
    je .i386
    cmp dx,8664h
    jne .reject
    sub ax,100h
.i386:
    cmp ax,10bh
    jne .reject
    inc si
    jmp .close
.reject:
    xor si,si
.close:
    push si
    mov ah,3eh
    call dos
    pop ax
    ret
.none:
    xor ax,ax
    ret

; Windows keeps the DOS segment. Only a near offset into that segment
; can be exchanged. Leave the fixed block alone if ownership changed.
resident:
    mov [cs:owner],ds
    xor ax,ax
    mov es,ax
    mov eax,[es:84h]
    mov [cs:previous],eax
    push word 0
    push word 0
    push word 96
    api 1,15
    test ax,ax
    jz done
    mov [block],ax
    push ax
    api 1,18
    mov es,dx
    mov di,ax
    sub dx,[cs:previous+2]
    cmp dx,0fffh
    ja .free
    shl dx,4
    add dx,ax
    jc .free
    cmp dx,0fffbh
    ja .free
    mov byte [es:di],0eah
    mov word [es:di+1],observe
    mov [es:di+3],cs
    mov [slot],dx
    mov eax,[cs:previous]
    call swap
    jne .free
.wait:
    push ds
    push word message
    push word 0
    push word 0
    push word 0
    api 2,108
    test ax,ax
    jnz .wait
    mov eax,[cs:previous]
    mov dx,ax
    mov ax,[slot]
    call swap
    jne done
.free:
    push word [block]
    api 1,19
    push word [block]
    api 1,17
    jmp done
swap:
    push word 0
    pop es
    pushf
    cli
    cmp [es:84h],eax
    jne .changed
    mov [es:84h],dx
.changed:
    lahf
    popf
    sahf
    ret

owner dw 0
previous dd 0
busy db 0
observe:
    pushf
    cmp ax,4b00h
    jne .pass
    cmp byte [cs:busy],0
    jne .pass
    inc byte [cs:busy]
    pusha
    push ds
    push es
    call inspect
    jc .resume
    mov bp,sp
    mov ax,[cs:owner]
    mov [bp],ax
    mov [bp+2],ax
    mov word [bp+12],params
    mov word [bp+14],cmd_launcher
.resume:
    pop es
    pop ds
    popa
    dec byte [cs:busy]
.pass:
    popf
    jmp far [cs:previous]

inspect:
    push ds
    lds si,[es:bx+2]
    cmp byte [si],0
    pop ds
    jne .decline
    push ds
    push es
    pop ds
    mov es,[cs:owner]
    mov si,bx
    mov di,params
    mov cx,7
    cld
    rep movsw
    pop ds
    mov si,dx
    mov di,target
    mov cx,120
.copy:
    lodsb
    stosb
    test al,al
    loopnz .copy
    jnz .decline
    cmp di,target+1
    je .decline
    push es
    pop ds
    call prepare
    jc .decline
    mov [path-1],cl
    mov word [params+2],path-1
    mov [params+4],ds
    ret
.decline:
    stc
    ret
code_end:
section .fixups
fixup_bytes equ $-$$
section .data follows=.fixups align=512 vstart=0
data_start:
    times 32 db 0
argument dd 0
cmd_launcher times 128 db 0
pif_name db 'PEHOST.PIF',0
block dw 0
slot dw 0
message times 24 db 0
params dw 0,tail,0,fcb1,0,fcb2,0
fcb1 times 37 db 0
fcb2 times 37 db 0
target times 120 db 0
header times 64 db 0
tail db 0,'/z '
path times 128 db 0
data_end:
section .names follows=.data align=1 vstart=0
db 8,'PEHKW101',0,0,0
