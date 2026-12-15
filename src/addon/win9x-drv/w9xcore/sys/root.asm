; Independent SYSTEM.DAT root receiver.
root_path db 'O:\WINDOWS\SYSTEM.DAT',0
 times 128-($-root_path) db 0
root_length dw 22
root_dispatch:
 pushf
 cmp ax,4b29h
 je a_registry_cache
 cmp ax,1613h
 jne .chain
 cmp cx,[cs:root_length]
 jb .chain
 push ds
 push si
 push di
 push cs
 pop ds
 mov si,root_path
 mov cx,[root_length]
 cld
 rep movsb
 pop di
 pop si
 pop ds
 mov cx,[cs:root_length]
 xor ax,ax
 popf
 iret
.chain:
 popf
%ifndef COMPAT95_NO_LOGO
 jmp logo_dispatch
%else
 jmp multiplex
%endif
