bits 16
org 100h
; Authored witness only. XP SYSI_SFT is List-of-Lists+4; each SFT block
; starts with a far link and a word count (sysvar.inc and sf.inc).
; Query before opening the receipt. Bound traversal; never write DOS state.
    mov ah,52h
    int 21h
    les bx,[es:bx+4]
    xor si,si
    mov cx,32
.next:
    cmp bx,0fffah
    ja malformed
    mov ax,[es:bx+4]
    test ax,ax
    jz malformed
    cmp ax,255
    ja malformed
    add si,ax
    jc malformed
    cmp word [es:bx],0ffffh
    je complete
    les bx,[es:bx]
    loop .next
malformed:
    mov ax,4c02h
    int 21h
complete:
    mov [count],si
    mov dx,path
    xor cx,cx
    mov ah,3ch
    int 21h
    jc malformed
    mov bx,ax
    mov dx,record
    mov cx,6
    mov ah,40h
    int 21h
    pushf
    push ax
    mov ah,3eh
    int 21h
    jc malformed
    pop ax
    popf
    jc malformed
    cmp ax,6
    jne malformed
    cmp word [count],40
    jne wrong_count
    mov ax,4c00h
    int 21h
wrong_count:
    mov ax,4c01h
    int 21h
record db 'SFT1'
count dw 0
path db 'FILES.BIN',0
