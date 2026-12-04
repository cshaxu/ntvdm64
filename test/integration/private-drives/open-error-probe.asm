; Independent DOS control for missing leaf versus missing parent errors.
; Each record contains AX and FLAGS from INT21/AH3D (write, compatible share).
bits 16
org 100h
    push cs
    pop ds
    mov di,records
    mov dx,missing_leaf
    call check_open
    mov dx,missing_parent
    call check_open
    mov dx,existing
    call check_open
    mov dx,report
    xor cx,cx
    mov ah,3ch
    int 21h
    jc failed
    mov bx,ax
    mov dx,records
    mov cx,12
    mov ah,40h
    int 21h
    jc failed
    mov ah,3eh
    int 21h
    mov ax,4c25h
    int 21h
failed:
    mov ax,4c01h
    int 21h
check_open:
%ifdef READ_OPEN
    mov ax,3d00h
%else
    mov ax,3d01h
%endif
    int 21h
    pushf
    pop cx
    mov [di],ax
    mov [di+2],cx
    add di,4
    test cx,1
    jnz .done
    mov bx,ax
    mov ah,3eh
    int 21h
.done:
    ret
records: times 12 db 0
missing_leaf: db 'C:\DETLOG.TXT',0
missing_parent: db 'C:\NO-PAREN\DETLOG.TXT',0
existing: db 'C:\MARKER.TXT',0
report: db 'C:\RESULT.TXT',0
