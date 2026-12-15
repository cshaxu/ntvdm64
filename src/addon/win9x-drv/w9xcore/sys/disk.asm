a_bios_a20_callback:
    ; Caller DS is descriptor's segment, as required by DOS7's contract.
    ; Delegate to the captured original BIOS vector, never the live VTD hook.
    pushf
    cli
    push cs
    call d_read_vector
    pushf
    pushad
    push ds
    push es
    inc word [cs:a_callback_record]
    ; A20 observation follows unchanged NTDOS EnsureA20On/IsA20Off in
    ; doskrnl/bios/msbio1.asm, not HIMEM's cached A20 flag alone.
    xor ax,ax
    mov es,ax
    mov di,80h
    dec ax
    mov ds,ax
    mov si,90h
    mov cx,8
    cld
    repe cmpsw
    jne a_callback_done
    inc word [cs:a_callback_record+4]
    mov ah,5
    call far [cs:a_xms_entry]
    cmp ax,1
    je a_callback_done
    inc word [cs:a_callback_record+2]
a_callback_done:
    pop es
    pop ds
    popad
    push cs
    pop ds
    popf
    retf
; Only this file-oriented Win95 profile owns these vectors. No kernel patch.
; Existing audited profile has no recorded disk/IRQ TSR hooks.
; Driver owns this finite table, kernel retains only the DOS7 pointer slot.
d_tsr_canary_before db 0a5h
d_tsr_table times 256 db 0
d_tsr_canary_after db 05ah
d_dos_segment dw 0
d_old13 dd 0
d_old19 dd 0
d_old25 dd 0
d_old26 dd 0
d_swap_count dw 0
d_bios_denials dw 0
d_abs_denials dw 0
d_int13:
 pushf
 cmp dl,80h
 jb .chain
 cmp ah,2
 jb .chain
 cmp ah,5
 jbe .deny
 cmp ah,0ah
 jb .chain
 cmp ah,0ch
 ja .chain
.deny:
 inc word [cs:d_bios_denials]
 mov ah,80h
 popf
 push bp
 mov bp,sp
 or word [ss:bp+6],1
 pop bp
 iret                         ; restore caller IF/DF, set only saved carry

.chain:
 popf
 jmp far [cs:d_old13]
d_absolute:
 inc word [cs:d_abs_denials]
 push bp
 mov bp,sp
 push word [ss:bp+6]
 popf                         ; caller flags, while retaining extra FLAGS word
 pop bp
 mov ax,8002h
 stc
 retf                         ; DOS INT25/26 leaves the interrupt FLAGS word
d_swap:
 ; Same DS:DX/ES:BX exchange, shared with the IOS fixed-layout consumer.
 pushf
 cli                            ; publish the full pair before IRQ delivery
 push ax
 push si
 push di
 mov si,ds
 mov di,es
 mov ax,70h
 mov ds,ax
 xchg dx,[0b4h]
 xchg si,[0b6h]
 xchg bx,[106h]
 xchg di,[108h]
 mov ds,si
 mov es,di
 pop di
 pop si
 pop ax
 inc word [cs:d_swap_count]
 popf
 iret
d_int19:
 pushf
 push eax
 push ds
 push es
 mov ax,70h
 mov ds,ax
 xor ax,ax
 mov es,ax
 mov eax,[106h]
 mov [es:13h*4],eax
 pop es
 pop ds
 pop eax
 popf
 jmp far [cs:d_old19]


; Indirect FAR transfer through the sole IOS read slot. Caller supplies a
; FAR return address. All registers, flags and the caller stack survive.
d_read_vector:
 push dword 0
 pushad
 push es
 mov bp,sp
 push word 70h
 pop es
 mov eax,[es:0b4h]
 mov [ss:bp+34],eax
 pop es
 popad
 retf
