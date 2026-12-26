cpu 386
bits 16
; Windows 1.01 / 2.03. Fixed shared code, one automatic data segment per task.
code_file equ 1536
code_size equ code_end-entry
data_file equ (code_file+code_size+fixup_bytes+511) & ~511
data_size equ data_end-data_start
image_size equ data_file+data_size+12
section .header vstart=0
db 'MZ'
dw image_size % 512,(image_size+511)/512,0,32,32,0ffffh,0,0200h,0,0,0,40h,0
times 3ch-($-$$) db 0
dd ne
times 512-($-$$) db 0
    mov ax,4c01h
    int 21h
times 1024-($-$$) db 0
ne:
db 'NE',5,0
dw entries-ne,2,0,0,2,2,100h,1000h,0,1,0,2,2,2,12
dw segments-ne,module-ne,module-ne,modules-ne,imports-ne
dd data_file+data_size
dw 0,9
times 64-($-ne) db 0
segments:
dw 3,code_size,0d00h,code_size
dw data_file/512,data_size,0c01h,data_size
module: db 8,'EARLYWIN',0,0,0
modules: dw 1,8
imports: db 0,6,'KERNEL',4,'USER'
entries: dw 0
times code_file-($-$$) db 0

; Emit each ordinal fixup with the call it belongs to.
section .code follows=.header align=512 vstart=0
section .fixups follows=.code align=1 vstart=0
dw (fixup_bytes-2)/8
%macro api 2
    db 9ah
%%operand: dw 0ffffh,0
    section .fixups
    dw 103h,%%operand,%1,%2
    section .code
%endmacro
section .code
entry:
    api 1,91                    ; InitTask
    test ax,ax
    jz fail
    push word 0
    api 1,30
    push di
    api 2,5                     ; InitApp
    test ax,ax
    jz fail
mov ah,3ch
xor cx,cx
mov dx,boot_name
int 21h
jc fail
mov bx,ax
mov ah,3eh
int 21h
push ds
push word boot_name
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je fail
push ax
api 1,81                         ; _lclose
.wait:
api 1,29                         ; Yield: permit shell to create its window
push word 0
push word 0
push ds
push word class_name
api 2,50                         ; FindWindow("Progman", NULL)
test ax,ax
jz .wait
mov [hwnd],ax
push ax
push word 9
api 2,42
push ds
push word ready_name
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je fail
mov [file],ax
push ax
push ds
push word report
push word report_end-report
api 1,86                         ; _lwrite
cmp ax,report_end-report
jne fail
push word [file]
api 1,81                         ; _lclose
mov ax,0x4c00
int 0x21
fail:
mov ax,0x4c01
int 0x21
%ifdef W31_EDITOR_ROUTINES
%include W31_EDITOR_ROUTINES
%endif
%ifdef W31_EXIT_RETURN_TRACE
write_exit_result:
push ds
push word exit_return_name
push word 0
api 1,83
cmp ax,-1
je fail
mov [file],ax
push ax
push ds
push word exit_return_code
push word 2
api 1,86
push word [file]
api 1,81
ret
%endif
code_end:
section .fixups
fixup_bytes equ $-$$
section .data follows=.fixups align=512 vstart=0
data_start:
    times 32 db 0
report: db 'W31C'
flags: dd 0
hwnd: dw 0
report_end:
file: dw 0
class_name: db 'MS-DOS Executive',0
; Runner replaces these fixed-width fields with paths in its owned copy.
boot_name: db '@W31_BOOT_PATH@',0
times 128-($-boot_name) db 0
ready_name: db '@W31_READY_PATH@',0
times 128-($-ready_name) db 0
data_end:
section .names follows=.data align=1 vstart=0
db 8,'EARLYWIN',0,0,0
