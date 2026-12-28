; Authored EXEC/return witness; isolates DOS return from batch interpreter state.
bits 16
org 100h
push cs
pop ds
mov ax,cs
mov ss,ax
mov sp,stack_end
mov [params+4],ax
mov [params+8],ax
mov [params+12],ax
mov es,ax
mov bx,(image_end-$$+100h+15)/16
mov ah,4ah
int 21h
jc failed
mov dx,entered
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov ah,3eh
int 21h
push cs
pop es
mov [saved_sp],sp
mov dx,program
mov bx,params
mov ax,4b00h
int 21h
mov ax,cs
mov ss,ax
mov sp,[cs:saved_sp]
push cs
pop ds
jc failed
mov ah,4dh
int 21h
or ax,ax
jnz failed
mov dx,returned
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov dx,ok
mov cx,2
mov ah,40h
int 21h
jc failed
cmp ax,2
jne failed
mov ah,3eh
int 21h
mov ax,4c00h
int 21h
failed:
mov dx,error_file
xor cx,cx
mov ah,3ch
int 21h
mov ax,4cffh
int 21h
saved_sp dw 0
params dw 0,tail,0,5ch,0,6ch,0
tail db 0,13
ok db 'OK'
program db W31_INSTALL,'\',ROLE,'APP.COM',0
entered db W31_INSTALL,'\PATCH\',ROLE,'.PAR',0
returned db W31_INSTALL,'\PATCH\',ROLE,'.RET',0
error_file db W31_INSTALL,'\PATCH\',ROLE,'.ERR',0
align 16
stack_space times 512 db 0
stack_end:
image_end:
