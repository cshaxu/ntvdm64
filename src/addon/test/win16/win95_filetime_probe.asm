; Original guest KERNEL ordinals413/415/432, as used by MSGSRV32.
; Independent diagnostic only; no hooks, registry writes or original patches.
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
resident: db 6,'TIME95'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0
entries_end:
%assign calls 0
%macro api 2
%assign calls calls+1
..@call_%[calls]: db 0x9a
dw 0xffff,0
%xdefine module_%[calls] %1
%xdefine ordinal_%[calls] %2
%endmacro
align 16,db 0
code:
api 1,91
 test ax,ax
 jz fatal
 push di
api 2,5
 test ax,ax
 jz fatal
%macro query 2
 push ds
 push word %1-data
 push ds
 push word %2+8-data
api 1,413                     ; Original KERNEL FindFirstFile.
 mov [%2-data],ax
 mov [%2+2-data],dx
 cmp ax,0xffff
 jne %%found
 cmp dx,0xffff
 je %%done
%%found:
 push ds
 push word %2+8+20-data        ; Original returned last-write FILETIME.
 push ds
 push word %2+8+318-data
api 1,432                     ; Original KERNEL FileTimeToLocalFileTime.
 mov [%2+4-data],ax
 push word [%2+2-data]
 push word [%2-data]
api 1,415                     ; Original KERNEL FindClose.
%%done:
 mov dx,%1-data
 mov ax,0x3d00
 int 0x21
 jc %%open_error
 mov bx,ax
 mov ax,0x5700
 int 0x21
 jc %%time_error
 mov [%2+338-data],cx
 mov [%2+340-data],dx
 push bx
 push es
 push ds
 pop es
 mov di,%2+344-data
 mov bx,1                     ; DOS date/time -> FILETIME, hundredths=0.
 mov ax,0x71a7
 stc
 int 0x21
 jc %%convert_error
 push ds
 push word %2+344-data
 push ds
 push word %2+354-data
api 1,432
 mov [%2+352-data],ax
 jmp %%converted
%%convert_error:
 mov [%2+342-data],ax
%%converted:
 pop es
 pop bx
 jmp %%close
%%time_error:
 mov [%2+336-data],ax
%%close:
 mov ah,0x3e
 int 0x21
 jmp %%dos_done
%%open_error:
 mov [%2+334-data],ax
%%dos_done:
%endmacro
query path1,row1
query path2,row2
query path3,row3
 push ds
 push word result_name-data
 push word 0
api 1,83
 cmp ax,-1
 je fatal
 mov [file-data],ax
 push ax
 push ds
 push word report-data
 push word report_end-report
api 1,86
 cmp ax,report_end-report
 jne fatal
 push word [file-data]
api 1,81
 mov ax,0x4c00
 int 0x21
fatal:
 mov ax,0x4c01
 int 0x21
code_end:
dw calls
%assign i 1
%rep calls
db 3,1
dw ..@call_%[i]-code+1,module_%[i],ordinal_%[i]
%assign i i+1
%endrep
align 16,db 0
data:
times 32 db 0
report: db 'FT18'
dd 3
row1: times 362 db 0
row2: times 362 db 0
row3: times 362 db 0
report_end:
file: dw 0
result_name: db 'C:\FTIME16.BIN',0
path1: db 'C:\WINDOWS\SYSTEM\DDEML.DLL',0
path2: db 'C:\WINDOWS\SYSTEM\MCICDA.DRV',0
path3: db 'C:\WINDOWS\SYSTEM\WINASPI.DLL',0
data_end:
image_end:
