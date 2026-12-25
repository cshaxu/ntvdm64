# DBT40 - Windows 3.0a and 3.1 on directory-backed DOS 6.22

[Queued proposal](../../proposals/proposal-directory-dos-boot-001.md) and
[earlier experiment](directory-dos-boot-dbt38.md). Research archive only.
Use a disposable short-name root, separate host package and owned instance.
Do not replace production binaries or use a live shared directory.

The original installers ran on fresh directories with 6.22 files and
owner-supplied loose ewin30 / ewin31 media, substituting the released mouse
driver in the source. Interactive 3.0a produced three groups. Automated 3.1
produced four. Original WIN.COM and KRNL386.EXE were retained. Enable only
the two project 386 drivers in the [386Enh] section. The pre-fix 3.0a R/S/3
and 3.1 S/3 runs returned DOS receipts, with paging off only for 3.1 /3.
Cold boots 1780168719 and 1061179854 read them back.
DOS rename, directory rename via INT 21h/56h, deletion, truncate and
copy passed. 1803537145 expanded an existing 17-byte file to 54645 bytes
after another allocation and verified its bytes. The new build rechecked
both enhanced modes. No claim of retail setup rerun after the paging fix.

## DBT40 paging fix | supersedes the prior Paging=off limitation
Only experimental VDMBOOT.COM + VDMFAT.DLL changed. Both sides required. Previous root build in before-paging. Original guest kernel and D36 host unchanged. No guest setup or Windows patches. The guest WINDOWS directory contains WIN386.SWP while active, MaxPagingFileSize=20628, SYSTEM.INI exact match 31default.ini.

Cause: INT 13 guest ES:BX was treated as a host-contiguous buffer for each 512 bytes. MGetVdmPointer resolves the first address. sim32.c:172,181 -> sas.h:89 -> ccpusas4.c:1273 c_GetLinAdd -> xtrn2phy(linear,0,...) (c_tlb.c:657,710,788-801) is a read translation; direct host stores do not dirty a guest page or exercise guest write faults. The later IRQ/INT 05 loop was a symptom. In page/, 1784139973 old transfer timed out after KRNL386. 1354769251 CPU reads without writes after transfer also timed out there. 1575054475 same-byte guest stores passed KRNL386 then exposed a second defect: split.txt, COMM.DRV LBA 7386h, 3964:0920 linear 39F60h has only 160 bytes before a page boundary; the translation for +511 did not match host pointer +511. This run exited without DOS receipt and is not a pass. No specific evicted PTE or victim byte was directly sampled.

Fix: reserve one aligned 4K page in existing 16K UMB (code ends before offset 1000h). Split CHS request into <=8 sector batches, req.ds carries sector offset. VDD maps only this page. Guest REP MOVSW performs read/write transfers with the real client buffer. First single-sector prototype 1051061017 passed. Final clean binaries, run31.py / run30.py with 3 followed by Enter, Program Manager About dialog captured then keyboard exit to DOS. No diagnostic VxD installed on final runs. All three exit=0, exact 3DONE.TXT and DOS version 6.22; no residual SWP. Released MOUSE.DRV, MLTITASK.386, INSIGNIA.386 byte-verified.
- page/1604478061-12c.bmp, page/I31.passed, Win3.1 Enhanced 35539 KB
- 1601963812-12c.bmp, I31, Win3.1 Enhanced 35539 KB
- 1069262738-12c.bmp, I30, Win3.0a Enhanced 67275K, SaveSettings=1.
The two 3.1 runs used copies of the same installation. No heavy paging stress or crash-recovery claims. accept.py staging limitations still apply. D41 diagnostic package did not start worker; all successful runs used original D36.

bc0f7bfdce986a650b4fe1c47b86ccdaadb27eced9938a773c9c23841826ec50 vdmboot.asm
5c6be2de8700adfe58b186bdc537a9b34893082065f8d59135f729b27867830f drives.inc
50387eb7f9d35e8c17d8452f33c01edf9427a12c4ef0dd7bbf289d1309a28ce3 vdmfat.c
6509c4cd190d1b337e0549307ba30ff5d8a3960095d779a166f172823d815992 persist.inc
9343b86477963258e60785b617cd37df9e195eea35ec88fa5fca8035d0ac7622 w9xfat.c
097f323986728828023fff8bc3cc723454e8a54b615af47790066538d6447ce2 VDMBOOT.COM
8e99812b18153e9fd8e0394b42512848be885a63f8d8fb5c5f1daa10b7118576 VDMFAT.DLL
66cc87e82eb894074c50076a4d954f9d592774ef64d7477e7ab88fd5579559cb 31default.ini


## Reproduction

Apply geometry.diff to a scratch copy of [W9XFAT](../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c)
(SHA256 9f24e2bff71b8e746d247164282a85a8835d1d98403d20c295d979309bcaed73).
Use CRLF for guest text files. Build in that directory with
`nasm -f bin vdmboot.asm -o VDMBOOT.COM` and
`i686-w64-mingw32-gcc -Os -s -shared -Wl,--kill-at -o VDMFAT.DLL vdmfat.c`.
Place VDMBOOT.COM in the guest root too. Supply original files separately.
Run `run16 --id=<fresh-id> VDMBOOT.COM <owned-root>`, issue 3, verify
Program Manager About, exit and verify the new receipt. The VDD stages
a sibling .next tree. Inspect it before exchanging scratch directories.
The archive does not automate ownership or crash recovery.

Replace @C@ with the guest drive letter C followed by a colon in the listings.

## Source listings

### vdmboot.asm

```asm
bits 16
org 100h
jmp start
res dw 0
start:
mov si,81h
xor cx,cx
mov cl,[80h]
jcxz .argbad
.skip:
lodsb
dec cx
cmp al,' '
jne .arg
jcxz .argbad
jmp .skip
.arg:
dec si
inc cx
cmp al,47
je guest
cmp cx,126
jbe .valid
.argbad: jmp bad
.valid:
mov di,root
cld
rep movsb
xor bp,bp
xor si,si
mov ax,5307h
int 21h
jc .restricted
mov [dosonly],al
.restricted:
mov ax,5803h
mov bx,1
int 21h
mov ax,5801h
mov bx,40h
int 21h
mov ah,48h
mov bx,400h
int 21h
jc .fail
cmp ax,0c000h
jb .fail
mov [res],ax
jmp .ok
.fail:
mov ax,4c21h
int 21h
.ok:
call getpath
mov si,lib
mov di,init
mov bx,dispatch
clc
db 0c4h,0c4h,58h,0
jc .libfail
mov [handle],ax
call send
cmp word [req+14],0
je .ready
mov ax,[handle]
db 0c4h,0c4h,58h,1
mov ax,4c12h
int 21h
.libfail:
add al,20h
mov ah,4ch
int 21h
.ready:
mov eax,[req+2]
mov [mask],eax
mov ax,3
int 10h
mov ax,[res]
mov es,ax
mov si,100h
mov di,si
mov cx,last-100h
cld
rep movsb
mov si,100h
mov di,si
mov cx,last-100h
repe cmpsb
jne bad
push es
push word go
retf
bad:
mov ax,4c07h
int 21h
guest:
mov ax,3560h
int 21h
mov ax,es
cmp ax,0c000h
jb bad
cmp dword [es:bx-4],'DB38'
jne bad
cmp cx,8
jb .local
cmp byte [si],'/'
jne bad
mov al,[si+1]
or al,20h
cmp al,'z'
jne bad
cmp byte [es:bx-5],0
jne bad
cmp byte [si+2],' '
jne bad
add si,3
sub cx,3
push word [es:handle]
push ds
pop es
mov di,root
cld
rep movsb
mov word [req],3
pop ax
mov si,req
db 0c4h,0c4h,58h,2
cmp word [req+14],0
jne bad
mov si,root
mov es,[2ch]
push dword -1
push dword -1
push dword -1
mov bp,sp
mov al,[root]
sub al,'A'
xor ah,ah
db 0c4h,0c4h,54h,8
jc bad
mov ah,4ch
int 21h
.local:
cmp cx,4
jne .mouse
cmp dword [si],'/end'
jne bad
mov ah,0dh
int 21h
mov ax,3700h
int 60h
jmp bad
.mouse:
cmp cx,6
jne bad
cmp dword [si],'/mou'
jne bad
cmp word [si+4],'se'
jne bad
; Install after the real DOS kernel has initialized its vector table.
push ds
push word 0f000h
pop ds
mov dx,0ed00h
mov ax,2533h
int 21h
pop ds
xor ax,ax
int 33h
cmp ax,0ffffh
jne bad
mov ax,4c00h
int 21h
getpath:
mov es,[2ch]
xor di,di
mov cx,7fffh
xor ax,ax
.next:
repne scasb
jne bad
cmp byte [es:di],0
jne .next
lea si,[di+3]
mov di,lib
mov bx,di
push es
pop ds
push cs
pop es
mov cx,115
.path:
lodsb
stosb
cmp al,'\'
jne .check
mov bx,di
.check:
test al,al
loopnz .path
push cs
pop ds
jnz bad
cmp bx,lib
je bad
mov di,bx
mov si,libname
mov cx,11
rep movsb
ret
libname db 'VDMFAT.DLL',0
lib times 128 db 0
init db 'Begin',0
dispatch db 'Serve',0
handle dw 0
req times 7 dw 0
dw 1
root times 128 db 0
send:
push cs
pop ds
mov si,req
mov ax,[handle]
db 0c4h,0c4h,58h,2
ret
go:
cli
mov ax,cs
mov ss,ax
mov sp,4000h
xor ax,ax
mov es,ax
mov di,500h
mov cx,3ec0h
xor eax,eax
cld
rep stosd
mov ax,1000h
.next:
mov es,ax
xor di,di
push ax
xor eax,eax
mov cx,4000h
rep stosd
pop ax
add ax,1000h
cmp ax,0a000h
jb .next
push cs
pop ds
mov dx,hard
mov bx,dev
db 0c4h,0c4h,50h,32h
mov [dta+2],cs
mov ax,dta
mov dx,pdb
mov cx,err
mov si,wow
db 0c4h,0c4h,50h,1bh
xor ax,ax
mov ds,ax
mov es,ax
mov bx,0
.clear:
cmp bx,1fh*4
je .skip
cmp word [bx+2],0e000h
jae .skip
mov word [bx],empty
mov [bx+2],cs
.skip:
add bx,4
cmp bx,400h
jb .clear
mov word [413h],640
mov byte [475h],1
mov di,400h
mov cx,8
xor ax,ax
rep stosw
mov word [410h],0020h
mov word [450h],0
mov dword [46ch],0
mov byte [470h],0
mov dword [41ah],001e001eh
mov dword [480h],003e001eh
vector_dummy:
%macro vector 2
mov word [%1*4],%2
mov [%1*4+2],cs
%endmacro
vector 11h,equip
vector 8,tick
vector 9,irq9
vector 28h,empty
vector 2ah,empty

vector 13h,disk
vector 18h,abort
vector 19h,abort
vector 60h,finish
vector 12h,mem
vector 1ah,clock
vector 14h,decline
vector 17h,decline
vector 15h,system
vector 10h,video
mov dword [71h*4],0f000ee00h
vector 16h,kbd
mov ax,0f00h
db 0c4h,0c4h,10h
mov bx,7c00h
mov ax,201h
mov cx,1
mov dx,0180h
int 13h
jc abort
mov bx,500h
mov ax,201h
mov cx,19
mov dx,0280h
int 13h
jc abort
mov bx,700h
mov ax,203h
mov cx,51
mov dx,0280h
int 13h
jc abort
xor ax,ax
mov ss,ax
mov sp,7c00h
mov bx,176
mov cx,0f800h
mov dx,80h
lds si,[78h]
sti
jmp 70h:0
clock:
cmp ah,4
jne .time
mov cx,1992h
mov dx,0101h
clc
retf 2
.time:
cmp ah,2
jne .t
mov cx,1200h
xor dx,dx
retf 2
.t:
test ah,ah
jnz decline
push ds
xor ax,ax
mov ds,ax
xchg al,[470h]
mov dx,[46ch]
mov cx,[46eh]
pop ds
clc
retf 2
kbd:
.real:
push ds
push bx
push word 40h
pop ds
mov bx,[1ah]
cmp ah,2
je .flags
test ah,1
jnz .test
.wait:
cli
mov bx,[1ah]
cmp bx,[1ch]
jne .get
sti
hlt
nop
nop
jmp .wait
.get:
mov ax,[bx]
add bx,2
cmp bx,3eh
jb .ok
mov bx,1eh
.ok:
mov [1ah],bx
jmp .ret
.test:
mov ax,[bx]
cmp bx,[1ch]
pop bx
pop ds
sti
retf 2
.flags:
mov al,[17h]
.ret:
pop bx
pop ds
iret
equip:
mov ax,20h
iret
empty:
iret
mem:
mov ax,640
iret
system:
cmp ah,88h
jne decline
db 0c4h,0c4h,52h,5
clc
retf 2
decline:
mov ah,86h
stc
retf 2
tick:
push ax
mov al,20h
out 20h,al
pop ax
push ds
push ax
xor ax,ax
mov ds,ax
inc dword [46ch]
cmp dword [46ch],1800b0h
jb .ok
mov dword [46ch],0
mov byte [470h],1
.ok:
int 1ch
pop ax
pop ds
iret
disk:
cmp dl,80h
jne .miss
cmp ah,8
je .geom
cmp ah,15h
je .size
test ah,ah
jz .ok
cmp ah,2
je .rw
cmp ah,3
jne .err
.rw:
; VDD pointers only translate one address. Let the guest fault, dirty and
; cross pages normally. One aligned page fits inside the resident 16 KiB.
pushad
push ds
push es
pushf
mov word [cs:req],13h
mov [cs:req+2],ax
mov [cs:req+6],cx
mov [cs:req+8],dx
mov word [cs:req+10],0
mov [cs:req+12],cs
mov bp,es
mov ax,cs
shl ax,4
neg ax
and ax,0fffh
add ax,1000h
mov [cs:req+4],ax
movzx dx,byte [cs:req+2]
movzx eax,dx
shl eax,9
movzx ecx,bx
add eax,ecx
mov word [cs:req+14],1
cmp eax,10000h
ja .done
cld
.batch:
mov cx,8
cmp dx,cx
jae .copy
mov cx,dx
.copy:
push cx
shl cx,8
cmp byte [cs:req+3],3
jne .read
mov ds,bp
mov si,bx
push cs
pop es
mov di,[cs:req+4]
rep movsw
call send
jmp .advance
.read:
call send
cmp word [cs:req+14],0
jne .advance
mov es,bp
mov di,bx
mov si,[req+4]
rep movsw
.advance:
pop cx
cmp word [cs:req+14],0
jne .done
add [cs:req+10],cx
sub dx,cx
add bx,1000h
test dx,dx
jnz .batch
.done:
popf
pop es
pop ds
popad
cmp word [cs:req+14],0
jne .err
.ok:
xor ah,ah
retf 2

.miss:
pushad
push ds
mov word [cs:req],33h
mov [cs:req+2],ax
mov [cs:req+4],bx
mov [cs:req+6],cx
mov [cs:req+8],dx
call send
pop ds
popad
.err:
mov ah,4
stc
retf 2
.geom:
mov cx,7f3fh
mov dx,0f01h
jmp .ok
.size:
mov ah,3
mov cx,1
mov dx,63488
clc
retf 2
dosonly db 1
db 'DB38'
finish:
cmp ax,3701h
je install
cmp ax,3700h
jne empty
mov word [cs:req],2
call send
abort:
cli
mov word [cs:req],1
call send
hlt
jmp abort
hard times 128 db 0
dev dd -1
times 32 db 0
dta dw buf,0
pdb dw 0
err times 64 db 0
wow times 32 db 0
dw dummy,0
dummy dd -1
dw 0
buf times 128 db 0
; Restore the NTVDM EGA ROM for all services except text teletype.
; NTIO's old AH=0Eh re-entry caller lives in overwritten conventional RAM.
; Use actual BDA mode so later returns to DOS text still work.
video:
cmp ah,0eh
jne .rom
push ds
push word 0
pop ds
cmp byte [449h],4
pop ds
jb .tty
.rom:
jmp 0c000h:0898h
.tty:
push ds
push es
pusha
push word 0
pop ds
push word 0b800h
pop es
mov dx,[450h]
cmp al,13
je .cr
cmp al,10
je .lf
cmp al,8
je .bs
mov bx,ax
movzx ax,dh
imul di,ax,160
movzx ax,dl
shl ax,1
add di,ax
mov bh,7
mov [es:di],bx
inc dl
cmp dl,80
jb .save
xor dl,dl
.lf:
inc dh
cmp dh,25
jb .save
dec dh
push es
pop ds
mov si,160
xor di,di
mov cx,1920
cld
rep movsw
mov ax,720h
mov cx,80
rep stosw
push word 0
pop ds
jmp .save
.bs:
test dl,dl
jz .save
dec dl
jmp .save
.cr:
xor dl,dl
.save:
mov [450h],dx
movzx ax,dh
imul bx,ax,80
movzx ax,dl
add bx,ax
mov dx,3d4h
mov al,0eh
mov ah,bh
out dx,ax
inc al
mov ah,bl
out dx,ax
popa
pop es
pop ds
.out:
iret
irq9:
push ds
pusha
push word 40h
pop ds
in al,60h
cmp al,2ah
je .shift
cmp al,36h
je .shift
cmp al,0aah
je .up
cmp al,0b6h
je .up
cmp al,3bh
jb .plain
cmp al,53h
ja .end
mov ah,al
xor al,al
jmp .insert
.plain:
cmp al,39h
ja .end
movzx bx,al
mov ah,al
mov al,[cs:keys+bx]
test byte [17h],3
jz .put
mov al,[cs:shiftkeys+bx]
.put:
test al,al
jz .end
.insert:
mov bx,[1ch]
mov [bx],ax
add bx,2
cmp bx,3eh
jb .nowrap
mov bx,1eh
.nowrap:
cmp bx,[1ah]
je .end
mov [1ch],bx
jmp .end
.shift:
or byte [17h],1
jmp .end
.up:
and byte [17h],0fch
.end:
mov al,20h
out 20h,al
popa
pop ds
iret
keys db 0,27,'1234567890-=',8,9,'qwertyuiop[]',13,0,'asdfghjkl;',39,96,0,92,'zxcvbnm,./',0,42,0,32
shiftkeys db 0,27,'!@#$%^&*()_+',8,9,'QWERTYUIOP{}',13,0,'ASDFGHJKL:',34,126,0,124,'ZXCVBNM<>?',0,42,0,32
%include "drives.inc"
last:
%if last-$$ > 0f00h
%error UMB
%endif
```

### drives.inc

```asm
mask dd 0
sda dd 0
cds dd 0
old2f dd 0
install:
cmp word [cs:old2f+2],0
jne .ok
cmp byte [es:bx+21h],26
jb .bad
mov [cs:sda],si
mov [cs:sda+2],ds
les di,[es:bx+16h]
mov [cs:cds],di
mov [cs:cds+2],es

xor ebx,ebx
.loop:
bt [cs:mask],ebx
jnc .skip
mov ax,bx
add al,'A'
mov ah,':'
mov [es:di],ax
mov word [es:di+2],5ch
mov word [es:di+43h],0c000h
mov dword [es:di+45h],-1
mov word [es:di+49h],0ffffh
mov word [es:di+4fh],2
.skip:
inc bx
add di,58h
cmp bx,26
jb .loop
xor ax,ax
mov ds,ax
mov eax,[2fh*4]
mov [cs:old2f],eax
mov word [2fh*4],mux
mov [2fh*4+2],cs
.ok:
clc
retf 2
.bad:
stc
retf 2
mux:
cmp ah,11h
jne chain
test al,al
jnz handler
mov al,0ffh
iret
chain:
jmp far [cs:old2f]
handler:
push bp
mov bp,sp
push ds
push es
push di
push si
push bx
push dx
push cx
cld
lds si,[cs:sda]
mov bx,[si+10h]
mov [cs:pdb],bx
cmp al,1ch
je nextfind
cmp al,0ch
je free
cmp al,21h
je byhandle
cmp al,6
jb path
cmp al,0bh
ja path
byhandle:
cmp word [es:di+7],3737h
jne other
mov bx,cs
cmp [es:di+9],bx
jne other
cmp al,6
je close
cmp al,7
je commit
cmp al,21h
je seek
cmp al,8
je read
cmp al,9
je read
jmp unsupported
path:
add si,9eh
cmp word [si+1],5c3ah
jne other
movzx bx,byte [si]
sub bx,'A'
cmp bx,25
ja other
bt word [cs:mask],bx
jnc other
cmp al,23h
jae .extended
jmp .path
.extended:
cmp al,2eh
jne other
.path:
cmp al,1
je rmdir
cmp al,3
je mkdir
cmp al,0eh
je setattr
cmp al,11h
je rename
cmp al,13h
je delete
cmp al,1bh
je first
cmp al,17h
je create
cmp al,2eh
je extended
cmp al,16h
je open
cmp al,0fh
je attr
cmp al,5
je chdir
unsupported:
mov ax,1
jmp fail
other:
pop cx
pop dx
pop bx
pop si
pop di
pop es
pop ds
pop bp
jmp chain
attr:
mov dx,si
xor ax,ax
db 0c4h,0c4h,50h,01h
jc fail
mov ax,cx
jmp success
chdir:
mov dx,si
xor ax,ax
db 0c4h,0c4h,50h,1
jc .err
test cl,10h
jz .err
movzx di,byte [si]
sub di,'A'
imul di,58h
add di,[cs:cds]
mov es,[cs:cds+2]
mov bx,si
.findend:
cmp byte [bx],0
je .found
inc bx
mov cx,bx
sub cx,si
cmp cx,67
jae .err
jmp .findend
.found:
mov cx,67
.copy:
lodsb
stosb
test al,al
loopnz .copy
jmp success
.err:
mov ax,3
jmp fail
create:
mov word [es:di+2],2
mov cx,[bp+8]
and cx,27h
push bp
test byte [bp+9],1
jnz .new
db 0c4h,0c4h,50h,3
jmp got
.new:
db 0c4h,0c4h,50h,22h
jmp got
extended:
mov bx,[si+2e1h-9eh]
mov dx,si
xor ax,ax
db 0c4h,0c4h,50h,1
jc .missing
mov ax,[si+2ddh-9eh]
and ax,0fh
cmp al,1
je .existing
cmp al,2
jne .exists
mov word [bp-14],3
jmp create
.exists:
mov ax,80
jmp fail
.missing:
cmp ax,2
jne fail
test byte [si+2ddh-9eh],10h
jz fail
mov word [bp-14],2
jmp create
.existing:
mov word [bp-14],1
jmp open2
open:
mov bx,[bp+8]
open2:
and bx,7fh
mov [es:di+2],bx
xor ax,ax
push bp
db 0c4h,0c4h,50h,12h
got:
jc .err
mov [es:di+19h],bp
pop bp
jmp .ok
.err:
pop bp
jmp fail
.ok:
mov [es:di+1bh],ax
mov [es:di+11h],cx
mov [es:di+13h],bx
mov dword [es:di+15h],0
mov al,[si]
sub al,'A'
mov ah,80h
mov [es:di+5],ax
mov word [es:di+7],3737h
mov [es:di+9],cs
mov byte [es:di+4],20h
jmp success
close:
dec word [es:di]
jnz success
push bp
mov ax,[es:di+1bh]
mov bp,[es:di+19h]
mov cx,-1
mov dx,cx
db 0c4h,0c4h,50h,02h
pop bp
jc fail
jmp success
read:
push ax
lds dx,[si+0ch]
mov bx,[es:di+17h]
mov si,[es:di+15h]
mov ax,[es:di+1bh]
push bp
mov bp,[es:di+19h]
push bx
mov bx,sp
cmp word [ss:bx+4],1109h
pop bx
je .write
or bp,bp
db 0c4h,0c4h,50h,16h
jmp .done
.write:
or bp,bp
db 0c4h,0c4h,50h,1eh
.done:
pop bp
pop dx
jc fail
add [es:di+15h],ax
adc word [es:di+17h],0
mov [bp-14],ax
cmp dl,9
jne success
mov eax,[es:di+15h]
cmp eax,[es:di+11h]
jbe success
mov [es:di+11h],eax
success:
and word [bp+6],0fffeh
jmp done
fail:
or word [bp+6],1
done:
pop cx
pop dx
pop bx
pop si
pop di
pop es
pop ds
pop bp
iret



free:
mov al,[es:di]
sub al,'A'
cmp al,25
ja other
movzx bx,al
bt word [cs:mask],bx
jnc other
db 0c4h,0c4h,50h,0eh
jc fail
mov ah,al
mov [bp-12],bx
mov [bp-10],dx
mov [bp-14],cx
mov bx,si
mov al,bl
jmp success
first:
mov dx,si
movzx cx,byte [si+24dh-9eh]
mov di,si
add di,100h
mov bx,[si]
or bl,80h
sub bl,'A'
mov [di],bl
mov [di+12],cl
db 0c4h,0c4h,50h,09h
jc fail
jmp result
nextfind:
lea di,[si+19eh]
movzx bx,byte [di]
and bx,1fh
bt word [cs:mask],bx
jnc other
mov eax,[di+13]
mov [cs:buf],eax
mov eax,[di+17]
mov [cs:buf+4],eax
db 0c4h,0c4h,50h,0bh
jc fail
result:
mov eax,[cs:buf]
mov [di+13],eax
mov eax,[cs:buf+4]
mov [di+17],eax
push ds
pop es
push cs
pop ds
add di,21
mov bx,di
mov cx,11
mov al,' '
rep stosb
mov al,[buf+21]
stosb
xor ax,ax
mov cx,5
rep stosw
mov eax,[buf+22]
stosd
xor ax,ax
stosw
mov eax,[buf+26]
stosd
mov di,bx
mov si,buf+30
cmp byte [si],'.'
jne .name
movsb
cmp byte [si],'.'
jne success
movsb
jmp success
.name:
lodsb
test al,al
jz success
cmp al,'.'
jne .char
lea di,[bx+8]
jmp .name
.char:
stosb
jmp .name

mkdir:
mov dx,si
xor bx,bx
xor si,si
db 0c4h,0c4h,50h,4
jc fail
jmp success
rmdir:
mov dx,si
db 0c4h,0c4h,50h,6
jc fail
jmp success
setattr:
mov dx,si
mov al,1
mov cx,[bp+8]
db 0c4h,0c4h,50h,1
jc fail
jmp success
rename:
push ds
pop es
lea di,[si+80h]
mov ax,[di]
cmp ax,[si]
jne .bad
cmp byte [di+2],5ch
jne .bad
mov dx,si
db 0c4h,0c4h,50h,17h
jc fail
jmp success
.bad:
mov ax,17
jmp fail
delete:
mov dx,si
db 0c4h,0c4h,50h,5
jc fail
jmp success
commit:
push bp
mov ax,[es:di+1bh]
mov bp,[es:di+19h]
db 0c4h,0c4h,50h,27h
pop bp
jc fail
jmp success
seek:
push bp
mov ax,[es:di+1bh]
mov bp,[es:di+19h]
mov bx,2
db 0c4h,0c4h,50h,0
pop bp
jc fail
mov [bp-12],dx
mov [es:di+15h],ax
mov [es:di+17h],dx
jmp success
```

### vdmfat.c

```c
#define _WIN32_WINNT 0x0602
#ifndef OBJ_DONT_REPARSE
#define OBJ_DONT_REPARSE 0x1000
#endif
#include "w9xfat.c"

static HANDLE dir=INVALID_HANDLE_VALUE;
static UCHAR __cdecl single(UCHAR letter){return letter==2?DRIVE_FIXED:DRIVE_UNKNOWN;}
#include "persist.inc"
__declspec(dllexport) void WINAPI Begin(void){
 HMODULE m=GetModuleHandleW(NULL);
 g_map=(MAP)GetProcAddress(m,"MGetVdmPointer");
 g_ds=(GET16)GetProcAddress(m,"getDS");
 g_si=(GET16)GetProcAddress(m,"getSI");
 g_open_relative=(OPENREL)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtOpenFile");
 g_drive_type=single;
 ready=g_map && g_ds && g_si && g_open_relative && initialize_volumes();
}
static BOOL mount(VOLUME *v, const char *arg){
 WCHAR path[128];
 if(!MultiByteToWideChar(CP_OEMCP,0,arg,-1,path,128)||path[1]!=':'||path[2]!='\\')return FALSE;
 dir=CreateFileW(path,FILE_LIST_DIRECTORY,SHARE_ALL,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
 if(dir==INVALID_HANDLE_VALUE)return FALSE;
 BY_HANDLE_FILE_INFORMATION info;
 if(!GetFileInformationByHandle(dir,&info)||(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
 v->node_count=3;
 wcscpy(v->nodes[1].path,L"IO.SYS");
 wcscpy(v->nodes[2].path,L"MSDOS.SYS");
 if(!refresh(v,dir)||!v->nodes[1].live||!v->nodes[2].live||v->nodes[1].first!=2)return FALSE;
 v->nodes[1].attrs|=6;
 v->nodes[2].attrs|=6;
 return TRUE;
}
__declspec(dllexport) void WINAPI Serve(void){
 if(!ready)return;
 REQUEST *r=(REQUEST*)g_map(((DWORD)g_ds()<<16)|g_si(),sizeof(REQUEST),FALSE);
 if(!r)return;
 VOLUME *v=volumes[2];
 r->status=1;
 if(!r->kind){
  char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
  if(arg && memchr(arg,0,128) && dir==INVALID_HANDLE_VALUE && mount(v,arg)){ DWORD mask=GetLogicalDrives() & ~4u; memcpy(&r->ax,&mask,4);r->status=0;}
  return;
 }
 if(r->kind==3 && dir!=INVALID_HANDLE_VALUE){
  char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
  if(!arg||!memchr(arg,0,128)||_strnicmp(arg,"@C@\\",3))return;
  WCHAR rel[128],full[MAX_PATH]; BOOL lossy;
  int count=MultiByteToWideChar(CP_OEMCP,0,arg+3,-1,rel,128);
  if(count<=5||_wcsicmp(rel+count-5,L".EXE"))return;
  for(unsigned n=1;n<v->node_count;n++){
   NODE *f=&v->nodes[n];
   if(!f->live||(f->attrs&16)||_wcsicmp(f->path,rel))continue;
   HANDLE h=open_relative(dir,f->path,GENERIC_READ);
   if(h==INVALID_HANDLE_VALUE)return;
   DWORD len=GetFinalPathNameByHandleW(h,full,MAX_PATH,0);
   CloseHandle(h);
   if(len<7||len>=MAX_PATH||full[5]!=':'||wcschr(full,' '))return;
   int size=WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,full+4,-1,arg,124,NULL,&lossy);
   if(size&&!lossy){arg[size-1]=13;r->status=0;}
   return;
  }
  return;
 }
 if(r->kind==2){
  FILE *log=fopen("result.log","a");
  if(!log)return;
  int ok=save_changes(v,log);
  fprintf(log,"save=%d dirty=%u new=%u\n",ok,dirty,created);
  fclose(log);r->status=!ok;return;
 }
 if(r->kind==1){
  if(dir!=INVALID_HANDLE_VALUE)CloseHandle(dir);
  dir=INVALID_HANDLE_VALUE;
  ((void (WINAPI*)(void))GetProcAddress(GetModuleHandleW(NULL),"VDDTerminateVDM"))();
  return;
 }
 TRANSFER t={0};
 if(dir==INVALID_HANDLE_VALUE||r->kind!=0x13||(r->dx&255)!=128||!bios_request(r,&t))return;
 /* DS is the sector offset in this CHS request. ES:BX names the resident page. */
 if(r->ds>=t.count||t.lba+t.count>PART+TOTAL)return;
 t.lba+=r->ds;
 t.count-=r->ds;
 if(t.count>8)t.count=8;
 for(unsigned i=0;i<t.count;i++){
  unsigned j;
  DWORD off=(t.buffer&65535)+512*i;
  if(off>65536-512)return;
  BYTE *data=g_map((t.buffer&0xffff0000)|off,512,FALSE);
  if(!data)return;
  j=t.lba+i;
  if(t.write){
   if(!changes[j]){changes[j]=malloc(512);if(!changes[j])return;dirty++;}
   memcpy(changes[j],data,512);
  }else if(!fetch(v,j,data))return;
 }
 r->status=0;
}
```

### persist.inc

```c
/* Reconstruct from final chains under a new, empty directory only. */
static BYTE *changes[PART+TOTAL], seen[CLUSTERS];
static WORD links[CLUSTERS];
static unsigned dirty,created;
static BOOL fetch(VOLUME *v,unsigned lba,BYTE *data){
 if(lba>=PART+TOTAL)return FALSE;
 if(changes[lba]){memcpy(data,changes[lba],512);return TRUE;}
 return read_sector(v,dir,lba,data);
}
static WORD u16(const BYTE *p){return p[0]+256*p[1];}
static BOOL dosname(const BYTE *e,WCHAR *w){
 unsigned pos=0;
 for(int i=0;i<11;i++){
  if(e[i]==' ')continue;
  if(!e[i]||!strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-$~!#%&'()@^{}",e[i]))return FALSE;
  if(i==8)w[pos++]=L'.';
  w[pos++]=e[i];
 }
 w[pos]=0;
 return pos>0;
}
static HANDLE make_relative(HANDLE parent,WCHAR *leaf,BOOL isdir){
 OBJECT_ATTRIBUTES oa; IO_STATUS_BLOCK io; UNICODE_STRING name;
 name.Buffer=leaf;name.Length=name.MaximumLength=(USHORT)(wcslen(leaf)*2);
 InitializeObjectAttributes(&oa,&name,OBJ_CASE_INSENSITIVE|OBJ_DONT_REPARSE,parent,NULL);
 HANDLE child;
 typedef NTSTATUS (NTAPI *CREATE)(PHANDLE,ACCESS_MASK,POBJECT_ATTRIBUTES,PIO_STATUS_BLOCK,PLARGE_INTEGER,ULONG,ULONG,ULONG,ULONG,PVOID,ULONG);
 CREATE fn=(CREATE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtCreateFile");
 NTSTATUS status=0xc000007a;
 if(!fn||(status=fn(&child,GENERIC_WRITE|GENERIC_READ|SYNCHRONIZE,&oa,&io,NULL,FILE_ATTRIBUTE_NORMAL,
 SHARE_ALL,FILE_CREATE,(isdir?FILE_DIRECTORY_FILE:FILE_NON_DIRECTORY_FILE)|FILE_SYNCHRONOUS_IO_NONALERT,NULL,0))<0){SetLastError(status);return INVALID_HANDLE_VALUE;}
 return child;
}
static BOOL walk(VOLUME*,HANDLE,WORD,unsigned,unsigned,FILE*);
static BOOL materialize(VOLUME *v,HANDLE parent,BYTE *e,unsigned depth,unsigned id,FILE *log){
 if(!e[0]||e[0]==0xe5||e[0]=='.'||e[11]&8)return TRUE;
 WCHAR leaf[14]; WORD cl=u16(e+26);
 DWORD size=u16(e+28)+((DWORD)u16(e+30)<<16);
 BOOL folder=(e[11]&16)!=0;
 if(!dosname(e,leaf)){fprintf(log,"bad %.11s\n",e);return FALSE;}
 HANDLE h=make_relative(parent,leaf,folder);
 if(h==INVALID_HANDLE_VALUE){
  fprintf(log,"NTSTATUS %08lx ",GetLastError());
  fprintf(log,"skip existing or invalid %ls\n",leaf);
  return FALSE;
 }
 created++;
 fprintf(log,"create %ls size=%lu first=%u\n",leaf,size,cl);
 BOOL ok=TRUE;
 if(folder)ok=walk(v,h,cl,depth+1,NFILES,log);
 else {
  while(size){
   if(cl<2||cl>=CLUSTERS||seen[cl]++){ok=FALSE;break;}
   for(unsigned i=0;i<SPC&&size;i++){
    DWORD part=size<512?size:512,done;
    BYTE data[512];
    if(!fetch(v,PART+DATA+(cl-2)*SPC+i,data)||!WriteFile(h,data,part,&done,NULL)||done!=part){ok=FALSE;break;}
    size-=part;
   }
   if(!ok)break;
   cl=links[cl];
  }
  ok=ok&&(!cl||cl>=0xfff8)&&FlushFileBuffers(h);
 }
 if(ok){
  FILE_BASIC_INFO info={0}; FILETIME ft,utc;
  if(DosDateTimeToFileTime(u16(e+24),u16(e+22),&ft)&&LocalFileTimeToFileTime(&ft,&utc))
    memcpy(&info.LastWriteTime,&utc,sizeof utc);
  info.FileAttributes=(e[11]&0x27)?(e[11]&0x27):FILE_ATTRIBUTE_NORMAL;
  ok=SetFileInformationByHandle(h,FileBasicInfo,&info,sizeof info);
 }
 CloseHandle(h);return ok;
}
static BOOL walk(VOLUME *v,HANDLE parent,WORD cl,unsigned depth,unsigned id,FILE *log){
 if(depth>12)return FALSE;
 do {
  if(depth&&(cl<2||cl>=CLUSTERS||seen[cl]++))return FALSE;
  unsigned start=PART+(depth?DATA+(cl-2)*SPC:ROOT);
  for(unsigned i=0;i<(depth?SPC:DATA-ROOT);i++){
   BYTE data[512];
   if(!fetch(v,start+i,data))return FALSE;
   for(unsigned j=0;j<512;j+=32){
    if(!data[j])return TRUE;
    if(!materialize(v,parent,data+j,depth,id,log))return FALSE;
   }
  }
  if(!depth)return TRUE;
  cl=links[cl];
 }while(cl<0xfff8);
 return TRUE;
}
static BOOL save_changes(VOLUME *v,FILE *log){
 if(!dirty)return TRUE;
 for(unsigned i=0;i<40;i++){
  BYTE a[512],b[512];
  if(!fetch(v,PART+1+i,a)||!fetch(v,PART+41+i,b)||memcmp(a,b,512)){fprintf(log,"fat %u\n",i);return FALSE;}
  for(unsigned k=0;k<256&&256*i+k<CLUSTERS;k++)links[256*i+k]=u16(a+2*k);
 }
 WCHAR stage[MAX_PATH];
 if(!GetFinalPathNameByHandleW(dir,stage,MAX_PATH,0)||wcslen(stage)>MAX_PATH-20)return FALSE;
 if(!wcscat_s(stage,MAX_PATH,L".next") && CreateDirectoryW(stage,NULL)){
  HANDLE out=CreateFileW(stage,FILE_LIST_DIRECTORY,SHARE_ALL,NULL,OPEN_EXISTING,
    FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
  if(out==INVALID_HANDLE_VALUE)return FALSE;
  BY_HANDLE_FILE_INFORMATION st;
  BOOL ok=GetFileInformationByHandle(out,&st)&&!(st.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)
          &&walk(v,out,0,0,0,log);
  CloseHandle(out);
  return ok;
 }
 return FALSE;
}
```

