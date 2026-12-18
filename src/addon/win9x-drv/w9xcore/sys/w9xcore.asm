cpu 386
; Independently authored W95COMP DOS character driver, research only.
; Shares the existing COM adapters' resident implementations; see provenance.json.
; RMD collection is deferred until first query, after CONFIG device loading.
bits 16
org 0
 dd 0ffffffffh
 dw 8000h
 dw strategy, interrupt
 db 'W95COMP$'
request dd 0
initialized db 0
rmd_ready db 0
rmd_error db 0
strategy:
 mov [cs:request],bx
 mov [cs:request+2],es
 retf
interrupt:
 pushf
 pushad
 push ds
 push es
 push fs
 push gs
 cld
 push cs
 pop ds
 les bx,[request]
 cmp byte [es:bx+2],0
 je init
 mov word [es:bx+3],8103h ; unsupported command, not a false I/O success
 jmp interrupt_return
interrupt_return:
 pop gs
 pop fs
 pop es
 pop ds
 popad
 popf
 retf

; One flat SYS image: all hooks and referenced state remain resident.
%include "jft.asm"
%include "lfn.asm"
%include "dispatch.asm"
%include "startup.asm"
%include "rmd.asm"
%include "keyboard.asm"
%include "disk.asm"
%include "ios.asm"
%ifndef COMPAT95_NO_LOGO
%include "bootlogo.asm"
%endif
%include "root.asm"
%include "xms.asm"
resident_end:
%include "init.asm"
%include "ios-init.asm"
