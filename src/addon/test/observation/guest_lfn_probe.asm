; Independent LFN witness; original guest binaries are never modified.
%ifdef WOW
bits 16
org 0
db 'MZ'
dw (image_end-$$) % 512,((image_end-$$)+511)/512,0,4,0,0xffff,0,0x100,0,0,0,0x40,0
times 0x3c-($-$$) db 0
dd ne
ne:
db 'NE',5,1
dw entries-ne,entries_end-entries
dd 0
dw 0x0302,2,0x100,0x1000
dw 0,1,0,2
dw 2,2,0
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x4000
resources: dw 4,0
resident: db 7,'LFNTEST'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
keyboard: db 8,'MMSYSTEM'
entries: db 0
entries_end:
%assign calls 0
%macro api 2
%assign calls calls+1
..@call_%[calls]: db 0x9a
dw 0xffff,0
%xdefine module_%[calls] %1
%xdefine ordinal_%[calls] %2
%endmacro

align 16,db 0
code:
api 1,91
test ax,ax
jz fatal
push di
api 2,5
test ax,ax
jz fatal
push ds
pop es
%else
bits 16
org 100h
data equ 0
push cs
pop ds
push cs
pop es
%endif
mov ax,6601h
int 21h
mov [(codepage-data)],bx
mov word [(phase-data)],10
mov ax,7139h
mov dx,(directory-data)
stc
int 21h
jc fail
; Exercise both DOS/WOW directory callback directions before file operations.
mov word [(phase-data)],11
mov ax,7147h
xor dx,dx
mov si,(cwd_before-data)
stc
int 21h
jc fail
mov ax,713bh
mov dx,(directory-data)
stc
int 21h
jc fail
mov ax,7147h
xor dx,dx
mov si,(cwd_after-data)
stc
int 21h
jc fail
mov si,(cwd_before-data)
mov di,(cwd_after-data)
compare_child:
lodsb
cmp al,[di]
jne directory_changed
inc di
test al,al
jnz compare_child
jmp directory_mismatch
directory_changed:
mov ax,713bh
mov dx,(parent_directory-data)
stc
int 21h
jc fail
mov ax,7147h
xor dx,dx
mov si,(cwd_after-data)
stc
int 21h
jc fail
mov si,(cwd_before-data)
mov di,(cwd_after-data)
compare_parent:
lodsb
cmp al,[di]
jne directory_mismatch
inc di
test al,al
jnz compare_parent
jmp directory_verified
directory_mismatch:
mov ax,0ffffh
stc
jmp fail
directory_verified:
mov word [(phase-data)],1
mov ax,716ch
mov bx,2
xor cx,cx
mov dx,10h
xor di,di
mov si,(name1-data)
stc
int 21h
jc fail
mov bx,ax
mov dx,(payload-data)
mov cx,4
mov ah,40h
int 21h
jc fail
cmp ax,4
jne fail
mov ah,3eh
int 21h
jc fail
mov word [(phase-data)],2
mov ax,7156h
mov dx,(name1-data)
mov di,(name2-data)
stc
int 21h
jc fail
mov word [(phase-data)],11
mov ax,716ch
xor bx,bx
xor cx,cx
mov dx,1
xor di,di
mov si,(name2-data)
stc
int 21h
jc fail
mov bx,ax
mov dx,(readbuf-data)
mov cx,5
mov ah,3fh
int 21h
jc fail
cmp ax,4
jne fail
cmp dword [(readbuf-data)],314e464ch
jne fail
mov ah,3eh
int 21h
jc fail
mov word [(phase-data)],3
mov ax,714eh
mov dx,(pattern-data)
mov di,(findbuf-data)
xor cx,cx
mov si,1
stc
int 21h
jc fail
mov [(search-data)],ax
; Keep two independent searches live across the runner's concurrent barrier.
mov ax,714eh
mov dx,(pattern-data)
mov di,(findbuf2-data)
xor cx,cx
mov si,1
stc
int 21h
jc fail
mov [(search2-data)],ax
cmp ax,[(search-data)]
je fail
mov dx,(readyname-data)
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,(search-data)
mov cx,4
mov ah,40h
int 21h
jc fail
cmp ax,4
jne fail
mov ah,3eh
int 21h
jc fail
wait_release:
%ifdef WOW
api 1,29
%else
int 28h
%endif
mov ax,3d00h
mov dx,(goname-data)
int 21h
jnc released
cmp ax,2
jne fail
jmp wait_release
released:
mov bx,ax
mov ah,3eh
int 21h
jc fail
mov word [(phase-data)],4
mov bx,[(search-data)]
mov ax,714fh
mov di,(findbuf2-data)
mov si,1
stc
int 21h
jnc fail
cmp ax,18
jne fail
mov ax,71a1h
mov bx,[(search-data)]
stc
int 21h
jc fail
; A closed handle must not close or consume the second active search.
mov ax,71a1h
mov bx,[(search-data)]
stc
int 21h
jnc fail
cmp ax,6
jne fail
mov ax,714fh
mov bx,[(search2-data)]
mov di,(findbuf2-data)
mov si,1
stc
int 21h
jnc fail
cmp ax,18
jne fail
mov ax,71a1h
mov bx,[(search2-data)]
stc
int 21h
jc fail
mov word [(phase-data)],5
mov ax,7141h
mov dx,(name2-data)
xor si,si
xor cx,cx
stc
int 21h
jc fail
mov word [(phase-data)],6
mov ax,716ch
mov bx,0
xor cx,cx
mov dx,1
xor di,di
mov si,(name2-data)
stc
int 21h
jnc fail
cmp ax,2
jne fail
mov word [(phase-data)],12
mov ax,713ah
mov dx,(directory-data)
stc
int 21h
jc fail
mov word [(phase-data)],7
xor ax,ax
clc
fail:
mov [(result-data)],ax
pushf
pop ax
mov [(flags-data)],ax
mov dx,(reportname-data)
xor cx,cx
mov ah,3ch
int 21h
jc exitbad
mov bx,ax
mov dx,(report-data)
mov cx,(reportend-data)-(report-data)
mov ah,40h
int 21h
mov ah,3eh
int 21h
cmp word [(phase-data)],7
jne exitbad
mov ax,4c00h
int 21h
exitbad:
mov ax,4c01h
int 21h
fatal:
mov ax,4c02h
int 21h
%ifdef WOW
code_end:
dw calls
%assign i 1
%rep calls
db 3,1
dw ..@call_%[i]-code+1,module_%[i],ordinal_%[i]
%assign i i+1
%endrep
align 16,db 0
data:
times 32 db 0
%endif
parent_directory: db '..',0
cwd_before: times 260 db 0
cwd_after: times 260 db 0
directory: db 'Long directory created by guest',0
name1: db 'Long directory created by guest\Long file created by guest.txt',0
name2: db 'Long directory created by guest\Long file caf',82h,' renamed by guest.txt',0
pattern: db 'Long directory created by guest\Long file*.txt',0
payload: db 'LFN1'
reportname: db 'RESULT.BIN',0
readbuf: times 5 db 0
readyname: db 'READY.BIN',0
goname: db 'GO',0
search: dw 0
search2: dw 0
report: db 'LFN1'
phase: dw 0
result: dw 0
flags: dw 0
findbuf: times 320 db 0
findbuf2: times 320 db 0
codepage: dw 0
reportend:

%ifdef WOW
data_end:
image_end:
%endif
