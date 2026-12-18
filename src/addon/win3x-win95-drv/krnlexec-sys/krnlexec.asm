cpu 386
; Independently authored NTDOS Windows-kernel EXEC compatibility provider.
; No disk writes, no guest instruction patches, no DOSONLY changes.
bits 16
org 0
    dd -1
    dw 8000h
    dw strategy, interrupt
    db 'KRNLEXEC'
request dd 0
old21 dd 0
old23 dd 0
old2f dd 0
info:
    dw 1
dosdata dw 0
flagoff dw 0
matches dw 0
busy db 0
break_state db 0
armed db 0
matched db 0
saved_ss dw 0
saved_sp dw 0
path dd 0
handle dw 0
filesize dd 0
nepos dd 0
entrypos dd 0
headerbytes dd 0
nrpos dd 0
nrleft dw 0
exports db 0
exit_name db 'EXITKERNEL'
version_name db 'GETVERSION'
init_name db 'INITTASK'
signature db 0eh,1fh,0beh,0,0,81h,0c6h,0ffh,1,81h,0e6h,0,0feh,2eh,81h,3ch,4eh,45h
module db 6,'KERNEL',0,0
mz times 64 db 0
stub times 128 db 0
ne times 64 db 0
names times 258 db 0
stack times 1024 db 0
stack_end:

strategy:
    mov [cs:request],bx
    mov [cs:request+2],es
    retf
interrupt:
    pushf
    pushad
    push ds
    push es
    push cs
    pop ds
    cld
    les bx,[request]
    cmp byte [es:bx+2],0
    je initialize
    mov word [es:bx+3],8103h
.return:
    pop es
    pop ds
    popad
    popf
    retf

; Call DOS without recursing through our own hook.
dos:
    pushf
    call far [cs:old21]
    ret

; A pending mark belongs only to the immediate EXEC, never a later request.
cancel:
    push ax
    push bx
    push es
    cmp byte [cs:armed],0
    je .done
    mov es,[cs:dosdata]
    mov bx,[cs:flagoff]
    mov byte [es:bx],0
    call release_mark
.done:
    pop es
    pop bx
    pop ax
    ret

; The mark is consumed before DOS creates the child's PSP. Complete its
; ownership at the next DOS entry, not after a potentially nonlocal EXEC.
; DOS saves INT23 in the child PSP: remove only our own saved hook as well
; as the live vector, so termination cannot resurrect a stale callback.
release_mark:
    pushad
    push ds
    push es
    mov byte [cs:armed],0
    mov ax,3523h
    call dos
    mov ax,es
    push cs
    pop dx
    cmp ax,dx
    jne .psp
    cmp bx,break_handler
    jne .psp
    lds dx,[cs:old23]
    mov ax,2523h
    call dos
.psp:
    mov ah,51h
    call dos
    mov es,bx
    cmp word [es:0eh],break_handler
    jne .done
    mov ax,cs
    cmp [es:10h],ax
    jne .done
    mov eax,[cs:old23]
    mov [es:0eh],eax
.done:
    pop es
    pop ds
    popad
    ret
break_handler:
    pushf
    call cancel
    popf
    jmp far [cs:old23]

query_hook:
    pushf
    cmp ax,0e7a2h
    jne .chain
    cmp bx,4b45h
    jne .chain
    popf
    mov ax,4b45h
    push cs
    pop es
    mov di,info
    iret
.chain:
    popf
    jmp far [cs:old2f]

exec_hook:
    pushf
    ; Seeing the consumed zero relinquishes ownership before nested calls.
    push ax
    push bx
    push es
    mov es,[cs:dosdata]
    mov bx,[cs:flagoff]
    cmp byte [es:bx],0
    jne .checked
    cmp byte [cs:armed],0
    je .checked
    call release_mark
.checked:
    pop es
    pop bx
    pop ax
    cmp ax,4b00h
    jne .chain
    cmp byte [cs:busy],0
    jne .chain
    call cancel
    mov byte [cs:busy],1
    pushad
    push ds
    push es
    mov [cs:path],dx
    mov [cs:path+2],ds
    cli
    mov [cs:saved_ss],ss
    mov [cs:saved_sp],sp
    mov ax,cs
    mov ss,ax
    mov sp,stack_end
    sti
    push cs
    pop ds
    cld
    ; File inspection must not be abandoned on our private stack by DOS's
    ; extended break checking. AH=33 is a no-break dispatcher fast path.
    mov ax,3300h
    call dos
    mov [break_state],dl
    xor dl,dl
    mov ax,3301h
    call dos
    mov byte [matched],0
    call inspect
    mov dl,[break_state]
    mov ax,3301h
    call dos
    cli
    mov ss,[saved_ss]
    mov sp,[saved_sp]
    pop es
    pop ds
    popad
    mov byte [cs:busy],0
    cmp byte [cs:matched],0
    je .chain
    ; Save the currently installed Ctrl+C handler, which belongs to the
    ; caller PSP, not the CONFIG.NT loader. DOS restores it on child exit.
    pushad
    push ds
    push es
    mov es,[cs:dosdata]
    mov bx,[cs:flagoff]
    cmp byte [es:bx],0
    jne .already
    mov ax,3523h
    call dos
    mov ax,es
    push cs
    pop dx
    cmp ax,dx
    jne .save23
    cmp bx,break_handler
    je .mark
.save23:
    mov [cs:old23],bx
    mov [cs:old23+2],es
    push cs
    pop ds
    mov dx,break_handler
    mov ax,2523h
    call dos
.mark:
    push cs
    pop ds
    mov es,[dosdata]
    mov bx,[flagoff]
    cmp byte [es:bx],0
    jne .already
    mov byte [es:bx],1
    mov byte [armed],1
.already:
    inc word [cs:matches]
    pop es
    pop ds
    popad
    ; Preserve the original EXEC return frame and PDB_Exit/INT22 identity.
    ; Win386's return does not promise to preserve an added wrapper frame.
.chain:
    popf
    jmp far [cs:old21]

; EAX absolute file offset, CX exact length, DS:DX output. All seeks and
; reads must fit the actual file; short reads are never accepted.
read_at:
    push dx
    push cx
    movzx ecx,cx
    mov edx,eax
    add edx,ecx
    jc .bad
    cmp edx,[filesize]
    ja .bad
    mov edx,eax
    shr eax,16
    mov cx,ax
    mov ax,4200h
    mov bx,[handle]
    call dos
    pop cx
    pop dx
    jc .ret
    push cx
    mov ah,3fh
    call dos
    pop cx
    jc .ret
    cmp ax,cx
    jne .fail
    clc
.ret: ret
.bad:
    pop cx
    pop dx
.fail:
    stc
    ret

inspect:
    lds dx,[path]
    mov ax,3d00h
    call dos
    push cs
    pop ds
    jc .return
    mov [handle],ax
    mov bx,ax
    xor cx,cx
    xor dx,dx
    mov ax,4202h
    call dos
    jc .close
    mov [filesize],ax
    mov [filesize+2],dx
    xor eax,eax
    mov cx,64
    mov dx,mz
    call read_at
    jc .close
    cmp word [mz],5a4dh
    jne .close
    mov eax,[mz+60]
    cmp eax,64
    jb .close                  ; already-hidden pointer is not a candidate
    mov [nepos],eax
    mov cx,64
    mov dx,ne
    call read_at
    jc .close
    cmp word [ne],454eh
    jne .close
    cmp byte [ne+36h],2
    jne .close
    test word [ne+0ch],8000h   ; KERNEL is a library module
    jz .close
    cmp word [ne+1eh],0        ; kernel has no imported modules
    jne .close
    cmp word [ne+1ch],0
    je .close
    movzx eax,word [ne+26h]
    cmp eax,64
    jb .close
    add eax,[nepos]
    jc .close
    mov cx,9
    mov dx,names
    call read_at
    jc .close
    push ds
    pop es
    mov si,names
    mov di,module
    mov cx,9
    repe cmpsb
    jne .close
    movzx eax,word [mz+8]
    shl eax,4
    mov [headerbytes],eax
    movzx edx,word [mz+16h]
    shl edx,4
    add eax,edx
    movzx edx,word [mz+14h]
    add eax,edx
    mov [entrypos],eax
    mov cx,128
    mov dx,stub
    call read_at
    jc .close
    mov si,stub
    mov di,signature
    mov cx,18
.pattern:
    mov ax,si
    sub ax,stub
    cmp ax,3
    je .skip
    cmp ax,4
    je .skip
    mov al,[si]
    cmp al,[di]
    jne .close
.skip:
    inc si
    inc di
    loop .pattern
    ; Validate the embedded align-up operand as an address, not a version.
    movzx eax,word [stub+3]
    add eax,1ffh
    and eax,0fe00h
    movzx edx,word [mz+16h]
    shl edx,4
    add eax,edx
    add eax,[headerbytes]
    cmp eax,[nepos]
    jne .close
    ; Segment table must be contained before any segment data is consumed.
    movzx eax,word [ne+22h]
    cmp eax,64
    jb .close
    movzx edx,word [ne+1ch]
    shl edx,3
    add eax,edx
    add eax,[nepos]
    jc .close
    cmp eax,[filesize]
    ja .close
    ; The stable exported API distinguishes KERNEL from ordinary modules
    ; named KERNEL. Version strings and file identities are not consulted.
    mov eax,[ne+2ch]
    mov [nrpos],eax
    mov ax,[ne+20h]
    mov [nrleft],ax
    mov byte [exports],0
.export:
    cmp word [nrleft],3
    jb .close
    mov eax,[nrpos]
    mov cx,1
    mov dx,names
    call read_at
    jc .close
    movzx cx,byte [names]
    or cx,cx
    jz .close
    add cx,3
    cmp cx,[nrleft]
    ja .close
    mov eax,[nrpos]
    mov dx,names
    call read_at
    jc .close
    sub [nrleft],cx
    movzx eax,cx
    add [nrpos],eax
    jc .close
    movzx bx,byte [names]
    mov ax,[names+bx+1]
    mov si,names+1
    push ds
    pop es
    cmp ax,2
    jne .version
    cmp bx,10
    jne .close
    mov di,exit_name
    mov cx,10
    repe cmpsb
    jne .close
    or byte [exports],1
    jmp .more
.version:
    cmp ax,3
    jne .init
    cmp bx,10
    jne .close
    mov di,version_name
    mov cx,10
    repe cmpsb
    jne .close
    or byte [exports],2
    jmp .more
.init:
    cmp ax,91
    jne .more
    cmp bx,8
    jne .close
    mov di,init_name
    mov cx,8
    repe cmpsb
    jne .close
    or byte [exports],4
.more:
    cmp byte [exports],7
    jne .export
    mov byte [matched],1
.close:
    mov bx,[handle]
    mov ah,3eh
    call dos
.return:
    ret

resident_end:
xms dd 0
xms_enabled db 0
initialize:
    mov ax,3521h
    int 21h
    mov [old21],bx
    mov [old21+2],es
    push ds
    mov ax,1203h
    int 2fh
    mov ax,ds
    pop ds
    mov [dosdata],ax
    les bx,[old21]
    ; Require NTDOS's unhooked low-memory INT21 trampoline. Load before
    ; SFTCON/COMPAT95. Follow its actual far-pointer operand, not a map offset.
    cmp ax,[old21+2]
    jne .reject
    cmp byte [es:bx+2],0e8h
    jne .reject
    cmp word [es:bx+5],0ff2eh
    jne .reject
    cmp byte [es:bx+7],2eh
    jne .reject
    mov si,[es:bx+8]
    mov ax,[es:si+2]
    push ax
    mov ax,4300h
    int 2fh
    cmp al,80h
    jne .no_xms
    mov ax,4310h
    int 2fh
    mov [xms],bx
    mov [xms+2],es
    mov ah,5
    call far [xms]
    cmp ax,1
    jne .no_xms
    mov byte [xms_enabled],1
.no_xms:
    pop ax
    cmp ax,0ffffh
    jne .code
    cmp byte [xms_enabled],1
    jne .reject
.code:
    mov es,ax
    ; Locate EXEC's one-shot xchg and corroborate both adjacent variables,
    ; the BOP classification service and the DOS-load branch. Unique only.
    xor bx,bx
    xor bp,bp
.scan:
    cmp word [es:bx],8636h
    jne .next
    cmp byte [es:bx+2],6
    jne .next
    cmp word [es:bx+5],0c00ah
    jne .next
    cmp word [es:bx+7],2575h
    jne .next
    cmp dword [es:bx+9],01e246c6h
    jne .next
    ; Check opcode separately (the displacement is intentionally variable).
    cmp word [es:bx+22],8036h
    jne .next
    cmp byte [es:bx+24],3eh
    jne .next
    mov ax,[es:bx+3]
    cmp ax,40h
    jb .next
    cmp ax,0fffch
    ja .next
    inc ax
    cmp [es:bx+25],ax
    jne .next
    cmp byte [es:bx+27],1
    jne .next
    inc ax
    cmp [es:bx+33],ax
    jne .next
    cmp word [es:bx+30],8036h
    jne .next
    cmp byte [es:bx+32],3eh
    jne .next
    cmp byte [es:bx+35],0
    jne .next
    cmp dword [es:bx+40],0754c4c4h
    jne .next
    cmp dword [es:bx+46],00e246c6h
    jne .next
    sub ax,2
    mov [flagoff],ax
    inc bp
.next:
    inc bx
    cmp bx,0ffc0h
    jb .scan
    cmp bp,1
    jne .reject
    call release_xms
    mov ax,352fh
    int 21h
    mov [old2f],bx
    mov [old2f+2],es
    mov dx,query_hook
    mov ax,252fh
    int 21h
    mov dx,exec_hook
    mov ax,2521h
    int 21h
    les bx,[request]
    mov word [es:bx+3],0100h
    mov word [es:bx+14],resident_end
    mov [es:bx+16],cs
    jmp interrupt.return
.reject:
    call release_xms
    les bx,[request]
    mov word [es:bx+3],810ch
    mov word [es:bx+14],0
    mov [es:bx+16],cs
    jmp interrupt.return
release_xms:
    cmp byte [xms_enabled],0
    je .return
    mov byte [xms_enabled],0
    mov ah,6
    call far [xms]
.return:
    ret
