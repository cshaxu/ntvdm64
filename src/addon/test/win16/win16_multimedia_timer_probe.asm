; Independently authored Win16 multimedia test; never replacement guest media.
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
%ifdef PLAYBACK
dw 2,3,0
%else
dw 2,2,0
%endif
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x4000
%ifdef PLAYBACK
resources: dw 4,0
resident: db 8,'MEDPROBE'
%else
resources: dw 0,0
resident: db 7,'MMTPROB'
%endif
dw 0
db 0
modules: dw kernel-imports,user-imports
%ifdef PLAYBACK
dw mmsystem-imports
%endif

imports: db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
mmsystem: db 8,'MMSYSTEM'
helper: db 8,'MMTPROBE'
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
push ds
push word mm_name-data
api 1,95
cmp ax,32
jb fatal
mov [timer-data],ax
push ax
push ds
push word module_path-data
push word 260
api 1,49
push ds
push word dll_name-data
api 1,95
cmp ax,32
jb fatal
mov [before-data],ax
%ifdef OLESERVER
push word [timer-data]
push word 0
push word 12
api 1,50
mov [query_ptr-data],ax
mov [query_ptr+2-data],dx
or ax,dx
jz fatal
call far [query_ptr-data]
mov [settled-data],ax
mov [bad-data],dx
push word [timer-data]
push word 0
push word 3
api 1,50
mov [query_ptr-data],ax
mov [query_ptr+2-data],dx
or ax,dx
jz fatal
push word 0
push word 0
call far [query_ptr-data]
mov [stop_result-data],ax
%endif
%ifdef MCIOLE
push word [timer-data]
push word 0
push word 10
api 1,50
mov [query_ptr-data],ax
mov [query_ptr+2-data],dx
or ax,dx
jz fatal
push word 0
push word 0
push ds
push word object_window-data
push ds
push word object_rect-data
push ds
push word object_bounds-data
call far [query_ptr-data]
mov [stop_result-data],ax
mov ax,[object_window-data]
mov si,object_rect-data
mov cx,8
.check_rects:
or ax,[si]
add si,2
loop .check_rects
mov [final_count-data],ax
mov ax,[object_guard-data]
xor ax,0xa5a5
mov [bad-data],ax
%endif
%ifndef LOAD_ONLY
push word [before-data]
push word 0
push word 3
api 1,50
mov [start_ptr-data],ax
mov [start_ptr+2-data],dx
or ax,dx
jz fatal
push word [before-data]
push word 0
push word 4
api 1,50
mov [stop_ptr-data],ax
mov [stop_ptr+2-data],dx
or ax,dx
jz fatal
push word [before-data]
push word 0
push word 2
api 1,50
mov [query_ptr-data],ax
mov [query_ptr+2-data],dx
or ax,dx
jz fatal
push word [timer-data]
push word 0
push word 607
api 1,50
mov [time_ptr-data],ax
mov [time_ptr+2-data],dx
or ax,dx
jz fatal
%ifdef NO_TIMER
; The report exists only once the default provider is loaded. Publish
; this task ID before yielding to the foreground controls on this VM.
api 1,36
mov [timer_task-data],ax
push ds
push word filename-data
push word 0
api 1,83
cmp ax,-1
je fatal
push ax
api 1,81
; Capture three full negative windows on the fresh default provider
; before starting the periodic callback in this same module.
%assign sample 0
%rep 3
call wait_interval
call far [query_ptr-data]
mov [quiet-data+4*sample],ax
mov [quiet-data+4*sample+2],dx
%assign sample sample+1
%endrep
%endif
%ifdef PLAYBACK
queue_wave
%endif
call far [start_ptr-data]
mov [timer-data],ax
call wait_interval
call far [query_ptr-data]
mov [before-data],ax
mov [bad-data],dx
call far [stop_ptr-data]
mov [stop_result-data],ax
; Drain callbacks in flight for five 20 ms periods. Keep the full
; 750 ms quiet window after this sample and the timer-free control.
mov word [interval-data],100
call wait_interval
mov word [interval-data],750
call far [query_ptr-data]
mov [settled-data],ax
%ifdef PLAYBACK
; Check completion after 850 ms, before the full quiet window.
sample_wave
%endif
call wait_interval
call far [query_ptr-data]
mov [final_count-data],ax
or [bad-data],dx
%ifdef PLAYBACK
finish_wave
%endif
%endif
push ds
push word filename-data
push word 0
api 1,83
mov [file-data],ax
cmp ax,-1
je fatal
push ax
push ds
push word report-data
push word report_end-report
api 1,86
push word [file-data]
api 1,81
mov ax,0x4c00
int 0x21
fatal:
mov ax,0x4c01
int 0x21
%ifndef LOAD_ONLY
wait_interval:
call far [time_ptr-data]
mov [tick-data],ax
; Block on USER messages instead of spinning on Yield. Only the measured
; multimedia clock can complete an interval, including the quiet controls.
push word 0
push word 0
push word 50
push word 0
push word 0
api 2,10
test ax,ax
jz fatal
mov [wake-data],ax
.loop:
push ds
push word message-data
push word 0
push word 0
push word 0
api 2,108
test ax,ax
jz fatal
call far [time_ptr-data]
sub ax,[tick-data]
cmp ax,[interval-data]
jb .loop
push word 0
push word [wake-data]
api 2,12
test ax,ax
jz fatal
ret
%endif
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
report:
%ifdef PLAYBACK
media_result
%endif
db 'MMT1'
timer: dw 0
before: dw 0
stop_result: dw 0xffff
settled: dw 0
final_count: dw 0
bad: dw 0
module_path: times 260 db 0
%ifdef NO_TIMER
quiet: times 3 dd 0xffffffff
timer_task: dw 0
%endif
report_end:
start_ptr: dd 0
stop_ptr: dd 0
query_ptr: dd 0
time_ptr: dd 0
tick: dw 0
interval: dw 750
%ifndef LOAD_ONLY
wake: dw 0
message: times 18 db 0
%endif
file: dw 0
%ifdef PLAYBACK
filename: db 'MEDPROBE.BIN',0
media_data
%else
filename: db 'MMTPROB.BIN',0
%endif
%ifdef MCIOLE
mm_name: db 'MCIOLE16.DLL',0
object_window: dw 0xa5a5
object_rect: times 4 dw 0xa5a5
object_bounds: times 4 dw 0xa5a5
object_guard: dw 0xa5a5
%elifdef OLESERVER
mm_name: db 'OLESVR.DLL',0
%else
mm_name: db 'MMSYSTEM.DLL',0
%endif
dll_name: db 'MMTPROBE.DLL',0
data_end:
image_end:
