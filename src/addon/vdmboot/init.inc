old50 dd 0
arm50:
    pushf
    cmp word [cs:old50+2],0
    je .probe
    popf
    ret
.probe:
    push ds
    push ax
    xor ax,ax
    mov ds,ax
    mov ax,[2eh*4+2]
    test ax,ax
    jz .done
    ; DOS high can leave INT 2E at the HMA default until a shell owns it.
    cmp ax,0ffffh
    jne .low
    cmp ax,[86h]
    je .bound
.low:
    cmp ax,0c000h
    jae .done
    cmp word [2eh*4],0
    je .bound
    cmp ax,[23h*4+2]
    jne .psp
    cmp ax,[22h*4+2]
    je .bound
.psp:
    mov ds,ax
    cmp word [0],20cdh
    push word 0
    pop ds
    jne .done
.bound:
    mov ax,[86h]
    cmp ax,0ffffh
    je .high
    cmp ax,0c000h
    jae .done
.high:
    test ax,ax
    jz .done
    cli
    mov [cs:old50+2],ax
    mov ax,[84h]
    mov [cs:old50],ax
    mov word [84h],init50
    mov [86h],cs
.done:
    pop ax
    pop ds
    popf
    ret
init50:
    ; COMMAND may only use built-ins. Once it owns INT 2E, bind on
    ; its first DOS request. The HMA default still needs the EXEC boundary.
    cmp ax,4b00h
    je .activate
    push ds
    push word 0
    pop ds
    cmp word [2eh*4+2],0ffffh
    pop ds
    jne .activate
    jmp far [cs:old50]
.activate:
    pushf
    pushad
    push ds
    push es
    push word 0
    pop ds
    cli
    mov eax,[cs:old50]
    mov [84h],eax

    sti
    mov ah,52h
    int 21h
    push es
    push bx
    mov ax,5d06h
    int 21h
    pop bx
    pop es

    call setup
    jnc .installed
    mov byte [cs:dosonly],1
.installed:
    cmp byte [cs:dosonly],0
    jne .restore
    push word 0
    pop ds
    cli
    mov word [84h],execute
    mov [86h],cs
.restore:
    pop es
    pop ds
    popad
    popf
    cmp byte [cs:dosonly],0
    jne original

; Only EXEC load-and-run is eligible. The guest shell has already chosen
; the file and expanded its search path. DOS retains all other requests.
execute:
    cmp ax,4b00h
    je classify
original:
    jmp far [cs:old50]

dosonly db 1
vmapi dd 0
classify:
    pushf
    pushad
    push ds
    push es
    cld
    mov bp,sp
    mov si,dx
    push cs
    pop es
    mov di,root
    mov ax,6000h
    int 21h
    jc .pass
    cli
    movzx bx,byte [cs:root]
    sub bx,'A'
    cmp bx,2
    je .localPath
    cmp bx,25
    ja .pass
    bt word [cs:mask],bx
    jnc .pass
.localPath:
    mov word [cs:req],4
    call send
    cmp word [req+14],1
    je .pass
    cmp word [req+14],0
    jne .error
    ; CMDSVC reads exactly 124 bytes including a required CR. Keep
    ; command, handles and caller opcode together in the caller VM.
    push cs
    pop es
    mov di,root
    mov cx,124
    xor al,al
    repne scasb
    jne .error
    dec di
    mov bx,[bp+20]
    mov ds,[bp]
    push word [bx]
    lds si,[bx+2]
    lodsb
    movzx ax,al
    cmp ax,cx
    pop dx
    ja .error
    mov cx,ax
    rep movsb
    mov byte [es:di],13
    mov bx,ss
    mov bp,sp
    smsw ax
    test al,1
    jz .real
    ; COMMAND's resident stack cannot hold the command and return frame.
    ; Concurrent V86 calls each need a private stack across the host wait.
    push dx
    mov bx,64
    mov ah,48h
    int 21h
    pop dx
    jc .error
    mov bx,ss
    mov ss,ax
    mov sp,1024
    jmp .local
.real:
    ; Real COMMAND may have a very short stack. Use the reserved UMB
    ; below the disk stack while the real-mode worker is suspended.
    push cs
    pop ss
    mov sp,3800h
.local:
    push bx
    push bp
    sub sp,124
    mov di,sp
    push ss
    pop es
    push cs
    pop ds
    mov si,root
    mov cx,62
    rep movsw
    sti
    mov ah,51h
    int 21h
    push bx
    test dx,dx
    jnz .environment
    mov es,bx
    mov dx,[es:2ch]
.environment:
    push dx
    smsw ax
    test al,1
    jz .ready
    mov ax,1684h
    mov bx,7f80h
    xor di,di
    mov es,di
    int 2fh
    mov [cs:vmapi],di
    mov [cs:vmapi+2],es
    mov ax,es
    or ax,di
    jz .unavailable
    xor ax,ax
    call far [cs:vmapi]
    cmp eax,4e544d56h
    jne .unavailable
    mov ax,9
    call far [cs:vmapi]
    jc .unavailable
.ready:
    pop es
    push ss
    pop ds
    mov si,sp
    add si,2
    push dword -1
    push dword -1
    push dword -1
    mov bp,sp
    push word 0cbh
    push dword 0854c4c4h
    mov di,sp
    push cs
    push word .resume
    push ss
    push di
    mov ah,19h
    int 21h
    xor ah,ah
    retf
.resume:
    lea sp,[bp+12]
    pop bx
    jc .failed
    lds si,[cs:sda]
    cmp [si+10h],bx
    jne .failed
    ; DOS AH=4Dh consumes its own exit word, including a zero status.
    xor ah,ah
    mov [si+14h],ax
    clc
    jmp .return
.unavailable:
    pop es
    pop bx
.failed:
    stc
.return:
    mov bp,sp
    mov di,ss
    lss sp,[bp+124]
    pushf
    mov bx,cs
    cmp di,bx
    je .restored
    push ax
    mov es,di
    mov ah,49h
    int 21h
    pop ax
.restored:
    popf
    mov bp,sp
    jc .error
    cmp word [bp+32],4b00h
    je .success
    mov [bp+32],ax
.success:
    and word [bp+42],-2
    jmp .unwind
.error:
    mov bp,sp
    or word [bp+42],1
    mov word [bp+32],5
.unwind:
    pop es
    pop ds
    popad
    popf
    iret
.pass:
    ; A multiplex request may never fall through to DOS MZ loading.
    cmp word [bp+32],4b00h
    jne .error
    pop es
    pop ds
    popad
    popf
    jmp original
