; Independent DOS SB2 witness: original provider A220 I5 D1, 8kHz DMA PCM.
; No original guest replacement. Match MEDPROBE's 500Hz then1000Hz output.
bits 16
org 100h
mov sp,stack_top
mov bx,(program_end-$$+100h+15)/16
mov ah,4ah
int 21h
jc fatal
mov bx,2000h
mov ah,48h
int 21h
jc fatal
mov [allocation],ax
add ax,0fffh
and ax,0f000h
mov [buffer_seg],ax
mov es,ax
xor di,di
mov bx,250
.tone500:
mov al,90h
mov cx,8
rep stosb
mov al,70h
mov cx,8
rep stosb
dec bx
jnz .tone500
mov bx,500
.tone1000:
mov al,90h
mov cx,4
rep stosb
mov al,70h
mov cx,4
rep stosb
dec bx
jnz .tone1000
call reset_dsp
call read_dsp
cmp al,0aah
jne fatal
mov [reset_reply],al
mov al,0e1h
call write_dsp
call read_dsp
mov [version],al
call read_dsp
mov [version+1],al
mov ax,350dh
int 21h
mov [old_vector],bx
mov [old_vector+2],es
mov dx,irq_handler
mov ax,250dh
int 21h
in al,21h
mov [old_mask],al
and al,0dfh
out 21h,al
; Probe the DSP software IRQ separately: F2h uses the delayed IRQ path,
; whereas DMA completion below uses the immediate path.
mov al,0f2h
call write_dsp
xor ah,ah
int 1ah
mov [start_tick],dx
.wait_probe:
cmp word [irq_count],0
jne .probe_done
int 28h
xor ah,ah
int 1ah
sub dx,[start_tick]
cmp dx,73
jb .wait_probe
jmp .finished
.probe_done:
pushf
cli
mov ax,[irq_count]
mov [probe_irq_count],ax
mov word [irq_count],0
popf
pushf
cli
mov al,5
out 0ah,al
xor al,al
out 0ch,al
mov al,49h
out 0bh,al
xor al,al
out 02h,al
out 02h,al
mov ax,[buffer_seg]
shr ax,12
out 83h,al
mov ax,7999
out 03h,al
mov al,ah
out 03h,al
mov al,1
out 0ah,al
popf
mov al,0d1h
call write_dsp
mov al,40h
call write_dsp
mov al,131                 ; 1000000/(256-131) = 8000Hz
call write_dsp
mov al,14h
call write_dsp
mov al,7999 & 255
call write_dsp
mov al,7999 >> 8
call write_dsp
xor ah,ah
int 1ah
mov [start_tick],dx
.wait:
cmp word [irq_count],0
jne .finished
int 28h
xor ah,ah
int 1ah
sub dx,[start_tick]
cmp dx,73
jb .wait
.finished:
mov al,5
out 0ah,al
call reset_dsp
mov al,[old_mask]
out 21h,al
push ds
lds dx,[old_vector]
mov ax,250dh
int 21h
pop ds
mov es,[allocation]
mov ah,49h
int 21h
mov dx,filename
xor cx,cx
mov ah,3ch
int 21h
jc fatal
mov bx,ax
mov dx,report
mov cx,report_end-report
mov ah,40h
int 21h
mov ah,3eh
int 21h
cmp word [irq_count],0
je fatal
cmp word [probe_irq_count],1
jne fatal
mov ax,4c00h
int 21h
fatal:
mov ax,4c01h
int 21h
reset_dsp:
mov dx,226h
mov al,1
out dx,al
mov cx,1000
.delay: loop .delay
xor al,al
out dx,al
ret
write_dsp:
push ax
mov dx,22ch
mov cx,0ffffh
.wait:
in al,dx
test al,80h
jz .ready
loop .wait
pop ax
jmp fatal
.ready:
pop ax
out dx,al
ret
read_dsp:
mov dx,22eh
mov cx,0ffffh
.wait:
in al,dx
test al,80h
jnz .ready
loop .wait
jmp fatal
.ready:
mov dx,22ah
in al,dx
ret
irq_handler:
push ax
push dx
mov dx,22eh
in al,dx
inc word [cs:irq_count]
mov al,20h
out 20h,al
pop dx
pop ax
iret
allocation: dw 0
buffer_seg: dw 0
old_vector: dd 0
old_mask: db 0
start_tick: dw 0
filename: db 'SBAUDIO.BIN',0
report: db 'SBA2'
reset_reply: db 0
version: dw 0
irq_count: dw 0
probe_irq_count: dw 0
report_end:
times 256 db 0
stack_top:
program_end:
