    mov byte [subst_stage],40
    mov bx,ALIAS_DRIVE-'A'+1      ; create the guest alias (one-based)
    mov dx,directory
    mov ax,71aah
    int 21h
    jc subst_failed
    inc byte [subst_stage]
    mov bx,0200h+ALIAS_DRIVE-'A'+1
    mov dx,subst_buffer
    mov ax,71aah
    int 21h
    jc subst_failed
    mov si,subst_buffer
    mov di,directory
    mov cx,10                   ; C:\DPROBE plus NUL
    repe cmpsb
    jne subst_failed
    inc byte [subst_stage]
    mov dx,subst_on
    xor cx,cx
    mov ah,3ch
    int 21h
    jc subst_failed
    mov bx,ax
    mov ah,3eh
    int 21h
.wait_ack:
    mov dx,subst_ack
    mov ax,3d00h
    int 21h
    jnc .ack
    int 28h
    jmp .wait_ack
.ack:
    mov bx,ax
    mov ah,3eh
    int 21h
    mov dx,subst_on
    mov ah,41h
    int 21h
    mov dx,subst_ack
    mov ah,41h
    int 21h
    inc byte [subst_stage]
    mov dx,subst_file
    xor cx,cx
    mov ah,3ch
    int 21h
    jc subst_failed
    mov bx,ax
    mov dx,expected
    mov cx,6
    mov ah,40h
    int 21h
    jc subst_failed
    cmp ax,6
    jne subst_failed
    mov ah,3eh
    int 21h
    inc byte [subst_stage]
    mov dx,subst_local
    mov ax,3d00h
    int 21h
    jc subst_failed
    mov bx,ax
    mov dx,buffer
    mov cx,6
    mov ah,3fh
    int 21h
    jc subst_failed
    cmp ax,6
    jne subst_failed
    mov ah,3eh
    int 21h
    mov si,buffer
    mov di,expected
    mov cx,6
    repe cmpsb
    jne subst_failed
    mov dx,subst_file
    mov ah,41h
    int 21h
    jc subst_failed
    inc byte [subst_stage]
    mov bx,0100h+ALIAS_DRIVE-'A'+1
    mov ax,71aah
    int 21h
    jc subst_failed
    mov bx,0200h+ALIAS_DRIVE-'A'+1
    mov dx,subst_buffer
    mov ax,71aah
    int 21h
    jnc subst_failed
