; Authored DOS witness for real Win31 VM private cwd/SUBST switching.
bits 16
org 100h
push cs
pop ds
mov ax,1683h
int 2fh
mov [vm],bx
mov dx,directory
mov ah,3bh
int 21h
jc fail
%ifndef PAIR_NATIVE
mov bx,001ah
mov dx,directory
mov ax,71aah
int 21h
jc fail
%endif
mov dx,alias
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,record
mov cx,1
mov ah,40h
int 21h
jc fail
cmp ax,1
jne fail
mov ah,3eh
int 21h
mov dx,started
call marker
%ifdef PAIR_HOST
; Use the production VxD command callback, not a diagnostic host BOP.
mov word [native_stage],1
push es
xor ax,ax
mov es,ax
xor di,di
mov ax,1684h
mov bx,7f80h
int 2fh
mov [api],di
mov [api+2],es
mov ax,es
or ax,di
jz fail
mov word [native_stage],2
mov ax,9
call far [api]
jc fail
mov [callback],edx
mov word [native_stage],3
mov dx,directory
mov ah,3bh
int 21h
jc fail
mov dl,2
mov ah,0eh
int 21h
mov word [native_stage],4
mov dl,3
mov si,direct_directory
mov ah,47h
int 21h
jc fail
mov word [native_stage],5
mov ax,cs
add ax,(environment-$$+100h)/16
mov es,ax
push dword -1
push dword -1
push dword -1
mov bp,sp
mov si,command
mov di,direct_directory
mov edx,[callback]
mov word [native_stage],6
mov ax,2
clc
db 0c4h,0c4h,054h,08h
pushf
pop word [native_flags]
mov [native_result],ax
mov word [native_stage],7
add sp,12
pop es
push cs
pop ds
test word [native_flags],1
jnz fail
cmp byte [native_result],42
jne fail
%endif
.wait:
mov ax,1680h
int 2fh
mov dx,release
mov ax,3d00h
int 21h
jc .wait
mov bx,ax
mov ah,3eh
int 21h
mov dx,alias
mov ax,3d00h
int 21h
jc fail
mov bx,ax
mov dx,buffer
mov cx,1
mov ah,3fh
int 21h
jc fail
cmp ax,1
jne fail
cmp byte [buffer],ROLE
jne fail
mov ah,3eh
int 21h
%ifndef PAIR_NATIVE
mov bx,011ah
mov ax,71aah
int 21h
jc fail
%endif
mov dx,ended
call marker
mov ax,4c00h
int 21h
marker:
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,record
mov cx,3
mov ah,40h
int 21h
jc fail
cmp ax,3
jne fail
mov ah,3eh
int 21h
ret
fail:
%ifdef PAIR_HOST
pushf
pop word [error_flags]
mov [error_ax],ax
mov dx,debug_file
xor cx,cx
mov ah,3ch
int 21h
jc .no_debug
mov bx,ax
mov dx,native_stage
mov cx,10
mov ah,40h
int 21h
mov ah,3eh
int 21h
.no_debug:
%endif
mov dx,failed
xor cx,cx
mov ah,3ch
int 21h
mov ax,4cffh
int 21h
record db ROLE
vm dw 0
buffer db 0
%ifdef PAIR_NATIVE
directory db W31_INSTALL,'\drivec\',ROLE,0
alias db W31_INSTALL,'\drivec\',ROLE,'\OWN.TXT',0
%else
directory db 'C:\',ROLE,0
alias db 'Z:\OWN.TXT',0
%endif
started db W31_INSTALL,'\PATCH\',ROLE,'.RUN',0
release db W31_INSTALL,'\PATCH\',ROLE,'.GO',0
ended db W31_INSTALL,'\PATCH\',ROLE,'.END',0
failed db W31_INSTALL,'\PATCH\',ROLE,'.ERR',0

%ifdef PAIR_HOST
api dw 0,0
callback dd 0
native_stage dw 0
native_result dw 0
native_flags dw 0
error_ax dw 0
error_flags dw 0
debug_file db W31_INSTALL,'\PATCH\',ROLE,'.DBG',0
direct_directory times 64 db 0
command db 'C:\HOST.EXE ',ROLE,13
align 16
environment db 'PATH=C:\',0,0
%endif
