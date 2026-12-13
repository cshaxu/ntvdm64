; Independently authored IOS layout adapter, formerly IOSCMP95.SYS.
; COMPAT95 owns both relocated headers and the authoritative disk slots.
ios_stats dw 1,0
lpt_header times 18 db 0
com_header times 18 db 0
native_strategy dd 0
native_lpt dd 0
native_com dd 0
lpt_strategy:
 jmp far [cs:native_strategy]
lpt_interrupt:
 jmp far [cs:native_lpt]
com_interrupt:
 jmp far [cs:native_com]

; Caller disabled interrupts, ES=0; all validation has completed.
; No DOS call or failure is permitted in this commit.
ios_commit:
 push es
 push word 70h
 pop es
 mov word [es:90h],lpt_header
 mov [es:92h],cs
 mov word [es:0b4h],d_int13
 mov [es:0b6h],cs
 mov ax,[es:106h]
 mov [io_keys],ax
 mov eax,[es:10bh]
 mov [io_retry],eax
 mov eax,[es:10fh]
 mov [io_retry+4],eax
 mov word [es:17dh],io_enter
 mov [es:17fh],cs
 mov word [es:106h],d_int13
 mov [es:108h],cs
 mov word [ios_stats+2],1
 pop es
 ret

; XP NTIO msbio1.asm cdev -> chardev_entry. Keep the original packet,
; command tables, handlers and completion. Supply a separate DS only to
; CON input and PRN. Other devices still need the native BIOS data segment.
; This is a sparse data view, never a copy of the BIOS code or device chain.
align 16
io_data:
 times 0ch db 0
io_alt db 0
 times 18h-($-io_data) db 0
io_packet dd 0
 times 106h-($-io_data) db 0
io_keys dw 0
io_printer db 0
 times 10bh-($-io_data) db 0
io_retry times 4 dw 0
io_ds dw 0
io_continue dd 0

io_enter:
 ; NTIO pushed a near table address above the caller's far return.
 ; Stack the outer view so an interrupted request survives a nested one.
 push bp
 mov bp,sp
 push dword [cs:io_packet]
 push word [cs:io_printer]
 push word [cs:io_alt]
 push cs
 push word .back
 push word [bp+2]
 mov bp,[bp]
 ; Match the frame popped by NTIO after it writes the request status.
 push si
 push ax
 push cx
 push dx
 push di
 push bp
 push ds
 push es
 push bx
 mov bp,sp
 mov si,[bp+18]
 push word 70h
 pop ds
 mov ax,[si+2]
 mov [22h],al                       ; native AUX unit
 mov si,[si]
 push dword [18h]
 pop dword [cs:io_packet]
 cmp si,0fbh                        ; PRN table
 jne .console
 mov [cs:io_printer],ah
 jmp short .private
.console:
 cmp si,0e4h                        ; CON table
 jne .resume
 les bx,[18h]
 cmp byte [es:bx+2],5               ; peek does not consume ALTAH
 je .peek
 cmp byte [es:bx+2],4
 jne .resume
 cmp word [es:bx+18],0
 je .resume
 xor al,al
 xchg al,[0ch]                      ; take pending scan byte once
 jmp short .input
.peek:
 mov al,[0ch]
.input:
 mov [cs:io_alt],al
.private:
 mov ds,[cs:io_ds]
.resume:
 jmp far [cs:io_continue]

.back:
 pushf
 cli
 push bp
 mov bp,sp
 push ds
 push eax
 push bx
 push es
 push word 70h
 pop ds
 les bx,[cs:io_packet]
 cmp word [bp+14],1fah               ; CON table address in BIOS_DATA
 jne .restore
 cmp byte [es:bx+2],4
 jne .restore
 cmp word [es:bx+18],0
 je .restore
 cmp byte [0ch],0                   ; preserve Ctrl+Break during INT 16h
 jne .restore
 mov al,[cs:io_alt]
 mov [0ch],al
.restore:
 ; BP+4/6/8 hold outer ALTAH, printer and packet. Restore native
 ; ptrsav as well, since NTIO reloads it to finish the outer request.
 mov al,[bp+4]
 mov [cs:io_alt],al
 mov al,[bp+6]
 mov [cs:io_printer],al
 mov eax,[bp+8]
 mov [cs:io_packet],eax
 test eax,eax
 jz .done
 mov [18h],eax
.done:
 pop es
 pop bx
 pop eax
 pop ds
 pop bp
 popf
 add sp,8
 pop bp
 add sp,2
 retf
