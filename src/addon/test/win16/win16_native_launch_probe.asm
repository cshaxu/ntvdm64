; Independent Win16 WinExec witness, not modified original guest.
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
dw 0x0302,2,0x100,0x1000
dw 0,1,0,2
dw 2,2,0
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x4000
resources: dw 0,0
resident: db 7,'WOACALL'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0
entries_end:
%macro api 1                         ; KERNEL InitTask @91
..@call_%1: db 0x9a
dw 0xffff,0
%endmacro
align 16,db 0
code:
api 1
 test ax,ax
 jz fatal
 push di
api 2                         ; USER InitApp @5
 test ax,ax
 jz fatal
 push ds
 push word command-data
 push word 0
api 3                         ; KERNEL WinExec @166
 mov [launch_result-data],ax
 cmp ax,32
 jb fatal
.wait:
 push word [launch_result-data]
api 7                         ; KERNEL GetModuleUsage @48
 mov [usage-data],ax
 test ax,ax
 jz .finished
api 8                         ; KERNEL Yield @29
 jmp .wait
.finished:
 push ds
 push word result_name-data
 push word 0
api 4
 cmp ax,-1
 je fatal
 mov [file-data],ax
 push ax
 push ds
 push word report-data
 push word report_end-report
api 5                         ; _lwrite
 cmp ax,report_end-report
 jne fatal
 push word [file-data]
api 6
 mov ax,0x4c00
 int 0x21
fatal:
 mov ax,0x4c01
 int 0x21
code_end:
dw 8
%macro fixup 3
db 3,1
dw ..@call_%1-code+1,%2,%3
%endmacro
fixup 1,1,91
fixup 2,2,5
fixup 3,1,166
fixup 4,1,83
fixup 5,1,86
fixup 6,1,81
fixup 7,1,48
fixup 8,1,29
align 16,db 0
data:
times 32 db 0
report: db 'WOA1'
launch_result: dw 0
usage: dw 0xffff
report_end:
file: dw 0
result_name: db 'RESULT.BIN',0
command: db 'cmd.exe /d /c echo WOA-NATIVE>CHILD.TXT',0
data_end:
image_end:
