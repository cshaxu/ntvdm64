; Independently authored IOS DOS vector view. No original code is modified.
; Relocate validated, unopened device headers before reusing their detached slots.
bits 16
org 0
 dd -1
 dw 8000h
 dw strategy,interrupt
 db 'IOSCMP$ ' ; Must not alias the IOSCMP95.386 filename in DOS name lookup.
request dd 0
old2f dd 0
old19 dd 0
provider_seg dw 0
provider_read_off dw 0
provider_restore_off dw 0
stats dw 1,0
lpt_header times 18 db 0
com_header times 18 db 0
native_strategy dd 0
native_lpt dd 0
native_com dd 0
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
 je init
 mov word [es:bx+3],8103h
.done:
 pop es
 pop ds
 popad
 popf
 retf
lpt_strategy:
 jmp far [cs:native_strategy]
lpt_interrupt:
 jmp far [cs:native_lpt]
com_interrupt:
 jmp far [cs:native_com]
multiplex:
 pushf
 cmp ax,0e7a3h
 jne .chain
 cmp bx,4956h
 jne .chain
 popf
 mov ax,4956h
 push cs
 pop es
 mov di,stats
 mov dx,lpt_header
 mov bx,com_header
 iret
.chain:
 cmp ah,13h
 je swap_vectors
 popf
 jmp far [cs:old2f]
swap_vectors:
 ; multiplex has already saved FLAGS. Return the previous fixed-slot values.
 push ax
 push si
 push di
 mov si,ds
 mov di,es
 mov ax,70h
 mov ds,ax
 xchg dx,[0b4h]
 xchg si,[0b6h]
 xchg bx,[0b0h]
 xchg di,[0b2h]
 mov ds,si
 mov es,di
 pop di
 pop si
 pop ax
 popf
 iret
read_bridge:
 ; Stack-local far tail transfer. All registers/flags and caller stack survive.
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
reboot_bridge:
 pushf
 push eax
 push es
 push fs
 push bx
 mov ax,70h
 mov es,ax
 mov eax,[es:0b0h]
 mov fs,[cs:provider_seg]
 mov bx,[cs:provider_restore_off]
 mov [fs:bx],eax
 pop bx
 pop fs
 pop es
 pop eax
 popf
 jmp far [cs:old19]
resident_end:
init:
 mov ax,0e7a3h
 mov bx,4956h
 int 2fh
 cmp ax,4956h
 je .reject
 ; Versioned provider API: never depend on COMPAT95 private offsets.
 mov ax,0e7a4h
 int 2fh
 cmp ax,4956h
 jne .reject
 cmp cx,1
 jne .reject
 cmp bx,0fffch
 ja .reject
 cmp di,0fffch
 ja .reject
 cmp bx,di
 je .reject
 mov [provider_seg],es
 mov [provider_read_off],bx
 mov [provider_restore_off],di
 mov ax,es
 cmp word [es:bx+2],ax
 jne .reject
 cmp word [es:di+2],ax
 jne .reject
 mov eax,[es:bx]
 cmp eax,[es:di]
 jne .reject
 mov ax,3519h
 int 21h
 mov [old19],bx
 mov [old19+2],es
 ; Refuse live references; no silent migration of existing open handles.
 xor bp,bp
.scan:
 mov bx,bp
 mov ax,1216h
 int 2fh
 jc .scanned
 cmp word [es:di],0
 je .next
 test byte [es:di+5],80h
 jz .next
 test word [es:di+5],8000h
 jnz .next
 cmp word [es:di+9],70h
 jne .next
 cmp word [es:di+7],0a2h
 je .reject
 cmp word [es:di+7],0b4h
 je .reject
.next:
 inc bp
 cmp bp,255
 jb .scan
 jmp .reject
.scanned:
 mov ax,70h
 mov es,ax
 cmp dword [es:90h],007000a2h
 jne .reject
 cmp dword [es:0a2h],007000b4h
 jne .reject
 cmp dword [es:0b4h],007000c6h
 jne .reject
 cmp word [es:0a6h],0a8c0h
 jne .reject
 cmp word [es:0b8h],8000h
 jne .reject
 cmp dword [es:0ach],3354504ch
 jne .reject
 cmp dword [es:0b0h],20202020h
 jne .reject
 cmp dword [es:0beh],324d4f43h
 jne .reject
 cmp dword [es:0c2h],20202020h
 jne .reject
 mov ax,[es:0a8h]
 cmp ax,[es:0bah]
 jne .reject
 mov [native_strategy],ax
 mov word [native_strategy+2],70h
 mov ax,[es:0aah]
 mov [native_lpt],ax
 mov word [native_lpt+2],70h
 mov ax,[es:0bch]
 mov [native_com],ax
 mov word [native_com+2],70h
 ; Validate DOS actually reaches the predecessor in its current device chain.
 mov ax,5200h
 int 21h
 lea di,[bx+22h]
 mov cx,256
.walk:
 mov ax,es
 cmp ax,70h
 jne .advance
 cmp di,90h
 je .found
.advance:
 cmp word [es:di],0ffffh
 je .reject
 les di,[es:di]
 loop .walk
 jmp .reject
.found:
 mov ax,352fh
 int 21h
 mov [old2f],bx
 mov [old2f+2],es
 mov ax,70h
 mov ds,ax
 mov si,0a2h
 push cs
 pop es
 mov di,lpt_header
 mov cx,36
 rep movsb
 push cs
 pop ds
 mov word [lpt_header],com_header
 mov [lpt_header+2],cs
 mov word [lpt_header+6],lpt_strategy
 mov word [lpt_header+8],lpt_interrupt
 mov word [com_header+6],lpt_strategy
 mov word [com_header+8],com_interrupt
 ; Atomic publication; no DOS call or partial header exposed in this section.
 pushf
 cli
 mov ax,70h
 mov es,ax
 mov word [es:90h],lpt_header
 mov [es:92h],cs
 xor ax,ax
 mov es,ax
 mov word [es:2fh*4],multiplex
 mov [es:2fh*4+2],cs
 mov word [es:19h*4],reboot_bridge
 mov [es:19h*4+2],cs
 ; Both old headers are now detached; references were rejected before commit.
 push fs
 mov fs,[provider_seg]
 mov bx,[provider_read_off]
 mov eax,[fs:bx]
 push word 70h
 pop es
 mov [es:0b4h],eax
 mov di,[provider_restore_off]
 mov eax,[fs:di]
 mov [es:0b0h],eax
 ; All subsequent provider disk callbacks fetch the current IOS slot.
 mov word [fs:bx],read_bridge
 mov [fs:bx+2],cs
 pop fs
 mov word [stats+2],1
 popf
 les bx,[request]
 mov word [es:bx+3],0100h
 mov word [es:bx+14],resident_end
 mov [es:bx+16],cs
 jmp interrupt.done
.reject:
 push cs
 pop ds
 les bx,[request]
 mov word [es:bx+3],810ch
 mov word [es:bx+14],0
 mov [es:bx+16],cs
 jmp interrupt.done
