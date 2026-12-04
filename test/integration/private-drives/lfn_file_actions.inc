; Actual DOS LFN requests. Stage-coded failure exits preserve failure location.
    mov byte [lfn_stage],20
    mov dx,lfn_directory
    mov ax,7139h
    int 21h
    jc lfn_file_failed
    inc byte [lfn_stage]
    mov si,lfn_original
    mov bx,42h
    xor cx,cx
    mov dx,10h
    xor di,di
    mov ax,716ch
    int 21h
    jc lfn_file_failed
    mov bx,ax
    mov dx,expected
    mov cx,6
    mov ah,40h
    int 21h
    jc lfn_file_failed
    cmp ax,6
    jne lfn_file_failed
    mov ah,3eh
    int 21h
    jc lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_original
    mov di,lfn_renamed
    mov ax,7156h
    int 21h
    jc lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_original
    xor bx,bx
    mov ax,7143h
    int 21h
    jnc lfn_file_failed
    cmp ax,2
    jne lfn_file_failed
    mov dx,lfn_renamed
    xor bx,bx
    mov ax,7143h
    int 21h
    jc lfn_file_failed
    inc byte [lfn_stage]
    mov si,lfn_renamed
    mov bx,40h
    xor cx,cx
    mov dx,1
    xor di,di
    mov ax,716ch
    int 21h
    jc lfn_file_failed
    mov bx,ax
    mov dx,buffer
    mov cx,6
    mov ah,3fh
    int 21h
    jc lfn_file_failed
    cmp ax,6
    jne lfn_file_failed
    mov ah,3eh
    int 21h
    jc lfn_file_failed
    mov si,buffer
    mov di,expected
    mov cx,6
    repe cmpsb
    jne lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_wildcard
    xor cx,cx
    mov si,1
    mov di,lfn_find_data
    mov ax,714eh
    int 21h
    jc lfn_file_failed
    mov bx,ax
    mov ax,71a1h
    int 21h
    jc lfn_file_failed
    mov si,lfn_find_data+44
    mov di,lfn_leaf
    mov cx,lfn_leaf_end-lfn_leaf
    repe cmpsb
    jne lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_renamed
    mov bx,1
    mov cx,1                    ; readonly
    mov ax,7143h
    int 21h
    jc lfn_file_failed
    mov dx,lfn_renamed
    xor si,si
    xor cx,cx
    mov ax,7141h
    int 21h
    jnc lfn_file_failed
    cmp ax,5                    ; access denied, not success or host fallback
    jne lfn_file_failed
    mov dx,lfn_renamed
    mov bx,1
    xor cx,cx
    mov ax,7143h
    int 21h
    jc lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_renamed
    xor si,si
    xor cx,cx
    mov ax,7141h
    int 21h
    jc lfn_file_failed
    mov dx,lfn_renamed
    xor bx,bx
    mov ax,7143h
    int 21h
    jnc lfn_file_failed
    cmp ax,2
    jne lfn_file_failed
    inc byte [lfn_stage]
    mov dx,lfn_directory
    mov ax,713ah
    int 21h
    jc lfn_file_failed
