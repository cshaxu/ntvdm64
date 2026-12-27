; Real DOS negative pipe path: neither wait nor call may hang when no server
; owns the requested name.  Both original DOS calls must return an error.
bits 16
org 100h

start:
    push cs
    pop ds
    mov ax, 5f38h                ; DosWaitNmPipe
    xor bx, bx
    mov cx, 100                  ; bounded original DOS timeout
    mov dx, pipe_name
    int 21h
    jnc failure

    ; Use the same DS:SI parameter block as the positive CallNamedPipe
    ; case. A null SI would test an invalid request at the PSP, not timeout.
    mov [call_parameters+6], ds
    mov [call_parameters+12], ds
    mov [call_parameters+18], ds
    mov [call_parameters+22], ds
    mov ax, 5f37h
    mov si, call_parameters
    int 21h
    jnc failure

    mov dx, success
    mov cx, success_end-success
    mov bx, 1
    mov ah, 40h
    int 21h
    mov ax, 4c00h
    int 21h

failure:
    mov dx, failed
    mov cx, failed_end-failed
    mov bx, 1
    mov ah, 40h
    int 21h
    mov ax, 4c01h
    int 21h

call_parameters:
    dd 100
    dw bytes_read, 0
    dw 4
    dw pong, 0
    dw 4
    dw ping, 0
    dw pipe_name, 0
ping db 'PING'
pong times 4 db 0
bytes_read dw 0
pipe_name db '\\.\PIPE\NTP-NO-SERVER', 0
success db 'PIPE-TIMEOUT-OK', 13, 10
success_end:
failed db 'PIPE-TIMEOUT-FAIL', 13, 10
failed_end:
