; Independently authored noninteractive COM regression. The actual driver
; callback calls a mock USER routine which uses 32-bit general registers.
; No mouse events, USER APIs, window control or input synthesis.
bits 16
org 0x100
jmp main
%define MOUSE_GUEST_TEST
%include "mouse.asm"
main:
 push cs
 pop ds
 mov byte [protected_mode],1
 mov ax,0x3531
 int 0x21
 mov [saved31],bx
 mov [saved31+2],es
 mov dx,mock31
 mov ax,0x2531
 int 0x21
 mov ax,0x3533
 int 0x21
 mov [saved33],bx
 mov [saved33+2],es
 mov dx,mock33
 mov ax,0x2533
 int 0x21
 mov byte [enabled],1
 mov word [event_proc],user32_registers
 mov [event_proc+2],cs
 mov word [callback_regs+28],1
 mov word [callback_regs+24],320
 mov word [callback_regs+20],240
 push cs
 pop es
 mov eax,0x11112222
 mov ebx,0x33334444
 mov ecx,0x55550140
 mov edx,0x777700f0
 mov esi,0x99990000
 mov edi,0xaaaa0000
 mov ebp,0xbbbbcccc
 mov si,real_stack
 mov di,callback_regs
 mov ax,1
 mov [before_regs+0],eax
 mov [before_regs+4],ebx
 mov [before_regs+8],ecx
 mov [before_regs+12],edx
 mov [before_regs+16],esi
 mov [before_regs+20],edi
 mov [before_regs+24],ebp
 pushf
 push cs
 call callback
 mov [after_regs+0],eax
 mov [after_regs+4],ebx
 mov [after_regs+8],ecx
 mov [after_regs+12],edx
 mov [after_regs+16],esi
 mov [after_regs+20],edi
 mov [after_regs+24],ebp
 xor bx,bx
 mov cx,7
.compare:
 mov eax,[before_regs+bx]
 cmp eax,[after_regs+bx]
 je .same
 inc byte [mismatches]
.same:
 add bx,4
 loop .compare
 ; Exercise the real IRQ wrapper with a non-driver interrupted DS. The old
 ; handler must see that DS, and restoration must still use protected INT33.
 mov ax,cs
 mov [desktop_irq.data_selector],ax ; loader relocation in the COM fixture
 mov [irq_prev+2],ax
 mov word [irq_prev],old_irq
 add ax,100h
 mov [foreign_ds],ax
 mov es,ax
 mov byte [es:protected_mode],0
 mov ds,ax
 pushf
 push cs
 call desktop_irq
 mov ax,ds
 push cs
 pop ds
 cmp ax,[foreign_ds]
 jne .irq_bad
 cmp word [irq_seen],1
 jne .irq_bad
 cmp word [exchanged],1
 jne .irq_bad
 cmp word [restored],1
 jne .irq_bad
 cmp word [wrong_route],0
 je .irq_ok
.irq_bad:
 inc byte [mismatches]
.irq_ok:
 push ds
 lds dx,[saved33]
 mov ax,0x2533
 int 0x21
 push cs
 pop ds
 lds dx,[saved31]
 mov ax,0x2531
 int 0x21
 pop ds
 cmp byte [mismatches],0
 jne .bad
 mov dx,pass_message
 mov ah,9
 int 0x21
 mov ax,0x4c00
 int 0x21
.bad:
 mov dx,fail_message
 mov ah,9
 int 0x21
 mov ax,0x4c01
 int 0x21
user32_registers:
 mov eax,0xc0011001
 mov ebx,0xc0021002
 mov ecx,0xc0031003
 mov edx,0xc0041004
 mov esi,0xc0051005
 mov edi,0xc0061006
 mov ebp,0xc0071007
 retf
mock31:
 push bp
 mov bp,sp
 cmp ax,0x0300
 jne .error
 cmp word [es:di+28],14h
 je .exchange
 cmp word [es:di+28],0ch
 je .restore
 cmp word [es:di+28],0x26
 jne .error
 mov word [es:di+16],0
 mov word [es:di+24],639
 mov word [es:di+20],479
.ok:
 and word [ss:bp+6],0xfffe
 pop bp
 iret
.exchange:
 inc word [cs:exchanged]
 mov word [es:di+24],12h
 mov word [es:di+20],1234h
 mov word [es:di+34],5678h
 jmp .ok
.restore:
 cmp word [es:di+24],12h
 jne .error
 cmp word [es:di+20],1234h
 jne .error
 cmp word [es:di+34],5678h
 jne .error
 inc word [cs:restored]
 jmp .ok
.error:
 or word [ss:bp+6],1
 pop bp
 iret
saved31: dd 0
saved33: dd 0
old_irq:
 push ax
 mov ax,ds
 cmp ax,[cs:foreign_ds]
 jne .done
 inc word [cs:irq_seen]
.done:
 pop ax
 iret
mock33:
 inc word [cs:wrong_route]
 iret
foreign_ds: dw 0
irq_seen: dw 0
exchanged: dw 0
restored: dw 0
wrong_route: dw 0
real_stack: dw 0x1234,0x5678
before_regs: times 7 dd 0
after_regs: times 7 dd 0
mismatches: db 0
pass_message: db 'M31CTX:PRESERVED-ALL-32BIT-GPRS',13,10,'$'
fail_message: db 'M31CTX:REGISTER-OR-IRQ-CONTEXT-FAIL',13,10,'$'
; Backing for foreign DS:protected_mode, wholly inside this COM allocation.
times 4096 db 0
