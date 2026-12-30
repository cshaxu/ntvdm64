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
classify:
    pushf
    pushad
    push ds
    push es
    cld
    mov bp,sp
    ; Probe in the reserved real-mode stack, separate from redirector I/O.
    ; DOS programs must not pay for a V86 execution stack.
    push cs
    pop es
    mov di,3800h-132
    call .program
    cmp ax,1
    je .pass
    test ax,ax
    jnz .error
    smsw ax
    test al,1
    jz .local
    ; DOS allocation may reenter the redirector or another EXEC. Resolve
    ; again from the caller's DS:DX directly into this VM's private frame.
    mov bx,64
    mov ah,48h
    int 21h
    jc .error
    mov es,ax
    mov di,1024-132
    call .program
    test ax,ax
    jnz .discard
.local:
    ; CMDSVC sees 124 bytes including CR. The preceding request header
    ; is dead now and becomes part of the downward-growing stack.
    mov [es:di+128],bp
    mov [es:di+130],ss
    push di
    mov cx,124
    xor al,al
    repne scasb
    pop si
    jne .discard
    dec di
    mov bx,[bp+20]
    mov ds,[bp]
    mov dx,[bx]
    mov bp,si
    lds si,[bx+2]
    lodsb
    movzx ax,al
    cmp ax,cx
    ja .discard
    mov cx,ax
    rep movsb
    mov byte [es:di],13
    mov ax,es
    mov ss,ax
    mov sp,bp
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
    mov ax,es
    or ax,di
    jz .unavailable
    push es
    push di
    mov bp,sp
    xor ax,ax
    call far [bp]
    cmp eax,4e544d56h
    jne .noApi
    mov ax,9
    call far [bp]
    lea sp,[bp+4]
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
.noApi:
    add sp,4
.unavailable:
    pop es
    pop bx
.failed:
    stc
.return:
    mov bp,sp
    mov di,ss
    lss sp,[bp+128]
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
.discard:
    mov ax,es
    mov bx,cs
    cmp ax,bx
    je .error
    mov ah,49h
    int 21h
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

; ES:DI points at the 128-byte path with a VDMFAT request just below.
.program:
    mov ds,[bp+2]
    mov si,[bp+24]
    push di
    mov ax,6000h
    int 21h
    pop di
    jc .dos
    cli
    cld
    movzx bx,byte [es:di]
    sub bx,'A'
    cmp bx,2
    je .native
    cmp bx,25
    ja .dos
    bt word [cs:mask],bx
    jnc .dos
.native:
    push es
    pop ds
    lea si,[di-16]
    mov word [si],4
    call send_packet
    mov ax,[si+14]
    ret
.dos:
    mov ax,1
    ret
