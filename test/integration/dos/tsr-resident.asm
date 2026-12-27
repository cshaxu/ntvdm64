bits 16
org 100h

; Query the resident service after the original installer returns to COMMAND.
    mov ax, 0ad80h
    mov dx, keyboard
    cmp byte [82h], 'K'
    je query
    cmp byte [82h], 'N'
    jne failed
    mov ax, 1400h
    mov dx, national
query:
    push dx
    int 2fh
    pop dx
    cmp al, 0ffh
    jne failed
    mov ah, 9
    int 21h
    mov ax, 4c00h
    int 21h
failed:
    mov ax, 4c01h
    int 21h

keyboard db 13,10,'KB16-RESIDENT-OK',13,10,'$'
national db 13,10,'NLSFUNC-RESIDENT-OK',13,10,'$'
