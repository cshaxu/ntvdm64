bits 16
org 100h
push cs
pop ds
mov ax,1683h
int 2fh
mov [vmid],bx
mov ah,51h
int 21h
mov [psp],bx
mov dx,running
call write_result
.peer:
mov ax,1680h
int 2fh
mov dx,peer
mov ax,3d00h
int 21h
jc .peer
mov bx,ax
mov ah,3eh
int 21h
%ifdef PDB_PAIR
mov dx,paired
call write_result
%endif
; Use a valid DTA address whose segment deliberately differs from the PSP.
; Exercise the allocated callback through its real V86 far-call trampoline.
%ifdef PDB_CALL_CALLBACK
push es
mov ax,1684h
mov bx,7fe3h
xor di,di
xor dx,dx
mov es,dx
int 2fh
mov ax,es
or ax,di
jz .no_callback
mov [api_far],di
mov [api_far+2],es
mov eax,2
call far [api_far]
cmp eax,050424450h
jne .no_callback
test ebx,ebx
jz .no_callback
mov [callback_far],ebx
pushad
push ds
call far [callback_far]
pop ds
popad
.no_callback:
pop es
%endif
mov ax,cs
inc ax
mov ds,ax
mov dx,dta-16
mov ah,1ah
int 21h
push cs
pop ds
mov ah,2fh
int 21h
mov [dta_off],bx
mov [dta_seg],es
mov ah,51h
int 21h
cmp bx,[psp]
jne fail
mov ax,cs
inc ax
cmp ax,[dta_seg]
jne fail
; Switch only to the genuine parent PSP and restore before file operations.
; Keep distinct PSP values in the two VMs across repeated scheduling yields.
%if ROLE = 'A'
mov bx,[16h]
%else
mov bx,[psp]
%endif
mov [expected_psp],bx
mov ah,50h
int 21h
.switch_check:
mov ax,1680h
int 2fh
mov ah,51h
int 21h
cmp bx,[expected_psp]
jne .switch_bad
dec word [switch_count]
jnz .switch_check
mov [parent_seen],bx
mov bx,[psp]
mov ah,50h
int 21h
mov ah,51h
int 21h
cmp bx,[psp]
jne fail
mov ah,2fh
int 21h
cmp bx,[dta_off]
jne fail
mov ax,es
cmp ax,[dta_seg]
jne fail
mov ax,[expected_psp]
cmp ax,[parent_seen]
jne fail
mov dx,keybuffer
mov ax,4810h
int 2fh
mov [key_ax],ax
%ifdef PDB_DOSKEY_FIXTURE
push es
xor di,di
xor ax,ax
mov es,ax
mov ax,1684h
mov bx,7fe3h
int 2fh
mov ax,es
or ax,di
jz .fixture_fail
mov [api_far],di
mov [api_far+2],es
mov eax,3
mov ecx,1
mov dx,keybuffer
call far [api_far]
mov word [key_ax],1001h
test eax,eax
jnz .fixture_fail
mov word [key_ax],1002h
test ebx,ebx
jnz .fixture_fail
mov word [key_ax],1003h
cmp byte [keybuffer+1],4
jne .fixture_fail
mov word [key_ax],1004h
cmp dword [keybuffer+2],'PDB!'
jne .fixture_fail
mov word [key_ax],1005h
cmp byte [keybuffer+6],13
jne .fixture_fail
mov eax,3
mov ecx,2
mov dx,keybuffer
call far [api_far]
mov word [key_ax],2001h
test eax,eax
jnz .fixture_fail
mov word [key_ax],2002h
cmp byte [keybuffer+1],4
jne .fixture_fail
mov word [key_ax],2003h
cmp dword [keybuffer+2],'exit'
jne .fixture_fail
mov word [key_ax],2004h
cmp byte [keybuffer+6],13
jne .fixture_fail
mov byte [keybuffer+1],55h
mov eax,3
mov ecx,3
mov dx,keybuffer
call far [api_far]
mov word [key_ax],3001h
cmp ax,4810h
jne .fixture_fail
mov word [key_ax],3002h
cmp ebx,1
jne .fixture_fail
mov word [key_ax],3003h
cmp byte [keybuffer+1],55h
jne .fixture_fail
mov word [key_ax],0beefh
pop es
jmp .fixture_done
.fixture_fail:
pop es
jmp fail
.fixture_done:
%endif
mov word [status],1
mov dx,done
call write_result
mov ax,4c00h
int 21h
.switch_bad:
mov bx,[psp]
mov ah,50h
int 21h
fail:
mov word [status],0ffffh
mov dx,done
call write_result
mov ax,4c01h
int 21h
write_result:
mov ah,3ch
xor cx,cx
int 21h
jc .return
mov bx,ax
mov dx,result
mov cx,result_end-result
mov ah,40h
int 21h
mov ah,3eh
int 21h
.return:
ret
%ifdef PDB_PAIR
%define PDB_DIR 'C:\'
paired db PDB_DIR,ROLE,'.PRG',0
%else
%defstr PDB_ROOT %!NTVDM_TEMP
%define PDB_DIR PDB_ROOT,'\p95\PATCH\'
%endif
running db PDB_DIR,ROLE,'.RUN',0
peer db PDB_DIR,PEER,'.RUN',0
done db PDB_DIR,ROLE,'.END',0
result:
status dw 0
vmid dw 0
psp dw 0
dta_off dw 0
dta_seg dw 0
parent_seen dw 0
key_ax dw 0
result_end:
api_far dd 0
callback_far dd 0
expected_psp dw 0
%ifndef PDB_YIELDS
%define PDB_YIELDS 500
%endif
switch_count dw PDB_YIELDS
keybuffer db 80,0
times 82 db 0
dta times 128 db 0
