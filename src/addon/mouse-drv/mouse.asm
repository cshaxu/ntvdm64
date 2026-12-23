cpu 386
; One Windows mouse bridge. USER owns drawing, DOS owns the physical IRQ.
bits 16
%ifdef MOUSE_GUEST_TEST
code equ 0
data equ 0
%else
org 0
db 'MZ'
dw (end_image-$$) % 512,(end_image-$$+511)/512,0,4,0,0xffff
dw 0,0,0,0,0,40h,0
times 3ch-($-$$) db 0
dd ne
times 1024-($-$$) db 0
ne:
    db 'NE',5,1
    dw exports-ne,end_exports-exports
    dd 0
    dw 8001h,2,0,0,init-code,1,0,0
    dw 2,0,end_image-description
    dw segments-ne,names-ne,names-ne,exports-ne,exports-ne
    dd description
    dw 5,4,0,0402h,0,0,0,0
segments:
    dw (code-$$)/16,end_code-code,140h,end_code-code
    dw (data-$$)/16,end_data-data,41h,end_data-data
names: db 5,'MOUSE',0,0,3,'WEP',8,0,0
exports:
    db 4,0ffh
%macro entry 1
    db 3,0cdh,3fh,1
    dw %1-code
%endmacro
    entry inquire
    entry enable
    entry disable
    entry get_vector
    db 3,0,1,0ffh             ; skip 5..7
    entry wep
    db 0
end_exports:
align 16,db 0
code:
%endif

; Windows patches the first three bytes for automatic data.
%macro enter_win 0
    mov ax,ds
    nop
    inc bp
    push bp
    mov bp,sp
    push ds
    mov ds,ax
    push si
    push di
%endmacro
%macro leave_win 1
    pop di
    pop si
    pop ds
    pop bp
    dec bp
    retf %1
%endmacro

init:
    pusha
    push es
    mov ax,1686h
    int 2fh
    test ax,ax
    setz byte [protected_mode-data]
    jz .probe
    mov word [real_callback-data],real_callback_entry-code
    mov [real_callback-data+2],cs
    mov word [info-data+4],0
    mov dword [info-data+6],00020002h
.probe:
    call provider_query
    pop es
    popa
    mov ax,1
    retf
inquire:
    enter_win
    les di,[bp+6]
    mov si,info-data
    mov cx,7
    cld
    rep movsw
    mov ax,14
    leave_win 4
get_vector:
    enter_win
    cmp byte [info-data],1
    sbb ax,ax
    or al,71h
    leave_win 0
provider_query:
    mov byte [info-data],0
    mov ax,24h
    xor bx,bx
    xor si,si
    call mouse_call
    jc .out
    neg bx
    sbb byte [info-data],0
.out: ret

; SI carries a real segment, never a protected selector. DOSX cannot
; reflect 14h. Give each simulation its own 50-byte register image.
mouse_call:
    cmp byte [protected_mode-data],0
    jne .pm
    push es
    mov es,si
    int 33h
    mov si,es
    pop es
    clc
    ret
.pm:
    push word 33h
    call simulate
    ret
simulate:
    push bp
    mov bp,sp
    push di
    push es
    times 3 push dword 0
    push word 0
    push si
    push word 200h
    push word 0
    push ax
    push word 0
    push cx
    push word 0
    push dx
    push word 0
    push bx
    times 4 push dword 0
    push ss
    pop es
    mov di,sp
    mov bx,[bp+4]
    mov ax,300h
    xor cx,cx
    int 31h
    jc .out
    mov di,sp
    mov bx,[ss:di+16]
    mov dx,[ss:di+20]
    mov cx,[ss:di+24]
    mov ax,[ss:di+28]
    mov si,[ss:di+34]
.out:
    lea sp,[bp-4]
    pop es
    pop di
    pop bp
    ret 2

; Exactly one registration can exist. Keep obligations until release succeeds.
enable:
    enter_win
    mov eax,[bp+6]
    mov [event_proc-data],eax
    cmp byte [enabled-data],0
    jne .ok
    call cleanup
    jc .fail
    call provider_query
    cmp byte [info-data],0
    je .fail
    cmp byte [protected_mode-data],0
    je .direct
    push ds
    push ds
    pop es
    push cs
    pop ds
    mov si,callback-code
    mov di,callback_regs-data
    mov ax,303h
    int 31h
    pop ds
    jc .fail
    mov [real_callback-data],dx
    mov [real_callback-data+2],cx
    inc byte [allocated-data]
    mov ax,1600h
    int 2fh
    and al,7fh
    cmp al,3
    jb .direct
    mov ax,1607h
    mov bx,0ch
    xor cx,cx
    xor si,si
    push word 2fh
    call simulate
    jc .undo
    jcxz .shared
.direct:
    call exchange
    jc .undo
    mov [old_mask-data],cx
    mov [irq_prev-data],dx
    mov [irq_prev-data+2],si
    mov byte [installed-data],1
    jmp .hide
.shared:
    mov ax,400h
    int 31h
    inc dl
    mov [irq_vector-data],dl
    mov bl,dl
    mov ax,204h
    int 31h
    jc .undo
    mov [irq_prev-data],dx
    mov [irq_prev-data+2],cx
    mov cx,cs
    mov dx,desktop_irq-code
    call set_irq
    jc .undo
    mov byte [installed-data],2
.hide:
    mov ax,2
    xor si,si
    call mouse_call
    jc .undo
    mov word [enabled-data],0101h    ; enable only after acquiring the hide
.ok:
    mov ax,1
    jmp .out
.undo:
    call cleanup
.fail:
    xor ax,ax
.out:
    leave_win 4
exchange:
    mov ax,14h
    mov cx,1fh
    mov dx,[real_callback-data]
    mov si,[real_callback-data+2]
    jmp mouse_call
set_irq:
    mov bl,[irq_vector-data]
    mov ax,205h
    int 31h
    ret
disable:
    enter_win
    call cleanup
    leave_win 0
wep:
    enter_win
    call cleanup
    mov ax,1
    leave_win 2
cleanup:
    mov byte [enabled-data],0
    mov dx,[irq_prev-data]
    cmp byte [installed-data],1
    jb .show
    ja .irq
    mov si,[irq_prev-data+2]
    mov cx,[old_mask-data]
    mov ax,0ch
    call mouse_call
    jmp .released
.irq:
    mov cx,[irq_prev-data+2]
    call set_irq
.released:
    jc .out
    mov byte [installed-data],0
.show:
    test byte [hide_owned-data],1
    jz .free
    mov ax,1
    xor si,si
    call mouse_call
    jc .out
    dec byte [hide_owned-data]
.free:
    cmp byte [allocated-data],0
    je .out
    mov cx,[real_callback-data+2]
    mov dx,[real_callback-data]
    mov ax,304h
    int 31h
    jc .out
    dec byte [allocated-data]
.out: ret

%macro preserve 0
    pushfd
    pushad
    push ds
    push es
%endmacro
%macro restore 0
    pop es
    pop ds
    popad
    popfd
%endmacro
; Each level keeps a separate exchange record across the previous ISR.
desktop_irq:
    times 2 push dword 0
    pushf
    push cs
    push word .return-code
    push dword 0
    preserve
    mov bp,sp
    db 0b8h
.data_selector: dw 0ffffh
    mov ds,ax
    mov eax,[irq_prev-data]
    mov [bp+40],eax
    cmp byte [enabled-data],0
    je .chain
    call exchange
    jc .chain
    inc word [bp+50]
    mov [bp+52],cx
    mov [bp+54],dx
    mov [bp+56],si
.chain:
    restore
    retf
.return:
    preserve
    mov bp,sp
    cmp word [bp+40],0
    je .out
    mov ds,[cs:.data_selector-code]
    mov cx,[bp+42]
    mov dx,[bp+44]
    mov si,[bp+46]
    mov ax,0ch
    call mouse_call
.out:
    restore
    add sp,8
    iret

; DPMI shares a callback image. Complete real RETF, then protect that
; continuation against nested USER calls with an invocation-local copy.
callback:
    preserve
    mov ax,[si]
    mov [es:di+42],ax
    mov ax,[si+2]
    mov [es:di+44],ax
    add word [es:di+46],4
    push es
    pop ds
    sub sp,50
    mov si,di
    push ss
    pop es
    mov di,sp
    mov cx,12
    cld
    rep movsd
    movsw
    push ds
    pop es
    mov ax,[ss:di-22]
    mov cx,[ss:di-26]
    mov dx,[ss:di-30]
    call dispatch_event
    mov bp,sp
    mov es,[bp+50]             ; saved ES and low DI in preserve frame
    mov di,[bp+54]
    push ss
    pop ds
    mov si,bp
    mov cx,12
    cld
    rep movsd
    movsw
    add sp,50
    restore
    iret
real_callback_entry:
    pushf
    pusha
    push ds
    push es
    db 0beh
.data_selector: dw 0ffffh
    mov ds,si
    call dispatch_event
    pop es
    pop ds
    popa
    popf
    retf
dispatch_event:
    cmp byte [enabled-data],0
    je .out
    and ax,1fh
    jz .out
    cmp dword [event_proc-data],0
    je .out
    mov bp,ax
    push cx
    push dx
    mov ax,26h
    xor si,si
    call mouse_call
    pop si
    pop ax
    jc .out
    test bx,bx
    jnz .out
    mov di,cx
    mov bx,dx
    call normalize
    mov di,bx
    mov bx,ax
    mov ax,si
    call normalize
    mov cx,ax
    mov ax,bp
    test al,1
    jz .send
    or ah,80h
.send:
    mov dx,2
    call far [event_proc-data]
.out: ret
normalize:
    test ax,ax
    js .zero
    test di,di
    jz .zero
    cmp ax,di
    jbe .scale
    mov ax,di
.scale:
    mov dx,-1
    mul dx
    div di
    ret
.zero:
    xor ax,ax
    ret

end_code:
%ifndef MOUSE_GUEST_TEST
    dw 2
    dw 2,desktop_irq.data_selector-code,2,0
    dw 2,real_callback_entry.data_selector-code,2,0
align 16,db 0
data:
%endif
    times 16 db 0
info: dw 0,2,50,0,0,0,0
event_proc: dd 0
real_callback: dd 0
protected_mode: db 0
allocated: db 0
enabled: db 0
hide_owned: db 0
installed: db 0                 ; 0 none, 1 DOS, 2 protected IRQ
irq_prev: dd 0                  ; saved vector or previous DOS callback
old_mask: dw 0
irq_vector equ old_mask
callback_regs: times 50 db 0
end_data:
%ifndef MOUSE_GUEST_TEST
align 16,db 0
description: db 11,'NTVDM Mouse',0,0,0
end_image:
%endif
