bits 16
org 0
%include "jft.asm"
a_old_21 dw old21,2000h
old21:
 cmp ah,67h
 jne .not_resize
 inc word [cs:resize_calls]
 mov ax,[cs:resize_error]
 test ax,ax
 jnz .resize_failed
 push ds
 mov ds,[cs:test_psp]
 mov [32h],bx
 mov word [34h],0
 mov word [36h],4000h
 pop ds
 push bp
 mov bp,sp
 and word [ss:bp+6],0fffeh
 pop bp
 iret
.resize_failed:
 push bp
 mov bp,sp
 or word [ss:bp+6],1
 pop bp
 iret
.not_resize:
 cmp ah,49h
 jne .query
 mov ax,es
 int 0f1h
 push bp
 mov bp,sp
 jc .error
 and word [ss:bp+6],0fffeh
 jmp .done
.error:
 or word [ss:bp+6],1
.done:
 pop bp
 iret
.query:
 mov bx,[cs:test_psp]
 iret
a_version:
 mov ax,0faceh
 iret
lfn_query:
 iret
test_psp dw 3000h
resize_error:
 dw 8
resize_calls:
 dw 0
d_dos_segment dw 0
symbols:
dw jft_resize,jft_retire,jft_pool,jft_pool_end,jft_generation,jft_busy
dw jft_control,jft_int21,jft_ensure_open,jft_multiplex,resize_error,resize_calls
dw sft_prepare_open,dos_lists_offset,d_dos_segment