### geometry.diff

```diff
--- a/w9xfat.c
+++ b/w9xfat.c
@@ -11,12 +11,12 @@
 #include <winternl.h>
 #define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
 #define NFILES 8192
-#define CLUSTERS 32236
-#define SPC 32
+#define CLUSTERS 8055
+#define SPC 16
 #define PART 63
-#define ROOT 253
-#define DATA 285
-#define TOTAL 1031773
+#define ROOT 81
+#define DATA 113
+#define TOTAL 128961
 #define CLUSTER_BYTES (SPC * 512u)
 #pragma pack(push, 1)
 typedef struct
@@ -441,7 +441,7 @@
     }
     if (relative < ROOT)
     {
-        DWORD at = (relative - 1) % 126 * 256;
+        DWORD at = (relative - 1) % 40 * 256;
         unsigned k;
         for (k = 0; k < 256; k++)
             if (at + k < CLUSTERS)
@@ -584,8 +584,8 @@
         v->mbr[448] = 1;
         v->mbr[450] = 6;
         v->mbr[451] = 15;
-        v->mbr[452] = 0x7f;
-        v->mbr[453] = 0xff;
+        v->mbr[452] = 63;
+        v->mbr[453] = 127;
         dword(v->mbr + 454, PART);
         dword(v->mbr + 458, TOTAL);
         word(v->mbr + 510, 0xaa55);
@@ -599,7 +599,7 @@
         v->vbr[16] = 2;
         word(v->vbr + 17, 512);
         v->vbr[21] = 0xf8;
-        word(v->vbr + 22, 126);
+        word(v->vbr + 22, 40);
         word(v->vbr + 24, 63);
         word(v->vbr + 26, 16);
         dword(v->vbr + 28, PART);
```

### I31/CONFIG.SYS

```text
SWITCHES=/W
DEVICE=@C@\HIMEM.SYS /MACHINE:1
FILES=40
BUFFERS=10
LASTDRIVE=Z
```

### I31/AUTOEXEC.BAT

```bat
@echo off
vdmboot /mouse
set TEMP=@C@\TEMP
path @C@\;@C@\WINDOWS
ver
prompt $p$g
```

### I31/3.BAT

```bat
@echo off
cd \windows
win /3
if errorlevel 1 goto failed
cd \
echo RETURNED>3DONE.TXT
ver>>3DONE.TXT
vdmboot /end
:failed
echo WIN-FAILED
```
