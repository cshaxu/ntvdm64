bits 16
org 100h
; Lower DOS reports its native execution policy before VDMBOOT takes over.
xor bp,bp
xor si,si
mov ax,5307h
int 21h
jc error
add al,40
jmp short done
error:
mov al,255
done:
mov ah,4ch
int 21h
