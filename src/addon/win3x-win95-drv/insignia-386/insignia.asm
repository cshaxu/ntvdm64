cpu 386
bits 32
; VMM cdecl allocation and instance services return zero on failure.
%macro request 2-3 0
    push dword %3
    push dword %2
    int 20h
    dd 10000h + %1
    add esp,8
    cmp eax,1                   ; convert NULL to VMM carry failure
    jb .return
%endmacro

segment _LTEXT public align=16 class=CODE use32
control:
    pushad
    cmp eax,1
    jb .critical
    je .snapshot
    mov edi,[slot]
    cmp eax,7
    je .child
    cmp eax,3
    je .create
    cmp eax,0bh
    je .retire
    cmp eax,17h
    je .notify
    cmp eax,5
    jne .ok
    mov eax,17h                 ; reset NIDDB only on System_Exit
    jmp .notify
.retire:
    test edi,edi
    jz .ok
    btr dword [ebx+edi],0       ; only the first retirement owns a B1 call
    jnc .ok
.notify:
    db 0c4h,0c4h,0b1h
.ok:
    clc
.return:
    popad
    ret
.child:
    mov dword [ebx+edi],0       ; inherited ownership is never valid
    mov eax,9                   ; allocate before the child's BIOS runs
.create:
    clc
    db 0c4h,0c4h,0b1h
    jc .return
    cmp eax,80
    jae .failed
    mov edx,[ebx+4]
    mov [edx+4ach],al
    mov dword [ebx+edi],1
    jmp .ok
.failed:
    stc
    jmp .return
.snapshot:
    mov eax,[reference]
    cmp eax,1
    jb .return
    mov [cds+8],eax
    request 0a6h,identity
    request 0a6h,cds
    jmp .return
.critical:
    request 0a7h,4
    mov [slot],eax
    request 0a8h,4,4            ; shared paragraph-aligned V86 callback
    cmp eax,0ffff0h
    ja .failed
    mov dword [eax],0cbbfc4c4h  ; BF then RETF
    shr eax,4
    mov [callback_ds],ax
    mov eax,2fh
    mov esi,vmd
    int 20h
    dd 10041h
    jmp .return                 ; forward hook status

vmd:
    cmp word [ebp+28],1607h
    jne .chain
    cmp word [ebp+16],0ch
    jne .chain
    cmp word [ebp+24],1
    ja .chain
    jb .instanced
    push word [callback_ds]
    pop word [ebp+60]           ; Client_DS
    mov word [ebp+4],0
    mov word [ebp+28],0
    ret                         ; equal comparison left CF clear
.instanced:
    mov word [ebp+24],1
    clc
    ret
.chain:
    stc
    ret

segment _LDATA public align=16 class=DATA use32
global insignia_ddb
insignia_ddb:
    dd 0, 300h, 100h
    db 'NIDDB   '
    dd 80000000h, control, 0, 0, 0, 0
reference: dd 0, 0, 0
slot: dd 0
callback_ds: dw 0
identity: dd 0, 0, 4ach, 1, 200h
cds:      dd 0, 0, 0, 71, 200h

%ifidn __OUTPUT_FORMAT__,obj
segment _RCODE public align=16 class=RCODE use16
..start:
%endif
bits 16
real_init:
    push es
    mov ah,52h
    int 21h
    mov bx,[es:bx+6ah]          ; DOSWOWDATA.lpCDSBuffer -> DDB reference
    movzx edx,word [es:bx+10]
    shl edx,4
    movzx eax,word [es:bx+8]
    add edx,eax
    pop es
    xor ax,ax
    xor bx,bx
    xor si,si
    ret
