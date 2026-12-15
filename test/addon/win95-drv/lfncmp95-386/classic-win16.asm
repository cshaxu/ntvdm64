; Win16 classic DOS path regression. Assemble with NASM -f bin.
; In a disposable guest create C:\V7TEST and a long directory on O:
; with MSDISP.INF and SECOND.INF. See the companion driver README.
; TEST_INSTALL opts into running the supplied INF after name conversion.
bits 16
org 0
db 'MZ'
dw (image_end-$$) % 512,((image_end-$$)+511)/512,0,4,0,0xffff,0,0x100,0,0,0,0x40,0
times 0x3c-($-$$) db 0
dd ne
ne:
db 'NE',5,1
dw entries-ne,entries_end-entries
dd 0
dw 0x0302,2,0x100,0x1000  ; Windows EXE, multiple data, auto DS2
dw 0,1,0,2                ; entry CS1:0, automatic SS2
dw 2,2,0                  ; segments, modules, nonresident bytes
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0                    ; Windows target
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x2000
resources: dw 0,0
resident: db 4,'DIRP'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0                       ; Offset zero is the empty import-name sentinel.
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0
entries_end:
align 16,db 0
code:
init_call: db 0x9a
dw 0xffff,0
push di
init_app_call: db 0x9a
dw 0xffff,0
push ds
push word report_name-data
push word 0
create_call: db 0x9a
dw 0xffff,0
cmp ax,-1
je failed
mov [file-data],ax
%macro run 2
 mov ax,%1
 stc
 int 21h
 jc %%failed
 mov word [report-data+%2],0
 jmp %%end
%%failed:
 mov [report-data+%2],ax
%%end:
%endmacro
%macro simple 3
 mov dx,%2-data
 xor cx,cx
 run %1,%3
%endmacro
%macro handle 1
 cmp word [report-data+%1],0
 jne %%done
 mov bx,ax
 mov ah,3eh
 int 21h
%%done:
%endmacro
mov ah,2fh
int 21h
push es
push bx
mov dx,buffer-data
mov ah,1ah
int 21h
mov dx,p1-data
mov cx,37h
run 4e80h,0
mov ax,[buffer-data+26]
mov [report-data+2],ax
simple 3d20h,p1,4
cmp word [report-data+4],0
jne no_read
mov bx,ax
mov dx,report-data+128
mov cx,16
mov ah,3fh
int 21h
mov ah,3eh
int 21h
no_read:
simple 4300h,p1,6
mov [report-data+8],cx
mov dx,mask-data
mov cx,37h
run 4e00h,10
run 4f00h,12
run 4f00h,14
push ds
pop es
mov si,p1-data
mov di,report-data+160
run 6000h,16
simple 3900h,folder,18
simple 3c00h,newfile,20
handle 20
simple 5b00h,newfile,22
handle 22
mov dx,newfile-data
push ds
pop es
mov di,target-data
run 5600h,24
mov bx,40h
mov dx,1
xor cx,cx
mov si,target-data
run 6c00h,26
mov [report-data+28],cx
handle 26
mov dx,target-data
mov cx,20h
run 4301h,30
simple 4100h,target,32
simple 5b00h,newfile,34
handle 34
simple 4100h,newfile,36
simple 5a00h,tempname,38
handle 38
cmp word [report-data+38],0
jne skip_temp
simple 4100h,tempname,40
skip_temp:
simple 5a00h,temp2,68
handle 68
cmp word [report-data+68],0
jne skip_temp2
simple 4100h,temp2,70
skip_temp2:
simple 3b00h,folder,42
simple 3b00h,root,44
simple 3a00h,folder,46
simple 3d00h,absent,48
simple 4300h,absent,50
simple 4e00h,absent,52
simple 3d00h,shortfile,54
handle 54
push ds
pop es
mov si,tempname-data
mov di,report-data+320
mov cx,120
cld
rep movsb

pop dx
pop es
push ds
push es
pop ds
mov ah,1ah
int 21h
pop ds

%macro opencheck 3
push ds
push word %1
push ds
push word buffer-data
push word 20h
%2: db 9ah
dw 0xffff,0
mov [report-data+%3],ax
mov bx,ax
mov ax,[buffer-data+2]
mov [report-data+%3+2],ax
cmp bx,-1
je %%done
mov ah,3eh
int 21h
%%done:
%endmacro
opencheck p1-data,open1,56
opencheck report-data+160,open2,60
push ds
pop es
mov si,p1-data
mov di,shortbuf-data
mov cx,8001h
run 7160h,64
%ifdef TEST_INSTALL
cmp word [report-data+64],0
jne skip_exec
push ds
push word execute-data
push word 1
execute_call: db 9ah
dw 0xffff,0
mov [report-data+66],ax
skip_exec:
%endif
push word [file-data]
push ds
push word report-data
push word 768
write_call: db 0x9a
dw 0xffff,0
cmp ax,768
jne failed_close
push word [file-data]
close_call: db 0x9a
dw 0xffff,0
push ds
push word done_name-data
push word 0
done_create_call: db 0x9a
dw 0xffff,0
cmp ax,-1
je failed
push ax
done_close_call: db 0x9a
dw 0xffff,0
mov ax,0x4c00
int 0x21
failed_close:
push word [file-data]
failed_close_call: db 0x9a
dw 0xffff,0
failed:
mov ax,0x4c01
int 0x21
code_end:
%ifdef TEST_INSTALL
dw 11
%else
dw 10
%endif
%macro fixup 2-3 1
db 3,1
dw %1-code+1,%3,%2
%endmacro
fixup init_call,91
fixup open1,74
fixup open2,74
%ifdef TEST_INSTALL
fixup execute_call,166
%endif
fixup init_app_call,5,2

fixup create_call,83
fixup write_call,86
fixup close_call,81
fixup done_create_call,83
fixup done_close_call,81
fixup failed_close_call,81
align 16,db 0
data:
; Win16 local-heap reserved words must not overlap strings.
times 32 db 0
report: times 768 db 0
file: dw 0
report_name: db 'C:\V7TEST\DIRP.BIN',0
done_name: db 'C:\V7TEST\DIRP.DON',0
%ifndef rootdir
%define rootdir 'O:\test.directory\driver package\'
%endif
p1: db rootdir,'MSDISP.INF',0
mask: db rootdir,'*.INF',0
folder: db rootdir,'directory long name',0
newfile: db rootdir,'directory long name\test first.txt',0
target: db rootdir,'directory long name\new second.txt',0
tempname: db rootdir,'directory long name\',0
times 128 db 0
temp2: db rootdir,'directory long name',0
times 16 db 0
root: db 'O:\',0
absent: db rootdir,'ABSENT.TXT',0
shortfile: db 'C:\WINDOWS\WIN.INI',0
buffer: times 400 db 0
execute: db 'rundll.exe setupx.dll,InstallHinfSection DefaultInstall 132 '
shortbuf: times 260 db 0
data_end:
image_end:
