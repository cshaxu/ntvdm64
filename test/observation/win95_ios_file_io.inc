; Independently authored Win16 file API witness, included in startup contract.
; IO_ROOT must identify the disposable guest PATCH directory, without slash.
%ifndef IO_ROOT
%error IO_ROOT is required
%endif
push bp
mov bp,sp
sub sp,520
push ds
push es
mov word [ss:bp-2],-1
mov word [ss:bp-4],0
push cs
push word .io_path-code
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je .io_report
mov [ss:bp-2],ax
push ax
push cs
push word .io_payload-code
push word 512
api 1,86                         ; _lwrite
cmp ax,512
jne .io_report
or word [ss:bp-4],1
push word [ss:bp-2]
push word 0
push word 128
push word 0
api 1,84                         ; _llseek, absolute offset 128
cmp ax,128
jne .io_report
test dx,dx
jnz .io_report
push word [ss:bp-2]
push cs
push word .io_patch-code
push word 4
api 1,86
cmp ax,4
jne .io_report
or word [ss:bp-4],2
push word [ss:bp-2]
api 1,81
mov word [ss:bp-2],-1
test ax,ax
jnz .io_report
push cs
push word .io_path-code
push word 0
api 1,85                         ; _lopen, read only
cmp ax,-1
je .io_report
mov [ss:bp-2],ax
push ax
push ss
lea ax,[bp-516]
push ax
push word 512
api 1,82                         ; _lread
cmp ax,512
jne .io_report
xor si,si
.io_compare:
mov bx,si
add bx,bp
mov al,[ss:bx-516]
cmp si,128
jb .io_regular
cmp si,132
jae .io_regular
mov bx,si
sub bx,128
cmp al,[cs:bx+.io_patch-code]
jne .io_report
jmp .io_next
.io_regular:
cmp al,[cs:si+.io_payload-code]
jne .io_report
.io_next:
inc si
cmp si,512
jb .io_compare
or word [ss:bp-4],4
push word [ss:bp-2]
push ss
lea ax,[bp-516]
push ax
push word 1
api 1,82                         ; EOF must return zero
test ax,ax
jnz .io_report
or word [ss:bp-4],8
push word [ss:bp-2]
api 1,81
mov word [ss:bp-2],-1
test ax,ax
jnz .io_report
or word [ss:bp-4],16
push cs
push word .io_missing-code
push word 0
api 1,85
cmp ax,-1
je .io_missing_ok
push ax
api 1,81
jmp .io_report
.io_missing_ok:
or word [ss:bp-4],32
.io_report:
cmp word [ss:bp-2],-1
je .io_write_report
push word [ss:bp-2]
api 1,81
.io_write_report:
push cs
push word .io_report_path-code
push word 0
api 1,83
cmp ax,-1
je .io_done
mov [ss:bp-2],ax
push ax
push ss
lea ax,[bp-4]
push ax
push word 2
api 1,86
push word [ss:bp-2]
api 1,81
.io_done:
pop es
pop ds
mov sp,bp
pop bp
jmp .io_end
.io_path: db IO_ROOT,'\IOSIO.DAT',0
.io_report_path: db IO_ROOT,'\IOSIO.BIN',0
.io_missing: db IO_ROOT,'\NOIOSDIR\MISSING.DAT',0
.io_patch: db 'IOS!'
.io_payload:
%assign io_byte 0
%rep 512
db (io_byte*37+11)&255
%assign io_byte io_byte+1
%endrep
.io_end:
