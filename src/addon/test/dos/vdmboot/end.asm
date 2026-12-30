bits 16
org 100h
; Flush DOS, request BIOS power off, and fall back to a distinct reboot.
mov ah,0dh
int 21h
mov ax,5307h
mov bx,1
mov cx,3
int 15h
int 19h
