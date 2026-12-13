; Independently authored experimental guest compatibility service.
; Compatibility: 1613h a_pathname; opt-in /2 supplies 1612h INT13/A20 callback.
; Diagnostics: observe original 1605h results and 21h/4Ch termination caller.
; Interface corroborated with Ralf Brown's Interrupt List entry D-2F1613.
; No Win95/NTDOS instruction or structure is patched.



a_old_2f: dd 0
a_old_21: dd 0
a_versions:
 db 7,'WIN.COM'
a_win_version: dw 0a07h
 db 9,'VMM32.VXD'
a_vmm_version: dw 0a07h
 db 11,'WININIT.EXE'
a_wininit_version: dw 0a07h
 db 12,'CONAGENT.EXE'
a_agent_version: db 7,0
 db 0
a_exit_record: dw 0,0,0,0       ; count, terminating AX, return IP, return CS
a_startup_record: times 9 dw 0 ; count, CX in/out, AX out, DI in, BX/ES, SI/DS out
a_query1612_record: dw 0,0      ; diagnostic count, unchanged underlying AX result
a_callback_record: dw 0,0,0    ; calls, A20 enable failures, actual enable attempts
a_enable1612: db 0
a_old_13: dd 0
a_xms_entry: dd 0
a_delegate_xms: db 0
a_dos7_descriptor: dw 1,a_bios_a20_callback,0
a_pathname: db 'O:\WINDOWS\SYSTEM.DAT',0
a_path_bytes equ $-a_pathname

a_handler:
    pushf
    cmp ax,0e795h
    jne a_ordinary
    cmp bx,095abh
    jne a_ordinary
    mov ax,cs
    mov es,ax
    mov bx,a_exit_record
    xor ax,ax
    popf
    iret
a_ordinary:
    cmp ax,1605h
    je a_observe_startup
    cmp ax,1606h
    je a_end_windows
    cmp ax,1612h
    je a_observe_1612
    cmp ax,1613h
    jne a_chain
    cmp cx,a_path_bytes
    jb a_chain                    ; do not invent success for a short buffer
    push ds
    push si
    push di
    push cs
    pop ds
    mov si,a_pathname
    mov cx,a_path_bytes
    cld
    rep movsb                   ; caller ES:DI, bounded actual a_pathname
    pop di
    pop si
    pop ds
    mov cx,a_path_bytes
    xor ax,ax
    popf
    iret
a_chain:
    popf
    jmp far [cs:a_old_2f]
; Windows supplies its version in DI before creating console agents.
; Keep bootstrap entries unchanged; only subsequent CONAGENT processes differ.
; DI = Windows major:minor. DOS returns the major in AL instead.
a_dos_version:
    mov ax,0008h
    cmp di,045ah
    jae .done
    mov ax,0a07h
    cmp di,040ah
    jae .done
    mov ax,0007h
.done:
    ret
a_end_windows:
    test dl,1                    ; Ignore 286 DOS extender broadcasts.
    jnz a_chain
    mov byte [cs:a_delegate_xms],0
    mov word [cs:a_agent_version],0007h
    jmp a_chain
a_observe_startup:
    test dl,1
    jnz a_chain
    push ax
    call a_dos_version
    ; The DOS 8 loader still needs XMS 88h/89h after the startup broadcast.
    cmp al,8
    setb byte [cs:a_delegate_xms]
    mov [cs:a_agent_version],ax
    pop ax
    inc word [cs:a_startup_record]
    mov [cs:a_startup_record+2],cx
    mov [cs:a_startup_record+8],di
    popf
    pushf
    call far [cs:a_old_2f]
    jcxz .accepted               ; Preserve the predecessor's FLAGS.
    mov byte [cs:a_delegate_xms],0
.accepted:
    mov [cs:a_startup_record+4],cx
    mov [cs:a_startup_record+6],ax
    mov [cs:a_startup_record+10],bx
    mov [cs:a_startup_record+12],es
    mov [cs:a_startup_record+14],si
    mov [cs:a_startup_record+16],ds
    jmp a_return_observed_flags
a_observe_1612:
    inc word [cs:a_query1612_record]
    cmp byte [cs:a_enable1612],0
    je a_observe_original_1612
    mov ax,cs
    mov es,ax
    mov bx,a_dos7_descriptor
    xor ax,ax
    mov [cs:a_query1612_record+2],ax
    popf
    iret
a_observe_original_1612:
    popf
    pushf
    call far [cs:a_old_2f]
    mov [cs:a_query1612_record+2],ax
a_return_observed_flags:
    push bp
    mov bp,sp
    pushf
    pop word [ss:bp+6]
    pop bp
    iret
; DOS owns ordinary version selection from a_versions. Extend only its
; selected 7.00/7.10/8.00 processes to the actual-version query; COMMAND retains NTDOS.
a_version:
    pushf
    cmp ax,3306h
    jne .chain
    popf
    ; INT entry cleared IF. Forward the caller's saved FLAGS, not the
    ; live handler FLAGS, so native AX3306 retains its original contract.
    push bp
    mov bp,sp
    push word [ss:bp+6]
    call far [cs:a_old_21]
    pop bp
    pushf
    push ax
    push cx
    push dx
    push bx
    mov ah,30h
    pushf
    call far [cs:a_old_21]
    cmp ax,0007h
    je .selected
    cmp ax,0a07h
    je .selected
    cmp ax,0008h
    je .selected
    pop bx
    jmp .native
.selected:
    pop bx
    mov bx,ax
.native:
    pop dx
    pop cx
    pop ax
    popf
    jmp a_return_observed_flags
.chain:
    popf
    jmp far [cs:a_old_21]
