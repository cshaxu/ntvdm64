; DOS-only test parent. Verify the complete child termination status, including
; AH (termination kind), before accepting any subsequent probe.
bits 16
org 100h
    mov sp, stack_top
    mov bx, (plan - $$ + 100h + 256 + 15) / 16
    mov ah, 4ah
    int 21h
    jc failed
    mov [params+4], ds
    mov [params+8], ds
    mov [params+12], ds
    ; A mapped-drive probe may leave C: selected. The next child path
    ; is relative to this parent on its original test volume.
    mov ah, 19h
    int 21h
    mov [drive], al
    mov si, plan
next:
    cmp byte [si], 0ffh
    je passed
    mov dl, [drive]
    mov ah, 0eh
    int 21h
    mov dx, tag
    mov ah, 9
    int 21h
    inc byte [tag+3]
    push ds
    pop es
    lea dx, [si+1]
    lea bx, [si+17]
    mov [params+2], bx
    mov bx, params
    mov ax, 4b00h
    push ds
    push si
    int 21h
    pop si
    pop ds
    jc failed
    mov ah, 4dh
    int 21h
    cmp ah, 0
    jne failed
    cmp al, [si]
    jne failed
    add si, 21
    jmp next
failed:
    mov ax, 4c7fh
    int 21h
passed:
    mov ax, 4c00h
    int 21h

; Some probes terminate without CR/LF. Start each witness on a fresh row.
tag db 13,10,'#0#','$'
drive db 0
params dw 0, 0, 0, 5ch, 0, 6ch, 0
times 2048 db 0
stack_top:
plan: ; appended by probe-batch.mjs (up to ten records, then FF)
