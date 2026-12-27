; Authored DOS -> mapped native image acceptance. No original guest changes.
bits 16
org 100h
push cs
pop ds
mov ax,cs
mov ss,ax
mov sp,stack_end
mov es,ax
mov [params+4],ax
mov [params+8],ax
mov [params+12],ax
mov bx,(image_end-$$+100h+15)/16
mov ah,4ah
int 21h
jc failed
; Give each EXEC its own receipts when sharing a mapped volume.
mov dx,work
cmp word [81h],' B'
jne .chdir
mov word [result_name],batch_result
%ifdef HOST_PATH_CONTROL
mov dx,control_work
mov word [status_name],control_status
%endif
.chdir:
mov ah,3bh
int 21h
jc failed
mov dl,2
mov ah,0eh
int 21h
%ifdef HOST_PATH_CONTROL
mov dx,image_file
mov ax,3d00h
int 21h
jc failed
mov bx,ax
mov dx,program
mov cx,123
mov ah,3fh
int 21h
jc failed
push ax
mov ah,3eh
int 21h
pop bx
cmp bx,123
jae failed
mov byte [program+bx],0
%endif
mov [saved_sp],sp
mov dx,program
mov bx,params
mov ax,4b00h
int 21h
mov cx,cs
mov ss,cx
mov sp,[cs:saved_sp]
push cs
pop ds
pushf
pop word [status+2]
mov [status],ax
test byte [status+2],1
jnz .save_status
mov ah,4dh
int 21h
mov [status+4],ax
.save_status:
mov dx,[status_name]
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov dx,status
mov cx,6
mov ah,40h
int 21h
mov ah,3eh
int 21h
%ifdef OBSERVE_RETURN
.wait_ack:
mov dx,ack_file
mov ax,3d00h
int 21h
jnc .acked
mov ax,1680h
int 2fh
jmp .wait_ack
.acked:
mov bx,ax
mov ah,3eh
int 21h
%endif
test byte [status+2],1
jnz failed
cmp word [status+4],42
jne failed
mov dx,[result_name]
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov dx,ok
mov cx,ok_end-ok
mov ah,40h
int 21h
mov ah,3eh
int 21h
mov ax,4c25h
int 21h
failed:
mov ax,4c31h
int 21h
saved_sp dw 0
status dw 0,0,0ffffh
params dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
work db 'C:\WORK',0
%ifdef HOST_PATH_CONTROL
image_file db 'C:\IMAGE.TXT',0
program times 124 db 0
%else
program db 'C:\HOST.EXE',0
%endif
status_name dw status_file
result_name dw result_file
%ifdef HOST_PATH_CONTROL
control_status db 'C:\CONTROL.BIN',0
control_work db 'C:\WORK\ALT',0
batch_result db 'C:\HOSTPATH.TXT',0
%else
batch_result db 'C:\MAPPED.TXT',0
%endif
status_file db 'C:\EXECSTAT.BIN',0
ack_file db 'C:\NATIVE.ACK',0
result_file db 'C:\RESULT.TXT',0
ok db 'DOS-MAP-OK',13,10
ok_end:
align 16
times 512 db 0
stack_end:
image_end:
