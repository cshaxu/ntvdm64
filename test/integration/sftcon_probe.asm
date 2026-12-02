bits 16
org 100h
    mov ax,0e7a1h
    mov bx,5346h
    int 2fh
    cmp ax,5346h
    jne fail
    cmp word [es:di],1
    jne fail
    inc byte [stage]
    mov bp,3
.round:
    mov si,handles
    mov cx,10
.open:
    push cx
    mov dx,con_name
    mov ax,3d00h
    int 21h
    jc fail
    mov [si],ax
    mov bx,ax
    call lookup
    cmp dword [es:di+17h],204e4f43h
    jne fail
    add si,2
    pop cx
    loop .open
    mov si,handles
    mov cx,10
.close:
    mov bx,[si]
    mov ah,3eh
    int 21h
    jc fail
    add si,2
    loop .close
    dec bp
    jnz .round
    inc byte [stage]
    mov ax,0e7a1h
    mov bx,5346h
    int 2fh
    mov ax,[es:di+2]
    mov [marked_before],ax
    mov dx,nul_name
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    push bx
    call lookup
    ; A reused entry may retain our old marker. Opening NUL must not create
    ; a new marker; the diagnostic count must remain unchanged instead.
    pop bx
    mov ah,3eh
    int 21h
    mov ax,0e7a1h
    mov bx,5346h
    int 2fh
    mov ax,[marked_before]
    cmp ax,[es:di+2]
    jne fail
    inc byte [stage]
    mov si,con_name
    mov ax,6c00h
    xor bx,bx
    xor cx,cx
    mov dx,1
    int 21h
    jc fail
    mov bx,ax
    push bx
    call lookup
    cmp dword [es:di+17h],204e4f43h
    jne fail
    pop bx
    mov ah,3eh
    int 21h
    inc byte [stage]
    mov dx,data_name
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,payload
    mov cx,8
    mov ah,40h
    int 21h
    jc fail
    cmp ax,8
    jne fail
    mov ah,3eh
    int 21h
    mov dx,data_name
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    mov dx,buffer
    mov cx,8
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,8
    jne fail
    mov ah,3eh
    int 21h
    cmp dword [buffer],54465341h
    jne fail
    cmp dword [buffer+4],21313343h
    jne fail
    inc byte [stage]
    mov dx,missing
    mov ax,3d00h
    int 21h
    jnc fail
    cmp ax,2
    jne fail
    mov ax,0e7a1h
    mov bx,5346h
    int 2fh
    cmp word [es:di+4],0
    jne fail
    mov dx,ok_name
    jmp result
fail:
    mov dx,bad_name
result:
    ; DOS process exit alone is not acceptance: persist stage and stats.
    mov sp,0fff0h
    mov ah,3ch
    xor cx,cx
    int 21h
    jc .exit
    mov bx,ax
    mov dx,stage
    mov cx,1
    mov ah,40h
    int 21h
    mov ah,3eh
    int 21h
.exit:
    mov ax,4c00h
    int 21h
lookup:
    mov ax,1220h
    int 2fh
    jc fail
    xor bx,bx
    mov bl,[es:di]
    mov ax,1216h
    int 2fh
    jc fail
    ret
stage db 1
marked_before dw 0
handles times 10 dw 0
con_name db 'CON',0
nul_name db 'NUL',0
data_name db 'SFTDATA.TMP',0
missing db 'NO-SUCH.SFT',0
payload db 'ASFTC31!'
buffer times 8 db 0
ok_name db 'SFT.OK',0
bad_name db 'SFT.BAD',0
