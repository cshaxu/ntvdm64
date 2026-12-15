; Included after the ordinary Win16 desktop witness writes its ready record.
push bp
mov bp,sp
sub sp,16
push ds
push es
xor ax,ax
mov es,ax
xor di,di
mov ax,1684h
%ifdef W9XCORE
mov bx,7fe3h
%else
mov bx,7fe1h
%endif
int 2fh
mov ax,es
or ax,di
jz .rmm_missing
mov [ss:bp-4],di
mov [ss:bp-2],es
%ifdef W9XCORE
mov eax,7fe1h
%endif
call far [ss:bp-4]
mov [ss:bp-12],ax
mov [ss:bp-10],bx
mov [ss:bp-8],cx
mov [ss:bp-6],dx
jmp .rmm_write
.rmm_missing:
mov word [ss:bp-12],0
mov word [ss:bp-10],0
mov word [ss:bp-8],0
mov word [ss:bp-6],0
.rmm_write:
push cs
push word .rmm_path-code
push word 0
api 1,83
cmp ax,-1
je .rmm_done
mov [ss:bp-14],ax
push ax
push ss
lea ax,[bp-12]
push ax
push word 8
api 1,86
push word [ss:bp-14]
api 1,81
.rmm_done:
pop es
pop ds
mov sp,bp
pop bp
jmp .rmm_end
.rmm_path: db '@W31_RMM_PATH@',0
times 128-($-.rmm_path) db 0
.rmm_end:
