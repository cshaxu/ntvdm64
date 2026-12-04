; Independently authored IOS layout adapter, formerly IOSCMP95.SYS.
; COMPAT95 owns both relocated headers and the authoritative disk slots.
ios_stats dw 1,0
lpt_header times 18 db 0
com_header times 18 db 0
native_strategy dd 0
native_lpt dd 0
native_com dd 0
lpt_strategy:
 jmp far [cs:native_strategy]
lpt_interrupt:
 jmp far [cs:native_lpt]
com_interrupt:
 jmp far [cs:native_com]

; Caller disabled interrupts, ES=0; all validation has completed.
; No DOS call or failure is permitted in this commit.
ios_commit:
 push es
 push word 70h
 pop es
 mov word [es:90h],lpt_header
 mov [es:92h],cs
 mov word [es:0b4h],d_int13
 mov [es:0b6h],cs
 mov word [es:0b0h],d_int13
 mov [es:0b2h],cs
 mov word [ios_stats+2],1
 pop es
 ret
