cpu 386
bits 32

%macro vmm_call 1
    int 20h
    dd 10000h + %1
%endmacro
%macro vpicd_call 1
    int 20h
    dd 30000h + %1
%endmacro
%macro host_notify 1
    db 0c4h,0c5h,0b2h,%1
%endmacro

client_esi equ 4
client_ebx equ 16
client_edx equ 20
client_ecx equ 24
client_eax equ 28
client_flags equ 44
screen_header equ 36

struc vm
    vm_generation_low: resd 1
    vm_generation_high: resd 1
    vm_executable: resd 1
    vm_semaphore: resd 1
    vm_waiting: resd 1
    vm_io_buffer: resd 1
    vm_codepage: resd 1
    vm_token_low: resd 1
    vm_token_high: resd 1
    vm_physical: resd 1
    vm_return_word: resd 1
    vm_return_repeat: resd 1
    vm_mouse_saved: resd 1
    vm_mouse_mask: resd 1
    vm_mouse_address: resd 1
    vm_mouse_shows: resd 1
endstruc

segment _LTEXT public align=16 class=CODE use32
global control, api
%include "vm.inc"
%include "command.inc"
%include "input.inc"
%include "video.inc"

segment _LDATA public align=16 class=DATA use32
global mltitask_ddb
mltitask_ddb:
    dd 0,7f800300h,100h
    db 'NTVDM64 '
    dd 80000000h,control,api,api,0,0,0,0,0
vm_offset: dd 0
generation: dq 0
v86_callback: dd 0
command_callback: dd 0
mouse_callback: dd 0
directory_buffer: dd 0
irq_handle: dd 0
irq_serial_low: dd 0
irq_serial_high: dd 0
irq_count: dd 0
irq_error: dd 0
irq_descriptor: dd 0ffffh,notification_interrupt,0,0,0,0,500
