cpu 386
; NE layout follows PEHOOK16. Record InitApp success before ExitWindows.
bits 16
code_file equ 1536
code_size equ code_end-entry
data_file equ (code_file+(code_storage_end-entry)+511) & ~511
data_size equ data_end-data_start
names_file equ data_file+data_size
image_size equ names_file+names_end-names_start

section .header vstart=0
db 'MZ'
dw image_size % 512, (image_size+511)/512, 0, 32
dw 32, 0ffffh, 0, 0200h, 0, 0, 0, 0040h, 0
times 03ch-($-$$) db 0
dd ne

times 512-($-$$) db 0
    mov ax,4c01h
    int 21h

times 1024-($-$$) db 0
ne:
db 'NE',5,0
dw entries-ne,entries_end-entries
dd 0
dw 2,2,0100h,1000h
dw 0,1,0,2
dw 2,2,names_end-names_start
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd names_file
dw 0,9,0
times 64-($-ne) db 0
segments:
dw code_file/512,code_size,0d00h,code_size
dw data_file/512,data_size,0c01h,data_size
resources:
resident:
db 5,'WTIME'
dw 0
db 0
modules:
dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0,0
entries_end:
times code_file-($-$$) db 0

%macro api 1
..@call_%1:
    db 09ah
    dw 0ffffh,0
%endmacro

section .code follows=.header align=512 vstart=0
entry:
    api 1
    or ax,ax
    jz die
    push word 0
    api 2                       ; WaitEvent
    mov [instance],di
    push di
    api 3                       ; InitApp
    test ax,ax
    jz die
    push word [instance]
    push ds
    push word filename
    push word 128
    api 4                       ; GetModuleFileName
    cmp ax,10
    jb die
    cmp ax,128
    jae die
    mov bx,ax
    cmp byte [filename+bx-10],92
    jne die
    mov dword [filename+bx-3],'BIN'
    mov dx,filename
    xor cx,cx
    mov ah,3ch
    int 21h
    jc die
    mov bx,ax
    mov dx,marker
    mov cx,4
    mov ah,40h
    int 21h
    mov ah,3eh
    int 21h
    push word 0
    push word 0
    push word 0
    api 5                       ; ExitWindows on 1.01 and 2.03
die:
    mov ax,4c00h
    int 21h
code_end:
dw 5
%macro fixup 3
    db 3, 1
    dw ..@call_%1+1, %2, %3
%endmacro
fixup 1, 1, 91
fixup 2, 1, 30
fixup 3, 2, 5
fixup 4, 1, 49
fixup 5, 2, 2
code_storage_end:

section .data follows=.code align=512 vstart=0
data_start:
    times 32 db 0
instance dw 0
marker db 'INIT'
filename times 128 db 0
data_end:

section .names follows=.data align=1 vstart=0
names_start:
db 5,'WTIME',0,0,0
names_end:
