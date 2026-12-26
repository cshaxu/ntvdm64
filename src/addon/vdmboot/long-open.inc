; A 716C name would be shortened before 112E. Let DOS allocate its own
; JFT/SFT via 6C00, passing an 8.3 reference valid only during this call.
; The original DS:SI and drive CDS are resolved in the requesting VM.
; W9XLFN holds its request mutex until this nested V86 call returns.
align 2
long_vm dw 0
long_req times 8 dw 0
long_cds dd 0
long_ref db '?:\VDM#LFN',0
long_open:
    pushf
    pushad
    push ds
    push es
    mov bp,sp
    cmp ax,716ch
    jne .pass
    mov al,[si]
    test al,al
    jz .pass
    cmp byte [si+1],':'
    je .explicit
    mov ah,19h
    int 21h
    jmp .drive
.explicit:
    and al,0dfh
    sub al,'A'
    add si,2
.drive:
    movzx bx,al
    cmp bx,25
    ja .pass
    bt word [cs:mask],bx
    jnc .pass
    ; Plain ASCII 8.3 paths stay on the native path. Non-ASCII bytes
    ; require guest conversion even if they fit in an 8.3 component.
    cld
    mov cx,260
.part:
    mov dx,8
.scan:
    lodsb
    test al,al
    jz .pass
    cmp al,'\'
    je .separator
    cmp al,'/'
    je .separator
    cmp al,20h
    jbe .long
    test al,80h
    jnz .long
    cmp al,'.'
    jne .letter
    test dh,dh
    jnz .long
    mov dx,103h
    jmp .next
.letter:
    sub dl,1
    jc .long
.next:
    loop .scan
    jmp .pass
.separator:
    loop .part
    jmp .pass
.long:
    add bl,'A'
    mov [cs:long_ref],bl
    sub bl,'A'
    imul bx,[cs:stride]
    add bx,[cs:cds]
    mov [cs:long_cds],bx
    mov ax,[cs:cds+2]
    mov [cs:long_cds+2],ax
    mov si,[bp+8]
    mov [cs:long_req+10],si
    mov [cs:long_req+12],ds
    push cs
    pop ds
    mov ax,6601h
    int 21h
    jnc .page
    mov bx,1                         ; CP_OEMCP
.page:
    mov [long_req+2],bx
    mov ax,1683h
    int 2fh
    mov [long_vm],bx
    mov bx,[bp+20]
    mov cx,[bp+28]
    mov dx,[bp+24]
    mov [long_req+4],bx
    mov [long_req+6],cx
    mov [long_req+8],dx
    mov word [long_req],5
    mov si,long_ref
    mov di,[bp+4]
    mov ax,6c00h
    int 21h
    mov word [cs:long_vm],0
.result:
    mov [bp+32],ax
    jc .error
    mov [bp+28],cx
    and word [bp+42],-2
    jmp .done
.error:
    or word [bp+42],1
.done:
    pop es
    pop ds
    popad
    popf
    iret
.pass:
    mov ax,7100h
    stc
    jmp .result

long_lookup:
    cmp dword [si+7],'LFN'
    jne path.check
    cmp word [cs:long_vm],0
    je path.check
    mov bl,[si]
    cmp bl,[cs:long_ref]
    jne path.check
    mov ax,1683h
    int 2fh
    cmp bx,[cs:long_vm]
    mov ax,112eh
    jne path.check
    mov word [cs:long_vm],0
    mov al,[cs:long_req+4]
    mov [es:di+2],al
    push cs
    pop ds
    mov si,long_req
    mov ax,[handle]
    db 0c4h,0c4h,58h,2
    mov ax,[si+14]
    test ax,ax
    jnz fail
    mov ax,[si+8]
    mov [bp-14],ax
    mov cx,[si+6]
    mov bx,[si+12]
    mov ax,[si+2]
    push bp
    mov bp,[si+4]
    mov si,long_ref
    clc
    jmp got
