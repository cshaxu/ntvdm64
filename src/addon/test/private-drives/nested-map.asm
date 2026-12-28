; Authored inner-DOS witness; no runtime bootstrap or resident component.
bits 16
org 0x100
push cs
pop ds
push cs
pop es
mov si, 0x81
.space:
lodsb
cmp al, ' '
je .space
cmp al, 'A'
je .role
cmp al, 'B'
jne .bad_role
.role:
mov [role], al
mov [output_role], al
mov [message_role], al
mov dx, input
mov ax, 0x3d00
int 0x21
jc .bad_read
mov bx, ax
mov dx, buffer
mov cx, 11
mov ah, 0x3f
int 0x21
jc .bad_read
cmp ax, 10
jne .bad_read
mov ah, 0x3e
int 0x21
jc .bad_read
cld
mov si, buffer
mov di, expected
mov cx, 10
repe cmpsb
jne .bad_read
mov dx, output
xor cx, cx
mov ah, 0x3c
int 0x21
jc .bad_write
mov bx, ax
mov dx, message
mov cx, message_end-message
mov ah, 0x40
int 0x21
jc .bad_write
cmp ax, message_end-message
jne .bad_write
mov ah, 0x3e
int 0x21
jc .bad_write
mov bx, 1
mov dx, message
mov cx, message_end-message
mov ah, 0x40
int 0x21
mov al, [role]
sub al, 'A'
add al, 37
mov ah, 0x4c
int 0x21
.bad_read:
mov ax, 0x4c33
int 0x21
.bad_write:
mov ax, 0x4c34
int 0x21
.bad_role:
mov ax, 0x4c35
int 0x21
input: db 'C:\NESTED.TXT',0
output: db 'C:\NEST'
output_role: db 'A'
db '.OK',0
role: db 0
expected: db 'NESTED-MAP'
message: db 'NESTED-MAP-'
message_role: db 'A',13,10
message_end:
buffer: times 11 db 0
