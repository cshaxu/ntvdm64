; Protected-mode Win16 INT 21h witness in a disposable CP936 guest.
; Provide C:\目录, an unused guest Q: and a fresh C:\LFNPATH.BIN name.
; Eight 16-byte records: WORD stage, CF, AX, mismatch, then 8 output bytes.
; Require all stages in order with CF=mismatch=0. A shorter file is incomplete.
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
dw 0x0302,2,0x100,0x1000  ; Windows EXE, multiple data, auto DS2
dw 0,1,0,2                ; entry CS1:0, automatic SS2
dw 2,2,0                  ; segments, modules, nonresident bytes
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0                    ; Windows target
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x2000
resources: dw 0,0
resident: db 7,'LFNPATH'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0                       ; Offset zero is the empty import-name sentinel.
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0
entries_end:
align 16,db 0
code:
init_call: db 0x9a
dw 0xffff,0
push di
init_app_call: db 0x9a
dw 0xffff,0
push ds
push word report_name-data
push word 0
create_call: db 0x9a
dw 0xffff,0
cmp ax,-1
je failed
mov [file-data],ax
mov dl,2                       ; Select C: for the default-drive query.
mov ah,0eh
int 21h

%macro probe 2-3
 mov word [stage-data],%1
 mov ax,%2
 stc
 int 21h
 mov [result-data],ax
 sbb ax,ax
 neg ax
 mov [carry-data],ax
 mov [mismatch-data],ax
%if %0 == 3
 ; Compare the exact CP936 bytes including the terminating NUL.
 push ds
 pop es
 mov si,buffer-data
 mov di,%3-data
 mov cx,folder_end-%3
 cld
 repe cmpsb
 je %%done
 mov word [mismatch-data],1
%%done:
%endif
 call record
%endmacro

mov dx,folder-data
probe 1,713bh
mov dl,3
mov si,buffer-data
probe 2,7147h,leaf
xor dx,dx
mov si,buffer-data
probe 3,7147h,leaf
mov dx,root-data
probe 4,713bh
mov dl,3
mov si,buffer-data
probe 5,7147h,empty
mov bx,0011h                   ; BH create, BL one-based Q:
mov dx,folder-data
probe 6,71aah
cmp word [carry-data],0
jne skipped
mov bx,0211h
mov dx,buffer-data
probe 7,71aah,folder
mov bx,0111h                   ; Always remove after creation, even on mismatch.
xor dx,dx
probe 8,71aah
jmp finish
skipped:
mov word [mismatch-data],2
mov word [stage-data],7
call record
mov word [stage-data],8
call record
finish:
push word [file-data]
close_call: db 0x9a
dw 0xffff,0
mov al,[exit_code-data]
mov ah,4ch
int 21h
failed:
mov ax,4c01h
int 21h

record:
cmp word [mismatch-data],0
je .write
mov byte [exit_code-data],1
.write:
push word [file-data]
push ds
push word stage-data
push word 16
write_call: db 0x9a
dw 0xffff,0
cmp ax,16
je .clear
mov byte [exit_code-data],1
.clear:
; Poison the next result so stale bytes cannot satisfy a subsequent query.
push ds
pop es
mov di,buffer-data
mov cx,260
mov al,0ffh
cld
rep stosb
ret
code_end:
dw 5
%macro fixup 2-3 1
db 3,1
dw %1-code+1,%3,%2
%endmacro
fixup init_call,91
fixup init_app_call,5,2
fixup create_call,83
fixup write_call,86
fixup close_call,81
align 16,db 0
data:
times 32 db 0
file: dw 0
exit_code: db 0
report_name: db 'C:\LFNPATH.BIN',0
root: db 'C:\',0
folder: db 'C:\'
leaf:
%ifdef LONG_CDS
 times 8 db 'LONGNAME\'
%endif
db 0c4h,0bfh,0c2h,0bch     ; 目录
empty: db 0
folder_end:
stage: dw 0
carry: dw 0
result: dw 0
mismatch: dw 0
buffer: times 260 db 0ffh
data_end:
image_end:
