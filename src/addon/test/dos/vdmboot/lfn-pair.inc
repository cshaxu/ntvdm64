bits 16
org 100h
; Both DOS VMs publish readiness only after changing their two directories.
mov ax,1683h
int 2fh
mov [vm],bx
mov ax,6601h
int 21h
mov [page],bx
; The test directory varies with the selected physical slot. Read paths
; as data and leave both executable images independent of that directory.
mov dx,config
mov ax,3d00h
int 21h
jc failed
mov bx,ax
mov dx,remote
mov cx,paths_end-remote
mov ah,3fh
int 21h
jc failed
cmp ax,paths_end-remote
jne failed
mov ah,3eh
int 21h
jc failed
mov al,[remote]
mov [f0],al
mov [f1],al
mov [f2],al
mov [f4],al
mov [f5],al
mov [missing],al
cmp byte [instance_file],0
je change_dirs
; VMD's original mouse instance and callback queries from the live DOS VM.
push ds
mov ax,1607h
mov bx,000ch
xor cx,cx
int 2fh
pop ds
mov [instance_record],cx
push ds
mov ax,1607h
mov bx,000ch
mov cx,1
mov si,0ffffh
int 2fh
mov dx,ds
pop ds
mov [instance_record+2],ax
mov [instance_record+4],dx
mov [instance_record+6],si
mov dx,instance_file
xor cx,cx
mov ah,3ch
int 21h
jc failed
mov bx,ax
mov dx,instance_record
mov cx,8
mov ah,40h
int 21h
jc failed
cmp ax,8
jne failed
mov ah,3eh
int 21h
jc failed
change_dirs:
mov dx,local
mov ah,3bh
int 21h
jc failed
mov dx,remote
mov ah,3bh
int 21h
jc failed
mov dx,ready
call report
.wait:
mov ax,1680h
int 2fh
mov dx,peer
mov ax,4300h
int 21h
jc .wait
mov dl,[remote]
and dl,0dfh
sub dl,'A'
mov ah,0eh
int 21h
mov di,results
mov si,bare
call check
mov dl,2
mov ah,0eh
int 21h
%assign i 0
%rep 7
mov si,f%+i
call check
%assign i i+1
%endrep
; Missing long names must not alias an existing 8.3 prefix.
mov si,missing
mov bx,40h
call open_existing
jc .missing
mov bx,ax
mov ah,3eh
int 21h
xor ax,ax
.missing:
mov [missing_error],ax
; Reopen the Chinese file for update without creating or truncating it.
mov si,f4
mov bx,42h
call open_existing
jc .write_error
mov bx,ax
mov dx,owner
mov cx,1
mov ah,40h
int 21h
jc failed
cmp ax,1
jne failed
mov ah,3eh
int 21h
jc failed
xor ax,ax
.write_error:
mov [write_error],ax
cmp byte [prompt],0
je finish
; COMMAND /K continues in the editor's working directory.
mov dx,prompt
mov ah,3bh
int 21h
jc failed
mov dl,[prompt]
and dl,0dfh
sub dl,'A'
mov ah,0eh
int 21h
finish:
mov dx,done
call report
mov ax,4c00h
int 21h
failed:
mov ax,4c01h
int 21h

open_existing:
push di
xor di,di
mov ax,716ch
xor cx,cx
mov dx,1
stc
int 21h
pop di
ret

check:
mov bx,40h
call open_existing
jc .error
mov bx,ax
mov dx,di
mov cx,1
mov ah,3fh
int 21h
jc failed
cmp ax,1
jne failed
mov ah,3eh
int 21h
jc failed
jmp .next
.error:
mov [di+1],ax
.next:
add di,3
ret

report:
; The peer checks RDY by name and Windows opens END. Publish only after close.
push dx
mov dx,staging
mov ah,3ch
xor cx,cx
int 21h
jc failed
mov bx,ax
mov ah,40h
mov dx,vm
mov cx,enddata-vm
int 21h
jc failed
cmp ax,enddata-vm
jne failed
mov ah,3eh
int 21h
jc failed
pop di
push ds
pop es
mov dx,staging
mov ah,56h
int 21h
jc failed
ret

staging db 'C:\',SELF,'.TMP',0
ready db 'C:\',SELF,'.RDY',0
peer db 'C:\',PEER,'.RDY',0
done db 'C:\',SELF,'.END',0
local db 'C:\V',SELF,0
config db 'C:\',SELF,'.LFN',0
bare db 'Directory check.txt',0
f0 db '?:OWN.TXT',0
f1 db '?:FilenameBeyond83.txt',0
f2 db '?:Directory check.txt',0
f4 db '?:',0d6h,0d0h,0ceh,0c4h,' filename.txt',0
f5 db '?:Long Subdirectory\Directory check.txt',0
f6 db 'C:Directory check.txt',0
missing db '?:Filename Missing.txt',0
owner db SELF
vm dw 0
page dw 0
results times 24 db 0
missing_error dw 0
write_error dw 0
enddata:

instance_record times 4 dw 0
section .bss
remote resb 128
f3 resb 128
prompt resb 128
instance_file resb 128
paths_end:
