; Independent Win16 integration witness; no host input or desktop automation.
; W31BOOT.BIN proves the Win16 probe started; W31READY.BIN records a live
; Program Manager HWND and GetWinFlags. ExitWindows requests guest shutdown.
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
dw 2,3,0
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x4000
resources: dw 0,0
resident: db 8,'PATCHECK'
dw 0
db 0
modules: dw kernel-imports,user-imports,gdi-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
gdi: db 3,'GDI'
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
api 1,91                         ; InitTask
test ax,ax
jz fatal
mov [instance-data],di
push di
api 2,5                          ; InitApp
test ax,ax
jz fatal
api 1,132                        ; GetWinFlags
mov [flags-data],ax
mov [flags+2-data],dx
push ds
push word boot_name-data
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je fatal
push ax
api 1,81                         ; _lclose
.wait:
api 1,29                         ; Yield: permit shell to create its window
push ds
push word class_name-data
push word 0                      ; NULL window title
push word 0
api 2,50                         ; FindWindow("Progman", NULL)
test ax,ax
jz .wait
mov [hwnd-data],ax
; Actual guest GDI PATINVERT: widths 1/2/3/8 at every byte alignment.
push ds
push word static_class-data
push ds
push word static_class-data
push word 0x9000
push word 0
push word 100
push word 100
push word 100
push word 60
push word 0
push word 0
push word [instance-data]
push word 0
push word 0
api 2,41
mov [test_window-data],ax
or ax,ax
jz fatal
push ax
api 2,22
push word [test_window-data]
api 2,66
mov [test_dc-data],ax
mov word [sample-data],0
width_loop:
mov word [xpos-data],8
position_loop:
push word [test_dc-data]
push word 0
push word 0
push word 80
push word 40
push word 0x00ff
push word 0x0062
api 3,29
push word [test_dc-data]
push word [xpos-data]
push word 8
mov bx,[width_index-data]
push word [widths-data+bx]
push word 16
push word 0x005a
push word 0x0049
api 3,29 ; PATINVERT with default white brush
mov word [pixel-data],0
pixel_loop:
push word [test_dc-data]
push word [pixel-data]
push word 12
api 3,83
; Validate each COLORREF in memory. Derive the expected span independently
; from the sample number, never from the drawing arguments.
mov bx,[sample-data]
mov cx,bx
and cx,31
shr bx,5
mov si,bx
and si,7
sub cx,si
sub cx,8
shr bx,3
cmp cl,[expected_widths-data+bx]
jb .black
cmp ax,0xffff
jne fatal
cmp dx,0xff
jne fatal
jmp short .checked
.black:
or ax,dx
jnz fatal
.checked:
inc word [sample-data]
inc word [pixel-data]
cmp word [pixel-data],32
jb pixel_loop
api 2,164
inc word [xpos-data]
cmp word [xpos-data],16
jb position_loop
add word [width_index-data],2
cmp word [width_index-data],8
jb width_loop
push ds
push word ready_name-data
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je fatal
mov [file-data],ax
push ax
push ds
push word report-data
push word report_end-report
api 1,86                         ; _lwrite
cmp ax,report_end-report
jne fatal
push word [file-data]
api 1,81                         ; _lclose
push word [test_window-data]
push word [test_dc-data]
api 2,68
push word [test_window-data]
api 2,53
; In enhanced mode continue into the real grid and editor probes.
; They own the sole ExitWindows call for this boot.
cmp byte [continuation-data],0
je shutdown
push ds
push word continuation-data
push word 1
api 1,166
cmp ax,32
jb fatal
jmp done
shutdown:
push word 0                      ; DWORD reserved
push word 0
push word 0                      ; UINT return code
api 2,7                          ; ExitWindows
done:
mov ax,0x4c00
int 0x21
fatal:
mov ax,0x4c01
int 0x21
code_end:
dw calls
%assign call_number 1
%rep calls
db 3,1
dw ..@call_%[call_number]-code+1,module_%[call_number],ordinal_%[call_number]
%assign call_number call_number+1
%endrep
align 16,db 0
data:
times 32 db 0
report: db 'W31C'
flags: dd 0
hwnd: dw 0
sample: dw 0
report_end:
file: dw 0
class_name: db 'Progman',0
; Runner replaces these fixed-width fields with paths in its owned copy.
boot_name: db '@W31_BOOT_PATH@',0
times 128-($-boot_name) db 0
ready_name: db '@W31_READY_PATH@',0
times 128-($-ready_name) db 0
static_class: db 'STATIC',0
continuation: db '@W31_NEXT@',0
times 128-($-continuation) db 0
instance: dw 0
test_window: dw 0
test_dc: dw 0
width_index: dw 0
widths: dw 1,2,3,8
expected_widths: db 1,2,3,8
xpos: dw 0
pixel: dw 0
data_end:
image_end:
