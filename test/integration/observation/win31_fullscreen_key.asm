; The observer reads the marker from the actual Console screen, switches
; NTCON to its text window with CAF and sends k through that window.
bits 16
org 100h
%ifdef W31_FULLSCREEN_ROUNDTRIP
xor ah,ah
int 16h
cmp al,'w'
jne fail
%endif
%ifdef W95_INSTANCE_WITNESS
; VMD's original mouse instance and callback queries from the live DOS VM.
push ds
mov ax,1607h
mov bx,000ch
xor cx,cx
int 2fh
pop ds
mov [instance_record],cx
push ds
mov ax,1607h
mov bx,000ch
mov cx,1
mov si,0ffffh
int 2fh
mov dx,ds
pop ds
mov [instance_record+2],ax
mov [instance_record+4],dx
mov [instance_record+6],si
mov dx,instance_file
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,instance_record
mov cx,8
mov ah,40h
int 21h
jc fail
cmp ax,8
jne fail
mov ah,3eh
int 21h
jc fail
%endif
mov dx,ready
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,token
mov cx,5
mov ah,40h
int 21h
jc fail
cmp ax,5
jne fail
mov ah,3eh
int 21h
jc fail
mov dx,marker
mov ah,9
int 21h
%ifdef W31_FULLSCREEN_ROUNDTRIP
%ifdef W95_INSTANCE_WITNESS
; The observer sends R only after the Win16 task closes RETURN.FOC.
; Yield the DOS VM while waiting so the writer can finish.
.check_r:
mov ah,1
int 16h
jnz .read_r
mov ax,1680h
int 2fh
jmp .check_r
.read_r:
%endif
xor ah,ah
int 16h
cmp al,'r'
jne fail
mov dx,returned
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,token
mov cx,5
mov ah,40h
int 21h
jc fail
cmp ax,5
jne fail
mov ah,3eh
int 21h
jc fail
%endif
xor ah,ah
int 16h
cmp al,'k'
jne fail
mov dx,receipt
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov ah,3eh
int 21h
jc fail
mov ax,4c00h
int 21h
fail:
mov ax,4c01h
int 21h
marker db 'S14_DOS_FULLSCREEN_READY',13,10,'$'
token db 'READY'
ready db W31_INSTALL,'\PATCH\FULL.RUN',0
receipt db W31_INSTALL,'\PATCH\EXEC.TXT',0

%ifdef W31_FULLSCREEN_ROUNDTRIP
returned db W31_INSTALL,'\PATCH\RETURN.KEY',0
%endif

%ifdef W95_INSTANCE_WITNESS
instance_file db W31_INSTALL,'\PATCH\INSTANCE.BIN',0
instance_record times 4 dw 0
%endif
