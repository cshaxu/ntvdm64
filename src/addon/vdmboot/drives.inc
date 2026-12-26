stride dw 58h
mask dd 0
sda dd 0
cds dd 0
old2f dd 0
; Bind the live DOS tables at shell startup. Only redirect non-system drives.
setup:
    cmp word [cs:old2f+2],0
    jne .ok
    ; A shorter LASTDRIVE limits redirected letters, not local EXEC.
    movzx cx,byte [es:bx+21h]
    cmp cx,3
    jb .bad
    cmp cx,26
    ja .bad
    mov eax,1
    shl eax,cl
    dec eax
    and [cs:mask],eax
    mov [cs:sda],si
    mov [cs:sda+2],ds
    les di,[es:bx+16h]
    mov [cs:cds],di
    mov [cs:cds+2],es

    mov word [cs:stride],58h
    cmp word [es:di+51h*2],'C:'
    jne .wide
    mov word [cs:stride],51h
.wide:
    xor ebx,ebx
.loop:
    bt [cs:mask],ebx
    jnc .skip
    mov ax,bx
    add al,'A'
    mov ah,':'
    mov [es:di],ax
    mov word [es:di+2],5ch
    mov word [es:di+43h],0c000h
    mov dword [es:di+45h],-1
    mov word [es:di+49h],0ffffh
    mov word [es:di+4fh],2
.skip:
    inc bx
    add di,[cs:stride]
    cmp bx,cx
    jb .loop
    xor ax,ax
    mov ds,ax
    mov eax,[2fh*4]
    mov [cs:old2f],eax
    mov word [2fh*4],mux
    mov [2fh*4+2],cs
; Install after the real DOS kernel has initialized its vector table.
    push ds
    push word 0f000h
    pop ds
    mov dx,0ed00h
    mov ax,2533h
    int 21h
    pop ds
    xor ax,ax
    int 33h
    cmp ax,0ffffh
    jne .bad
.ok:
    clc
    ret
.bad:
    stc
    ret
mux:
    cmp ax,0d74ch
    jne .exec
    cmp bx,4c46h
    jne chain
    cmp cx,1
    jne chain
    mov ax,bx
    mov dx,cs
    mov bx,long_open
    clc
    retf 2
.exec:
    cmp ax,0d74bh
    jne .redirect
    cmp cx,'VD'
    jne chain
    cmp si,'MB'
    jne chain
    cmp byte [cs:dosonly],0
    je classify
    stc
    retf 2
.redirect:
    cmp ah,11h
    jne chain
    test al,al
    jnz handler
    mov al,0ffh
    iret
chain:
    jmp far [cs:old2f]
handler:
    push bp
    mov bp,sp
    push ds
    push es
    push di
    push si
    push bx
    push dx
    push cx
    cld
    lds si,[cs:sda]
    mov bx,[si+10h]
    mov [cs:pdb],bx
    cmp al,0ch
    je free
    cmp al,21h
    je byhandle
    cmp al,6
    jb path
    cmp al,0bh
    ja path
byhandle:
    cmp word [es:di+7],3737h
    jne other
    mov bx,cs
    cmp [es:di+9],bx
    jne other
    cmp al,6
    je close
    cmp al,7
    je commit
    cmp al,21h
    je seek
    cmp al,8
    je read
    cmp al,9
    je read
    jmp unsupported
path:
    ; DOS 3.x puts both path buffers and the search block 12 bytes earlier.
    add si,9eh
    cmp byte [cs:stride],51h
    jne .resolved
    sub si,0ch
.resolved:
    cmp al,1ch
    je nextfind
    cmp word [si+1],5c3ah
    jne other
    movzx bx,byte [si]
    sub bx,'A'
    cmp bx,25
    ja other
    bt word [cs:mask],bx
    jnc other
    cmp al,23h
    jae .extended
    jmp .path
.extended:
    cmp al,2eh
    jne other
.path:
    cmp al,2eh
    jne .check
    cmp dword [si+3],'VDM#'
    je long_lookup
.check:
    call check_path
    jnz denied
    cmp al,11h
    jne .dispatch
    add si,80h
    call check_path
    jnz denied
    sub si,80h
.dispatch:
    cmp al,1
    je rmdir
    cmp al,3
    je mkdir
    cmp al,0eh
    je setattr
    cmp al,11h
    je rename
    cmp al,13h
    je delete
    cmp al,1bh
    je first
    cmp al,17h
    je create
    cmp al,2eh
    je extended
    cmp al,16h
    je open
    cmp al,0fh
    je attr
    cmp al,5
    je chdir
unsupported:
    mov ax,1
    jmp fail
denied:
    mov ax,5
    jmp fail
; Use the original mount argument space to pass each canonical DOS path.
; Keep the SFT and DOS table pointers intact across the VDD call.
check_path:
    push ax
    push ds
    push es
    push si
    push di
    push cx
    push cs
    pop es
    mov di,root
    mov cx,64
    rep movsw
    mov word [cs:req],3
    mov [cs:req+2],ax
    call send
    cmp word [cs:req+14],0
    pop cx
    pop di
    pop si
    pop es
    pop ds
    pop ax
    ret
other:
    pop cx
    pop dx
    pop bx
    pop si
    pop di
    pop es
    pop ds
    pop bp
    jmp chain
attr:
    mov dx,si
    xor ax,ax
    db 0c4h,0c4h,50h,01h
    jc fail
    mov ax,cx
    jmp success

%include "long-open.inc"
chdir:
    mov dx,si
    xor ax,ax
    db 0c4h,0c4h,50h,1
    jc .err
    test cl,10h
    jz .err
    movzx di,byte [si]
    sub di,'A'
    imul di,[cs:stride]
    add di,[cs:cds]
    mov es,[cs:cds+2]
    mov bx,si
.findend:
    cmp byte [bx],0
    je .found
    inc bx
    mov cx,bx
    sub cx,si
    cmp cx,67
    jae .err
    jmp .findend
.found:
    mov cx,67
.copy:
    lodsb
    stosb
    test al,al
    loopnz .copy
    jmp success
.err:
    mov ax,3
    jmp fail
create:
    mov byte [es:di+2],2
    mov cx,[bp+8]
    and cx,27h
    push bp
    test byte [bp+9],1
    jnz .new
    db 0c4h,0c4h,50h,3
    jmp got
.new:
    db 0c4h,0c4h,50h,22h
    jmp got
extended:
    mov bx,[si+2e1h-9eh]
    mov cx,[si+2ddh-9eh]
    push cx
    mov dx,si
    xor ax,ax
    db 0c4h,0c4h,50h,1
    pop dx
    jc .missing
    mov ax,dx
    and ax,0fh
    cmp al,1
    je .existing
    cmp al,2
    jne .exists
    mov word [bp-14],3
    jmp create
.exists:
    mov ax,80
    jmp fail
.missing:
    cmp ax,2
    jne fail
    test dl,10h
    jz fail
    mov word [bp-14],2
    jmp create
.existing:
    mov word [bp-14],1
    jmp open2
open:
    mov bx,[bp+8]
open2:
    and bx,7fh
    mov [es:di+2],bl
    xor ax,ax
    push bp
    db 0c4h,0c4h,50h,12h
got:
    jc .err
    mov [es:di+19h],bp
    pop bp
    jmp .ok
.err:
    pop bp
    jmp fail
.ok:
    ; DOS reserves handle SFTs itself. An unused FCB slot needs its owner
    ; and reference count before DOS can resolve the next record request.
    cmp word [es:di],0
    jne .linked
    inc word [es:di]
    mov dx,[cs:pdb]
    mov [es:di+31h],dx
.linked:
    mov [es:di+1bh],ax
    mov [es:di+11h],cx
    mov [es:di+13h],bx
    mov dword [es:di+15h],0
    mov al,[si]
    sub al,'A'
    mov ah,80h
    mov [es:di+5],ax
    mov word [es:di+7],3737h
    mov [es:di+9],cs
    mov byte [es:di+4],20h
    jmp success
close:
    dec word [es:di]
    jnz success
    push bp
    mov ax,[es:di+1bh]
    mov bp,[es:di+19h]
    mov cx,-1
    mov dx,cx
    db 0c4h,0c4h,50h,02h
    pop bp
    jc fail
    jmp success
read:
    push ax
    lds dx,[si+0ch]
    mov bx,[es:di+17h]
    mov si,[es:di+15h]
    mov ax,[es:di+1bh]
    push bp
    mov bp,[es:di+19h]
    push bx
    mov bx,sp
    cmp word [ss:bx+4],1109h
    pop bx
    je .write
    or bp,bp
    db 0c4h,0c4h,50h,16h
    jmp .done
.write:
    or bp,bp
    db 0c4h,0c4h,50h,1eh
.done:
    pop bp
    pop dx
    jc fail
    add [es:di+15h],ax
    adc word [es:di+17h],0
    mov [bp-14],ax
    cmp dl,9
    jne success
    mov eax,[es:di+15h]
    cmp eax,[es:di+11h]
    jbe success
    mov [es:di+11h],eax
success:
    and word [bp+6],0fffeh
    jmp done
fail:
    or word [bp+6],1
done:
    pop cx
    pop dx
    pop bx
    pop si
    pop di
    pop es
    pop ds
    pop bp
    iret

free:
    mov al,[es:di]
    sub al,'A'
    cmp al,25
    ja other
    movzx bx,al
    bt word [cs:mask],bx
    jnc other
    db 0c4h,0c4h,50h,0eh
    jc fail
    mov ah,al
    mov [bp-12],bx
    mov [bp-10],dx
    mov [bp-14],cx
    mov bx,si
    mov al,bl
    jmp success
first:
    mov dx,si
    mov bx,24dh-9eh
    cmp byte [cs:stride],51h
    jne .attribute
    mov bx,23ah-92h
.attribute:
    movzx cx,byte [si+bx]
    mov di,si
    add di,100h
    mov bx,[si]
    or bl,80h
    sub bl,'A'
    mov [di],bl
    mov [di+12],cl
    db 0c4h,0c4h,50h,09h
    jc fail
    jmp result
nextfind:
    lea di,[si+100h]
    movzx bx,byte [di]
    and bx,1fh
    bt word [cs:mask],bx
    jnc other
    mov eax,[di+13]
    mov [cs:buf],eax
    mov eax,[di+17]
    mov [cs:buf+4],eax
    db 0c4h,0c4h,50h,0bh
    jc fail
result:
    mov eax,[cs:buf]
    mov [di+13],eax
    mov eax,[cs:buf+4]
    mov [di+17],eax
    push ds
    pop es
    push cs
    pop ds
    add di,21
    mov bx,di
    mov cx,11
    mov al,' '
    rep stosb
    mov al,[buf+21]
    stosb
    xor ax,ax
    mov cx,5
    rep stosw
    mov eax,[buf+22]
    stosd
    xor ax,ax
    stosw
    mov eax,[buf+26]
    stosd
    mov di,bx
    mov si,buf+30
    cmp byte [si],'.'
    jne .name
    movsb
    cmp byte [si],'.'
    jne success
    movsb
    jmp success
.name:
    lodsb
    test al,al
    jz success
    cmp al,'.'
    jne .char
    lea di,[bx+8]
    jmp .name
.char:
    stosb
    jmp .name

mkdir:
    mov dx,si
    xor bx,bx
    xor si,si
    db 0c4h,0c4h,50h,4
    jc fail
    jmp success
rmdir:
    mov dx,si
    db 0c4h,0c4h,50h,6
    jc fail
    jmp success
setattr:
    mov dx,si
    mov al,1
    mov cx,[bp+8]
    db 0c4h,0c4h,50h,1
    jc fail
    jmp success
rename:
    push ds
    pop es
    lea di,[si+80h]
    mov ax,[di]
    cmp ax,[si]
    jne .bad
    cmp byte [di+2],5ch
    jne .bad
    mov dx,si
    db 0c4h,0c4h,50h,17h
    jc fail
    jmp success
.bad:
    mov ax,17
    jmp fail
delete:
    mov dx,si
    db 0c4h,0c4h,50h,5
    jc fail
    jmp success
commit:
    push bp
    mov ax,[es:di+1bh]
    mov bp,[es:di+19h]
    db 0c4h,0c4h,50h,27h
    pop bp
    jc fail
    jmp success
seek:
    push bp
    mov ax,[es:di+1bh]
    mov bp,[es:di+19h]
    mov bx,2
    db 0c4h,0c4h,50h,0
    pop bp
    jc fail
    mov [bp-12],dx
    mov [es:di+15h],ax
    mov [es:di+17h],dx
    jmp success
