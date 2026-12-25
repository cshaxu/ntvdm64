# DBT45 - Windows 95 redirector and directory boot

In listings and transcripts substitute the guest drive C: for {boot}
and the redirected test drive O: for {host} before reconstruction.

[Queued proposal](../../proposals/proposal-directory-dos-boot-001.md).
Follow-up to [DBT42](directory-dos-boot-dbt42.md). Only scratch builds.
The current production profile and release packages are unchanged.

## Architecture and evidence

DBT43 explored DOS EXEC. The remaining HOST64.EXE allowlist is a single
test fixture. Do not treat it as general shell-out support. DBT44 replaced
the sibling export with in-place sector reconciliation. The bus owns the
drive table. Each volume has its own root handle, geometry, FAT and live
directory index. Only C is mounted here. The upper DOS redirector registers
O for this experiment. It routes file handles through existing DEM BOPs.
Writes to a mapped volume trigger sync, but incomplete metadata, external
changes and interrupted writes still require tests. No disk image or INI.

For DBT45 use a private copy of the DBT42 Chinese Windows 95 installation
on DOS 7.0. Preserve its disk / COM test conditions. Set WIN.INI run
to {boot}\\PROBE.EXE and use VDMBOOT /mouse before WIN /D:F. In the isolated
desktop an observer ends the job after capture. Timeout is not shutdown.
Keep original DOS, NTVDM and the release INSIGNIA.386 and MLTITASK.386.
Their SHA256 prefixes were 549b932003bee2dc and 05177898d135969e.

- R19, observer 1334499388. No W9XLFN. The DOS test handler below
  advertised BX bit 14, CX 255 and DX 260 for INT 21h AX 71A0 on O.
  CAPS.COM confirmed all three before Windows. Win95 still reported
  DRIVE_REMOTE, length 12 and flags 0. The ninth character, embedded
  space and four-character extension failed with error 2. Ordinary
  8.3 and C worked. See [Microsoft, Article 23, p.487](https://www.bitsavers.org/pdf/microsoft/windows_95/Programmers_Guide_to_Microsoft_Windows_95_1995.pdf#page=506).
- R20, observer 1130346123. Remove that declaration and CAPS. Add
  device={boot}\\W9XLFN.386 between the two original VxDs. The IFSMgr
  preamble preserves long paths before alias conversion. Known file
  operations return to the redirector. Enumeration uses the existing
  nested V86 and VDD route because the old directory record has eleven
  name bytes. Publish extended errors to the current thread as in
  the project's original W9XLFN client. The completion convention was
  observed on Win95 only. Do not import the earlier INSIGNIA prototype.
- The 266-line bridge produced 8709 bytes. Explorer showed all three
  LIST files, including two with spaces. The test reopened ten files
  in succession, ran 24 exact searches and two interleaved cursors.
  Both C and O produced 18 on 12/12 controlled ends. Missing file gave
  2. O still advertised 12. No multi-VM conclusion from two cursors.
- Open items include code pages, rename, drive capability, four transient
  alias slots, sixteen search slots, cancellation and VM ownership.
  Neither guest media nor guest binaries are embedded here.

## Reproduction

Use NASM bin for VDMBOOT and obj for W9XLFN. Link the latter via WLINK
with @w9xlfn.lnk. Build vdmfat.c as a 32-bit MinGW DLL with --kill-at,
probe.c with -march=i386 -Os -nostdlib, entry _start, Windows subsystem
4.0, user32 and kernel32. The test paths are local fixtures. Use a private
root with LIST containing SHORT.TXT, Explorer long example 45.txt and
another long text file.txt and an existing Long Directory Name 45 folder.
Never point this prototype at a live installation. Rebuild all components
together. For R19 use the extra handler at exec43 before the EXEC check.

~~~asm
cmp ax,71a0h
jne .regular
push si
mov si,dx
cmp word [si],'O:'
pop si
jne .regular
cmp cx,4
jb .regular
mov dword [es:di],00544146h
mov bx,4002h
mov cx,255
mov dx,260
xor ax,ax
clc
retf 2
.regular:
~~~

### caps.asm

```asm
bits 16
org 100h
mov ax,71a0h
mov dx,root
mov di,fs
mov cx,32
stc
int 21h
jc fail
test ax,ax
jnz fail
test bx,4000h
jz fail
cmp cx,255
jne fail
cmp dx,260
jne fail
mov dx,path
xor cx,cx
mov ah,3ch
int 21h
jc fail
mov bx,ax
mov dx,msg
mov cx,msgl
mov ah,40h
int 21h
mov ah,3eh
int 21h
mov ax,4c00h
int 21h
fail: mov ax,4c01h
int 21h
root db '{host}\',0
path db '{host}\TMP\N64\DBT45\CAPS.OK',0
msg db 'O: 71A0 BX.14=1 CX=255 DX=260',13,10
msgl equ $-msg
fs times 32 db 0
```

real-mode/REPORT.TXT

~~~text
type=4
{boot}\=255
flags=16390
FAT
{host}\=12
flags=0
FAT
before=0
Ctest=0
nine=2
middle=0
Ctest=0
space=2
eight=0
ext4=2
after=0
nested=2
attr=2
finderr=0
end=18
close=0
found=0
~~~

REPORT.TXT

~~~text
type=4
{boot}\=255
flags=16390
FAT
{host}\=12
flags=0
FAT
before=0
Ctest=0
nine=0
middle=0
Ctest=0
space=0
eight=0
ext4=0
after=0
nested=0
attr=0
finderr=0
end=18
close=0
found=1
mkdir=0
inside=0
delete=0
rmdir=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
repeat=0
pair=1
left=1
right=1
missing=2
exact=24
O_end18=12
O_other=0
C_end18=12
C_other=0
explorer=9462
~~~

## Experiment source listings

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
and eax,1<<14
mov [mask],eax
mov [lfn45+4],eax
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
mov byte [root+127],0
push ds
pop es
mov di,root
cld
rep movsb
mov byte [di],0
mov word [req],3
pop ax
mov si,req
db 0c4h,0c4h,58h,2
cmp word [req+14],0
jne bad
mov ax,1684h
mov bx,7f80h
xor di,di
mov es,di
int 2fh
mov [api43],di
mov [api43+2],es
mov ax,es
or ax,di
jz bad
xor ax,ax
call far [api43]
cmp eax,4e544d56h
jne bad
mov ax,9
call far [api43]
jc bad
mov si,root
mov es,[2ch]
push dword -1
push dword -1
push dword -1
mov bp,sp
mov ax,2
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
cmp byte [es:bx-5],0
jne .noexec
cmp word [es:prev21+2],0
jne .noexec
push es
mov ax,3521h
int 21h
mov dx,es
pop es
mov [es:prev21],bx
mov [es:prev21+2],dx
push ds
push es
pop ds
mov dx,exec43
mov ax,2521h
int 21h
pop ds
.noexec:
mov ah,52h
int 21h
push es
push bx
mov ax,5d06h
int 21h
pop bx
pop es
mov ax,3701h
int 60h
push cs
pop ds
jc bad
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
mov bx,700h
mov ax,204h
mov cx,34
mov dx,0580h
int 13h
jc abort
xor ax,ax
mov ss,ax
mov sp,7bfch
lds si,[78h]
push ds
push si
push ss
push word 78h
mov di,522h
mov cx,11
cld
rep movsb
mov ds,ax
mov word [78h],522h
mov [7ah],ax
mov byte [52bh],15
mov byte [526h],63
mov bp,7c00h
mov dword [bp-4],348
mov di,2
mov dx,80h
sti
jmp 70h:200h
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
cmp ax,last
jae .aligned
add ax,1000h
.aligned:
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
mov cx,0ff3fh
mov dx,0f01h
jmp .ok
.size:
mov ah,3
mov cx,3
mov dx,61440
clc
retf 2
dw lfn45
dosonly db 1
db 'DB38'
finish:
cmp ax,3745h
jne .other
pushad
push ds
mov word [cs:req],6
mov word [cs:req+4],lfn45+1128
call send
pop ds
popad
iret
.other:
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
api43 dd 0
prev21 dd 0
launcher43 db '{boot}\VDMBOOT.COM',0
exec43:
cmp ax,4b00h
je .check
.pass:
jmp far [cs:prev21]
.check:
pushf
pushad
push ds
push es
cld
mov si,dx
mov cx,116
push cs
pop es
mov di,root
.copy:
lodsb
stosb
test al,al
jz .classify
loop .copy
jmp .reject
.classify:
cmp di,root+6
jb .reject
mov eax,[es:di-5]
or eax,20202000h
cmp eax,'.exe'
jne .reject
mov word [cs:req],4
mov word [cs:req+14],1
call send
cmp word [cs:req+14],0
jne .reject
pop es
pop ds
popad
popf
; DOS provides the child PSP and normal AH=4Dh result.
push ds
push es
push bx
push dx
push si
push di
push cx
push bp
mov bp,sp
sub sp,148
cld
mov si,bx
push es
pop ds
push ss
pop es
mov di,sp
mov cx,7
rep movsw
mov bx,sp
lds si,[bx+2]
mov [es:bx+2],di
mov [es:bx+4],ss
inc di
mov eax,' /z '
stosd
push si
push ds
push cs
pop ds
mov si,root
.filename:
lodsb
test al,al
jz .tail
stosb
jmp .filename
.tail:
pop ds
pop si
xor cx,cx
lodsb
mov cl,al
mov ax,di
sub ax,sp
sub ax,15
add ax,cx
cmp ax,126
ja .long
mov [es:bx+14],al
rep movsb
mov al,13
stosb
push cs
pop ds
mov dx,launcher43
mov ax,4b00h
pushf
call far [cs:prev21]
jmp .return
.long:
mov ax,8
stc
.return:
mov sp,bp
pop bp
pop cx
pop di
pop si
pop dx
pop bx
pop es
pop ds
retf 2
.reject:
pop es
pop ds
popad
popf
jmp .pass
lfn45 db 'LF45'
dd 0
%rep 4
dd 0
db '{host}\VDM00.LFN',0
times 3 db 0
times 260 db 0
%endrep
times 332 db 0
last:
%if last-$$ > 1800h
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
push word 0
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
add sp,2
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
call resolve45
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
mov cx,[si+2ddh-9eh]
call resolve45
push cx
mov dx,si
xor ax,ax
db 0c4h,0c4h,50h,1
pop dx
jc .missing
mov ax,dx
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
test dl,10h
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
pop si
test si,si
jz .free
mov dword [cs:si],0
.free:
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
call resolve45
mov dx,si
xor bx,bx
xor si,si
db 0c4h,0c4h,50h,4
jc fail
jmp success
rmdir:
call resolve45
mov dx,si
db 0c4h,0c4h,50h,6
jc fail
jmp success
setattr:
call resolve45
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
call resolve45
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

resolve45:
cmp dword [si+3],'VDM0'
jne .plain
push di
push es
push cs
pop es
mov di,lfn45+8
.try:
cmp dword [es:di],0
je .skip
push di
push si
push cx
add di,4
mov cx,13
repe cmpsb
pop cx
pop si
pop di
je .match
.skip:
add di,280
cmp di,lfn45+8+4*280
jb .try
jmp .restore
.match:
mov [bp-16],di
lea si,[di+20]
push cs
pop ds
.restore:
pop es
pop di
.plain:
ret
```

### vdmfat.c

```c
#define _WIN32_WINNT 0x0602
#ifndef OBJ_DONT_REPARSE
#define OBJ_DONT_REPARSE 0x1000
#endif
#include "fat-layout.inc"
#include "volume.inc"
#include "decode.inc"
#include "writeback.inc"
#include "bus.inc"
#include "services.inc"
enum {BOOT_LETTER=2};
__declspec(dllexport) void WINAPI Begin(void){
 HMODULE m=GetModuleHandleW(NULL);
 g_map=(MAP)GetProcAddress(m,"MGetVdmPointer");
 g_ds=(GET16)GetProcAddress(m,"getDS");
 g_si=(GET16)GetProcAddress(m,"getSI");
 g_open_relative=(OPENREL)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtOpenFile");
 ready=g_map && g_ds && g_si && g_open_relative;
}
__declspec(dllexport) void WINAPI Serve(void){
 if(!ready)return;
 REQUEST*r=(REQUEST*)g_map(((DWORD)g_ds()<<16)|g_si(),sizeof(REQUEST),FALSE);
 if(!r)return;
 r->status=1;
 if(!r->kind){
  char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
  if(arg&&memchr(arg,0,128)&&attach(BOOT_LETTER,arg,TRUE)){
   DWORD mask=GetLogicalDrives();
   for(unsigned i=0;i<26;i++)if(units[i])mask&=~(1u<<i);
   memcpy(&r->ax,&mask,4);r->status=0;
  }
  return;
 }
 if(r->kind==1){
  detach_all();
  ((void (WINAPI*)(void))GetProcAddress(GetModuleHandleW(NULL),"VDDTerminateVDM"))();
  return;
 }
 if(r->kind==2){
  for(unsigned i=0;i<26;i++)if(units[i]&&(!sync44(units[i])||units[i]->unstable||units[i]->count))return;
  r->status=0;return;
 }
 if(r->kind!=0x13){if(units[BOOT_LETTER])services(r,units[BOOT_LETTER]);return;}
 DISK44*disk=by_bios((BYTE)r->dx);TRANSFER t={0};
 if(!disk||!bios_request(r,&t))return;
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
   if(!stage44(disk,j,data))return;
  }else if(!fetch(disk,j,data))return;
 }
 if(t.write){
  int ok=sync44(disk);
  FILE *l=fopen("sync.log","a");if(l){fprintf(l,"%lu %lu %u %u %u %d %d\n",GetTickCount(),t.lba,t.count,disk->count,disk->writes,disk->unstable,ok);fclose(l);}
  if(!ok)return;
 }
 r->status=0;
}
```

### fat-layout.inc

```c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <windows.h>
#include <winternl.h>
#define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
#define NFILES 8192
#define CLUSTERS 16108
#define SPC 16
#define PART 63
#define ROOT 253
#define DATA 285
#define TOTAL 257985
#define CLUSTER_BYTES (SPC * 512u)
typedef NTSTATUS (NTAPI *OPENREL)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
                                 PIO_STATUS_BLOCK, ULONG, ULONG);
static OPENREL g_open_relative;
typedef struct
{
    WCHAR path[MAX_PATH];
    char name[11];
    DWORD size, attrs;
    WORD date, time, first, last;
    unsigned parent, count, allocated;
    BOOL live;
} NODE;
typedef struct
{
    unsigned next_cluster;
    WORD fat[CLUSTERS];
    unsigned owner[CLUSTERS], ordinal[CLUSTERS];
    BYTE mbr[512], vbr[512];
    unsigned letter, bios, node_count;
    NODE nodes[NFILES];
} VOLUME;

/* A refresh owns this index. Slot zero is the root and never a lookup hit. */
typedef struct
{
    WORD slots[2 * NFILES];
    unsigned vacant;
    VOLUME volume;
} SCAN;
static void word(BYTE *p, unsigned v)
{
    p[0] = (BYTE)v;
    p[1] = (BYTE)(v >> 8);
}
static void dword(BYTE *p, DWORD v)
{
    word(p, v);
    word(p + 2, v >> 16);
}
static const BYTE lfnpos[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
static BYTE check83(const BYTE *s){
 BYTE v=0;
 for(int i=0;i<11;i++)v=(BYTE)(((v>>1)|(v<<7))+s[i]);
 return v;
}
static const WCHAR *leafname(const NODE *f){
 const WCHAR *b=wcsrchr(f->path,L'\\');
 return b?b+1:f->path;
}
static unsigned long_slots(const NODE *f){
 const WCHAR *w=leafname(f);unsigned k=0;
 for(unsigned i=0;i<11;i++)if(f->name[i]!=' '){
   if((i==8 && w[k++]!='.')||w[k++]!=(BYTE)f->name[i])return (wcslen(w)+12)/13;
 }
 return w[k]?(wcslen(w)+12)/13:0;
}
static BOOL short_name(const WIN32_FIND_DATAW *f, char out[11])
{
    const WCHAR *wide = f->cAlternateFileName[0] ? f->cAlternateFileName : f->cFileName;
    char name[MAX_PATH];
    const char *dot;
    size_t a, b, i;
    BOOL substituted = FALSE;
    if (!WideCharToMultiByte(936, WC_NO_BEST_FIT_CHARS, wide, -1, name, sizeof(name), NULL,
                             &substituted) ||
        substituted)
        return FALSE;
    dot = strrchr(name, '.');
    a = dot ? (size_t)(dot - name) : strlen(name);
    b = dot ? strlen(dot + 1) : 0;
    if (!a || a > 8 || b > 3)
        return FALSE;
    for (i = 0; name[i]; i++)
    {
        if (IsDBCSLeadByteEx(936, (BYTE)name[i]))
        {
            if (!name[i + 1])
                return FALSE;
            i++; /* A trail byte is not an ASCII letter or separator. */
            continue;
        }
        if (name + i != dot && ((BYTE)name[i] < 32 || strchr(" .\"*+,/:;<=>?[\\]|", name[i])))
            return FALSE;
        if (name[i] >= 'a' && name[i] <= 'z')
            name[i] = name[i] - 'a' + 'A';
    }
    memset(out, ' ', 11);
    memcpy(out, name, a);
    if (b)
        memcpy(out + 8, dot + 1, b);
    if ((BYTE)out[0] == 0xe5)
        out[0] = 0x05; /* FAT escape for a live name beginning with OEM E5. */
    return TRUE;
}
/* Linear probing stays below half load. Use the same case folding as _wcsicmp. */
static WORD *path_slot(SCAN *work, const WCHAR *path)
{
    const WCHAR *p;
    unsigned hash = 2166136261u;
    WORD *slot;
    for (p = path; *p; ++p)
        hash = (hash ^ towlower(*p)) * 16777619u;
    slot = &work->slots[hash % (2 * NFILES)];
    while (*slot && _wcsicmp(work->volume.nodes[*slot].path, path))
        slot = &work->slots[++hash % (2 * NFILES)];
    return slot;
}

static unsigned scan_slot(SCAN *work, const WCHAR *path)
{
    VOLUME *v = &work->volume;
    WORD *slot = path_slot(work, path);
    if (*slot)
        return *slot;
    while (work->vacant < v->node_count && v->nodes[work->vacant].path[0])
        ++work->vacant;
    if (work->vacant == NFILES)
        return 0;
    *slot = (WORD)work->vacant++;
    if (*slot == v->node_count)
        ZeroMemory(&v->nodes[v->node_count++], sizeof(NODE));
    wcscpy_s(v->nodes[*slot].path, MAX_PATH, path);
    return *slot;
}

static unsigned scan_entry(SCAN *work, unsigned parent, const WIN32_FIND_DATAW *f,
                           const char name[11])
{
    VOLUME *v = &work->volume;
    WCHAR path[MAX_PATH];
    FILETIME local;
    unsigned i;
    NODE *node;
    if (f->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        return 0;
    if (swprintf_s(path, MAX_PATH, L"%s%s%s", v->nodes[parent].path,
                   parent ? L"\\" : L"", f->cFileName) < 0)
        return 0;
    if (f->nFileSizeHigh)
    {

        return 0;
    }
    i = scan_slot(work, path);
    if (!i)
        return 0;
    node = &v->nodes[i];
    memcpy(node->name, name, sizeof(node->name));
    node->live = TRUE;
    node->parent = parent;
    node->size = f->nFileSizeLow;
    node->attrs = f->dwFileAttributes;
    node->count = 0;
    v->nodes[parent].count+=1+long_slots(node);
    if (FileTimeToLocalFileTime(&f->ftLastWriteTime, &local))
        FileTimeToDosDateTime(&local, &node->date, &node->time);
    return i;
}

/* Only the ASCII drive root crosses the XP OEM boundary. Never retain a
 * directory handle across dispatches or resolve a guest drive on the host. */
static HANDLE open_relative(HANDLE root, const WCHAR *path, DWORD access)
{
    OBJECT_ATTRIBUTES attrs;
    IO_STATUS_BLOCK io;
    UNICODE_STRING name;
    HANDLE file;
    ULONG kind = access == FILE_LIST_DIRECTORY ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE;
    name.Buffer = (PWSTR)path;
    name.Length = name.MaximumLength = (USHORT)(wcslen(path) * sizeof(WCHAR));
    InitializeObjectAttributes(&attrs, &name, OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE, root, NULL);
    if (g_open_relative(&file, access | SYNCHRONIZE, &attrs, &io,
                        access == GENERIC_WRITE ? FILE_SHARE_READ : SHARE_ALL,
                        kind | FILE_SYNCHRONOUS_IO_NONALERT) < 0)
        return INVALID_HANDLE_VALUE;
    return file;
}

static BOOL scan(SCAN *work, HANDLE root, unsigned parent, unsigned depth);

static BOOL scan_batch(SCAN *work, HANDLE root, unsigned parent, unsigned depth,
                       const FILE_ID_BOTH_DIR_INFO *item)
{
    for (;;)
    {
        WIN32_FIND_DATAW f = {0};
        char name[11];
        unsigned i;
        if (item->FileNameLength >= sizeof(f.cFileName) ||
            (BYTE)item->ShortNameLength > sizeof(item->ShortName))
            return FALSE;
        memcpy(f.cFileName, item->FileName, item->FileNameLength);
        memcpy(f.cAlternateFileName, item->ShortName, (BYTE)item->ShortNameLength);
        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..") && !(item->FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))
        {
            if(!short_name(&f,name)){
                if(!*f.cFileName||wcslen(f.cFileName)>255)return FALSE;
                memset(name,0,11);
            }
            f.dwFileAttributes = item->FileAttributes;
            f.nFileSizeHigh = item->EndOfFile.HighPart;
            f.nFileSizeLow = item->EndOfFile.LowPart;
            memcpy(&f.ftLastWriteTime, &item->LastWriteTime, sizeof(FILETIME));
            i = scan_entry(work, parent, &f, name);
            if (!i || ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                       !scan(work, root, i, depth + 1)))
                return FALSE;
        }
        if (!item->NextEntryOffset)
            return TRUE;
        item = (const FILE_ID_BOTH_DIR_INFO *)((const BYTE *)item + item->NextEntryOffset);
    }
}

static BOOL scan(SCAN *work, HANDLE root, unsigned parent, unsigned depth)
{
    const DWORD bytes = 16384;
    HANDLE dir = root;
    FILE_ID_BOTH_DIR_INFO *batch;
    BOOL ok = FALSE;
    if (depth > 24)
        return FALSE;
    if (parent)
        dir = open_relative(root, work->volume.nodes[parent].path, FILE_LIST_DIRECTORY);
    if (dir == INVALID_HANDLE_VALUE)
        return FALSE;
    batch = HeapAlloc(GetProcessHeap(), 0, bytes);
    if (batch)
    {
        while (GetFileInformationByHandleEx(dir, FileIdBothDirectoryInfo, batch, bytes))
            if (!scan_batch(work, root, parent, depth, batch))
                goto done;
        ok = GetLastError() == ERROR_NO_MORE_FILES;
    done:
        HeapFree(GetProcessHeap(), 0, batch);
    }
    if (parent)
        CloseHandle(dir);
    return ok;
}
/* Keep surviving cluster identities, release tails before allocating growth.
 * No FAT metadata writes are admitted here: this is a projection of real files. */
static BOOL resize_chains(VOLUME *v)
{
    unsigned i, cluster, previous, next, count, need;
    DWORD bytes;
    for (i = 1; i < v->node_count; i++)
    {
        NODE *node = &v->nodes[i];
        bytes = (node->attrs & FILE_ATTRIBUTE_DIRECTORY) ? (node->count + 2) * 32 : node->size;
        need = node->live ? bytes / CLUSTER_BYTES + (bytes % CLUSTER_BYTES != 0) : 0;
        if (need > CLUSTERS - 2)
            return FALSE;
        previous = 0;
        cluster = node->first;
        count = 0;
        while (cluster && cluster != 0xffff)
        {
            next = v->fat[cluster];
            if (count < need)
                previous = cluster;
            else
            {
                v->fat[cluster] = 0;
                v->owner[cluster] = 0;
                v->ordinal[cluster] = 0;
            }
            cluster = next;
            count++;
        }
        if (previous)
            v->fat[previous] = 0xffff;
        else
            node->first = 0;
        node->last = (WORD)previous;
        if (node->allocated > need)
            node->allocated = need;
        if (!node->live)
            ZeroMemory(node, sizeof(*node));
    }
    v->next_cluster = 2;
    for (i = 1; i < v->node_count; i++)
        if (v->nodes[i].live)
        {
            NODE *node = &v->nodes[i];
            bytes = (node->attrs & FILE_ATTRIBUTE_DIRECTORY) ? (node->count + 2) * 32 : node->size;
            need = bytes / CLUSTER_BYTES + (bytes % CLUSTER_BYTES != 0);
            while (node->allocated < need)
            {
                while (v->next_cluster < CLUSTERS && v->fat[v->next_cluster])
                    v->next_cluster++;
                if (v->next_cluster == CLUSTERS)
                    return FALSE;
                cluster = v->next_cluster++;
                v->owner[cluster] = i;
                v->ordinal[cluster] = node->allocated++;
                v->fat[cluster] = 0xffff;
                if (node->last)
                    v->fat[node->last] = (WORD)cluster;
                else
                    node->first = (WORD)cluster;
                node->last = (WORD)cluster;
            }
        }
    return TRUE;
}

static BOOL refresh(VOLUME *v, HANDLE root)
{
    SCAN *work = HeapAlloc(GetProcessHeap(), 0, sizeof(*work));
    VOLUME *candidate;
    unsigned i;
    BOOL ok;
    if (!work)
        return FALSE;
    candidate = &work->volume;
    ZeroMemory(work->slots, sizeof(work->slots));
    work->vacant = 1;
    candidate->node_count = v->node_count;
    memcpy(candidate->nodes, v->nodes, v->node_count * sizeof(NODE));
    for (i = 0; i < candidate->node_count; i++)
    {
        if (i && candidate->nodes[i].path[0])
            *path_slot(work, candidate->nodes[i].path) = (WORD)i;
        candidate->nodes[i].live = FALSE;
        candidate->nodes[i].count = 0;
    }
    candidate->nodes[0].live = TRUE;
    ok = scan(work, root, 0, 0) && candidate->nodes[0].count <= 512;
    for(unsigned a=1;ok && a<candidate->node_count;a++){
        NODE *f=&candidate->nodes[a];
        if(!f->live || f->name[0])continue;
        const WCHAR *w=leafname(f),*dot=wcsrchr(w,L'.');
        memset(f->name,' ',11);
        for(unsigned j=0;j<3 && dot && dot[1+j];j++){
            WCHAR ch=towupper(dot[j+1]);
            f->name[j+8]=ch<128&&isalnum(ch)?(char)ch:'_';
        }
        for(unsigned k=1;;k++){
            char alias[10];sprintf(alias,"V~%06u",k);
            memcpy(f->name,alias,8);
            unsigned b;
            for(b=1;b<candidate->node_count;b++){
                NODE *o=&candidate->nodes[b];
                if(b!=a && o->live && f->parent==o->parent && !memcmp(o->name,f->name,11))break;
            }
            if(b==candidate->node_count)break;
        }
    }
    /* An identical enumeration preserves all chains. File data is read live. */
    if (ok && (candidate->node_count != v->node_count ||
               memcmp(candidate->nodes, v->nodes, v->node_count * sizeof(NODE))))
    {
        memcpy(candidate, v, offsetof(VOLUME, node_count));
        ok = resize_chains(candidate);
        if (ok)
            memcpy(v, candidate, offsetof(VOLUME, nodes) + candidate->node_count * sizeof(NODE));
    }
    HeapFree(GetProcessHeap(), 0, work);
    return ok;
}
static void entry(VOLUME *v, BYTE *p, unsigned n)
{
    NODE *f = &v->nodes[n];
    memcpy(p, f->name, 11);
    p[11] = (BYTE)(f->attrs & 0x37);
    word(p + 22, f->time);
    word(p + 24, f->date);
    word(p + 26, f->first);
    dword(p + 28, (f->attrs & FILE_ATTRIBUTE_DIRECTORY) ? 0 : f->size);
}
static BOOL directory(VOLUME *v, unsigned parent, DWORD offset, BYTE *b)
{
    unsigned i, index = 0;
    BYTE e[32];
    memset(b, 0, 512);
    if (parent)
    {
        memset(e, 0, 32);
        memset(e, ' ', 11);
        e[0] = '.';
        e[11] = 0x10;
        word(e + 26, v->nodes[parent].first);
        if (offset == 0)
            memcpy(b, e, 32);
        e[1] = '.';
        word(e + 26, v->nodes[v->nodes[parent].parent].first);
        if (offset == 0)
            memcpy(b + 32, e, 32);
        index = 2;
    }
    for (i = 1; i < v->node_count; i++)
        if (v->nodes[i].live && v->nodes[i].parent == parent)
        {
            NODE *file=&v->nodes[i];
            unsigned last=long_slots(file);
            for(unsigned k=last;k;k--,index++){
                if(index*32<offset||index*32>=offset+512)continue;
                const WCHAR *w=leafname(file);
                unsigned len=wcslen(w);
                BYTE *p=b+index*32-offset;
                p[0]=k|(k==last?64:0);p[11]=15;p[13]=check83((BYTE*)file->name);
                for(unsigned a=0;a<13;a++){
                    unsigned j=(k-1)*13+a;
                    word(p+lfnpos[a],j<=len?w[j]:0xffff);
                }
            }
            if (index * 32 >= offset && index * 32 < offset + 512)
            {
                memset(e, 0, 32);
                entry(v, e, i);
                memcpy(b + index * 32 - offset, e, 32);
            }
            index++;
        }
    return TRUE;
}
static BOOL read_sector(VOLUME *v, HANDLE root, DWORD lba, BYTE *b)
{
    DWORD relative, cluster, off, got;
    HANDLE f;
    unsigned n;
    memset(b, 0, 512);
    if (lba == 0)
    {
        memcpy(b, v->mbr, 512);
        return TRUE;
    }
    if (lba < PART || lba >= PART + TOTAL)
        return FALSE;
    relative = lba - PART;
    if (!relative)
    {
        memcpy(b, v->vbr, 512);
        return TRUE;
    }
    if (relative < ROOT)
    {
        DWORD at = (relative - 1) % 126 * 256;
        unsigned k;
        for (k = 0; k < 256; k++)
            if (at + k < CLUSTERS)
                word(b + k * 2, v->fat[at + k]);
        return TRUE;
    }
    if (relative < DATA)
        return directory(v, 0, (relative - ROOT) * 512, b);
    cluster = (relative - DATA) / SPC + 2;
    off = (relative - DATA) % SPC * 512;
    if (cluster >= CLUSTERS)
        return TRUE;
    n = v->owner[cluster];
    if (!n || !v->nodes[n].live)
        return TRUE;
    off += v->ordinal[cluster] * CLUSTER_BYTES;
    if (v->nodes[n].attrs & FILE_ATTRIBUTE_DIRECTORY)
        return directory(v, n, off, b);
    if (off >= v->nodes[n].size)
        return TRUE;
    f = open_relative(root, v->nodes[n].path, GENERIC_READ);
    if (f == INVALID_HANDLE_VALUE)
        return FALSE;
    if (SetFilePointer(f, (LONG)off, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
        !ReadFile(f, b, 512, &got, NULL))
    {
        CloseHandle(f);
        return FALSE;
    }
    CloseHandle(f);
    return TRUE;
}

static void format_volume(VOLUME*v,unsigned letter,unsigned bios){
        v->letter = letter;
        v->bios = bios;
        v->node_count = 1;
        v->next_cluster = 2;
        v->fat[0] = 0xfff8;
        v->fat[1] = 0xffff;
        v->mbr[446] = 0x80;
        v->mbr[447] = 1;
        v->mbr[448] = 1;
        v->mbr[450] = 6;
        v->mbr[451] = 15;
        v->mbr[452] = 63;
        v->mbr[453] = 255;
        dword(v->mbr + 454, PART);
        dword(v->mbr + 458, TOTAL);
        word(v->mbr + 510, 0xaa55);
        v->vbr[0] = 0xeb;
        v->vbr[1] = 0x3c;
        v->vbr[2] = 0x90;
        memcpy(v->vbr + 3, "FATCMP95", 8);
        word(v->vbr + 11, 512);
        v->vbr[13] = SPC;
        word(v->vbr + 14, 1);
        v->vbr[16] = 2;
        word(v->vbr + 17, 512);
        v->vbr[21] = 0xf8;
        word(v->vbr + 22, 126);
        word(v->vbr + 24, 63);
        word(v->vbr + 26, 16);
        dword(v->vbr + 28, PART);
        dword(v->vbr + 32, TOTAL);
        v->vbr[36] = (BYTE)v->bios;
        v->vbr[38] = 0x29;
        dword(v->vbr + 39, 0x13a10000 + v->letter);
        memcpy(v->vbr + 43, "FATCMP95   ", 11);
        memcpy(v->vbr + 54, "FAT16   ", 8);
        word(v->vbr + 510, 0xaa55);
}
```

### volume.inc

```c
typedef struct {
 WCHAR path[MAX_PATH];
 DWORD size;
 WORD first;
 BOOL folder;
} LEAF;
typedef struct {
 unsigned count;
 LEAF files[NFILES];
 unsigned owner[CLUSTERS], ordinal[CLUSTERS];
} INDEX44;
typedef struct {
 VOLUME *base;
 HANDLE root;
 BYTE *pages[PART+TOTAL];
 unsigned pending[PART+TOTAL],count;
 WORD links[CLUSTERS];
 INDEX44 maps[2], *live,*next;
 BOOL unstable;
 unsigned writes;
} DISK44;
static unsigned cluster44(unsigned lba){return lba<PART+DATA?0:(lba-PART-DATA)/SPC+2;}
static BOOL fetch(DISK44*d,unsigned j,BYTE*b){
 if(j>=PART+TOTAL)return FALSE;
 if(d->pages[j]){memcpy(b,d->pages[j],512);return TRUE;}
 unsigned cl=cluster44(j);
 if(cl>=CLUSTERS)return FALSE;
 if(!cl||!d->live)return read_sector(d->base,d->root,j,b);
 unsigned n=d->live->owner[cl];
 if(!n){memset(b,0,512);return TRUE;}
 LEAF*f=d->live->files+n;
 if(f->folder)return read_sector(d->base,d->root,j,b);
 unsigned off=(d->live->ordinal[cl]*SPC+(j-PART-DATA)%SPC)*512;
 memset(b,0,512);if(off>=f->size)return TRUE;
 HANDLE h=open_relative(d->root,f->path,GENERIC_READ);DWORD got;
 if(h==INVALID_HANDLE_VALUE)return FALSE;
 BOOL ok=SetFilePointer(h,off,0,FILE_BEGIN)==off&&ReadFile(h,b,min(512,f->size-off),&got,0);
 CloseHandle(h);return ok;
}
static BOOL stage44(DISK44*d,unsigned j,BYTE*b){
 if(!d->pages[j]){
  if(!(d->pages[j]=malloc(512)))return FALSE;
  if(j>=PART+DATA)d->pending[d->count++]=j;
 }
 memcpy(d->pages[j],b,512);
 unsigned cl=cluster44(j);
 if(cl>=CLUSTERS)return FALSE;
 unsigned n=d->live->owner[cl];
 if(!cl||!n||d->live->files[n].folder)d->unstable=TRUE;
 return TRUE;
}
```

### decode.inc

```c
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
static BOOL walk(DISK44*,unsigned,unsigned);
static BOOL enter44(DISK44*d,unsigned parent,unsigned depth,BYTE*e,WCHAR*longname){
 if(!e[0]||e[0]==0xe5||e[0]=='.'||e[11]&8)return TRUE;
 INDEX44*m=d->next;
 if(m->count>=NFILES)return FALSE;
 unsigned id=m->count++;
 LEAF*f=m->files+id;
 WCHAR shortbuf[14],*leaf=longname?longname:shortbuf;
 if(!longname&&!dosname(e,leaf))return FALSE;
 if(!wcscmp(leaf,L".")||!wcscmp(leaf,L".."))return FALSE;
 if(swprintf_s(f->path,MAX_PATH,L"%ls%ls%ls",m->files[parent].path,parent?L"\\":L"",leaf)<0)return FALSE;
 f->folder=!!(e[11]&16);
 f->size=u16(e+28)+((DWORD)u16(e+30)<<16);
 WORD cl=f->first=u16(e+26);
 unsigned blocks=0;
 while(cl&&cl<0xfff8){
  if(cl<2||cl>=CLUSTERS||m->owner[cl])return FALSE;
  m->owner[cl]=id;m->ordinal[cl]=blocks++;cl=d->links[cl];
  if(!cl)return FALSE;
 }
 if(f->folder)return blocks&&walk(d,id,depth+1);
 return f->size<=blocks*CLUSTER_BYTES;
}
static BOOL walk(DISK44*d,unsigned id,unsigned depth){
 WORD cl=d->next->files[id].first;
 if(depth>32)return FALSE;
 WCHAR w[261]={0};int expect=-1;BYTE check=0;
 do {

  unsigned start=PART+(depth?DATA+(cl-2)*SPC:ROOT);
  for(unsigned i=0;i<(depth?SPC:DATA-ROOT);i++){
   BYTE data[512];
   if(!fetch(d,start+i,data))return FALSE;
   for(unsigned j=0;j<512;j+=32){
    if(!data[j])return TRUE;
    BYTE *p=data+j;
    if(*p==0xe5){expect=-1;continue;}
    if(p[11]==15){
      unsigned n=*p&31;
      if(!n||n>20||(*p&0xa0)||p[12]||u16(p+26))return FALSE;
      if(*p&64){expect=n;check=p[13];w[13*n]=0;}
      if(n!=expect||check!=p[13])return FALSE;
      for(int a=0;a<13;a++)w[(n-1)*13+a]=u16(p+lfnpos[a]);
      --expect;continue;
    }
    if(expect>=0){
      size_t len=wcslen(w);
      if(expect||check!=check83(p)||!len||len>255||w[len-1]=='.'||w[len-1]==' ')return FALSE;
      for(unsigned k=0;k<len;k++)if(w[k]<32||w[k]==0xffff||wcschr(L"\\/:*?\"<>|",w[k]))return FALSE;
    }
    if(!enter44(d,id,depth,p,expect==0?w:NULL))return FALSE;
    expect=-1;
   }
  }
  if(!depth)return TRUE;
  cl=d->links[cl];
 }while(cl<0xfff8);
 return TRUE;
}
```

### writeback.inc

```c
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
static LEAF *prior44(INDEX44*m,LEAF*f,unsigned i){
 if(i<m->count&&!wcscmp(m->files[i].path,f->path))return m->files+i;
 for(unsigned k=1;k<m->count;k++)if(!wcsicmp(m->files[k].path,f->path))return m->files+k;
 return NULL;
}
static void diag(LEAF*f,const char*op){
 DWORD e=GetLastError();FILE*l=fopen("ops.log","a");
 if(l){char s[1100];WideCharToMultiByte(CP_UTF8,0,f->path,-1,s,sizeof s,NULL,NULL);fprintf(l,"%s %lu %u %lu %s\n",op,e,f->first,f->size,s);fclose(l);}
}
static BOOL retire44(DISK44*d,LEAF*old,LEAF*newname){
 HANDLE h=open_relative(d->root,old->path,DELETE);
 if(h==INVALID_HANDLE_VALUE){diag(old,"retire-open");return FALSE;}
 BOOL ok;
 if(newname){
  BYTE storage[sizeof(FILE_RENAME_INFO)+MAX_PATH*sizeof(WCHAR)]={0};
  FILE_RENAME_INFO*r=(void*)storage;r->RootDirectory=d->root;
  r->FileNameLength=wcslen(newname->path)*sizeof(WCHAR);wcscpy(r->FileName,newname->path);
  typedef NTSTATUS (NTAPI *SETINFO)(HANDLE,PIO_STATUS_BLOCK,void*,ULONG,FILE_INFORMATION_CLASS);
  SETINFO set=(SETINFO)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtSetInformationFile");
  IO_STATUS_BLOCK io;diag(newname,"target");
  NTSTATUS code=set(h,&io,r,sizeof storage,FileRenameInformation);ok=code>=0;
  if(!ok) SetLastError(code);
 }else{
  FILE_DISPOSITION_INFO info={TRUE};
  ok=SetFileInformationByHandle(h,FileDispositionInfo,&info,sizeof info);
 }
 CloseHandle(h);diag(old,ok?(newname?"rename":"unlink"):"retire-error");return ok;
}
static BOOL project44(DISK44*d){
 INDEX44*m=d->next;
 m->count=1;memset(m->owner,0,sizeof m->owner);
 for(unsigned i=0;i<(CLUSTERS+255)/256;i++){
  BYTE a[512],b[512];
  if(!fetch(d,PART+1+i,a)||!fetch(d,PART+127+i,b)||memcmp(a,b,512))return TRUE;
  for(unsigned k=0;k<256&&256*i+k<CLUSTERS;k++)d->links[256*i+k]=u16(a+2*k);
 }
 if(!walk(d,0,0))return TRUE;
 for(unsigned i=1;i<d->live->count;i++){
  LEAF*old=d->live->files+i;
  if(old->folder||prior44(m,old,i))continue;
  unsigned n=old->first?m->owner[old->first]:0;
  LEAF*newname=n?m->files+n:NULL;
  if(!newname&&old->first&&d->links[old->first])return TRUE;
  if(newname&&(newname->folder||newname->first!=old->first||prior44(d->live,newname,n)))newname=NULL;
  if(!retire44(d,old,newname))return FALSE;
  if(newname)wcscpy(old->path,newname->path);
 }
 for(unsigned i=1;i<m->count;i++){
  LEAF*f=m->files+i,*old=prior44(d->live,f,i);
  if(old&&old->folder==f->folder&&old->size==f->size)continue;
  diag(f,old?"resize":"new");HANDLE h=old?open_relative(d->root,f->path,GENERIC_WRITE):make_relative(d->root,f->path,f->folder);
  if(h==INVALID_HANDLE_VALUE){diag(f,"fail");return FALSE;}
  BOOL ok=f->folder||(SetFilePointer(h,f->size,0,FILE_BEGIN)==f->size&&SetEndOfFile(h));
  CloseHandle(h);if(!ok)return FALSE;
 }
 d->next=d->live;d->live=m;d->unstable=FALSE;
 return TRUE;
}
static BOOL sync44(DISK44*d){
 if(d->unstable&&!project44(d))return FALSE;
 if(d->unstable)return TRUE;
 for(unsigned i=0;i<d->count;){
  unsigned j=d->pending[i],cl=cluster44(j),n=d->live->owner[cl];
  LEAF*f=d->live->files+n;
  if(!n){i++;continue;}
  if(!f->folder){
   DWORD off=(d->live->ordinal[cl]*SPC+(j-PART-DATA)%SPC)*512;
   if(off>=f->size){i++;continue;}
   HANDLE h=open_relative(d->root,f->path,GENERIC_WRITE);
   if(h==INVALID_HANDLE_VALUE){diag(f,"datafail");return FALSE;}
   DWORD len=min(512,f->size-off),done;
   BOOL ok=SetFilePointer(h,off,NULL,FILE_BEGIN)==off&&WriteFile(h,d->pages[j],len,&done,NULL)&&done==len;
   CloseHandle(h);if(!ok)return FALSE;
   free(d->pages[j]);d->pages[j]=NULL;d->writes++;
  }
  d->pending[i]=d->pending[--d->count];
 }
 return TRUE;
}
static BOOL connect44(DISK44*d,VOLUME*v,HANDLE h){
 d->root=h;d->base=v;d->next=d->maps+1;d->live=d->maps;
 INDEX44*m=d->live;m->count=v->node_count;
 for(unsigned i=1;i<m->count;i++){
  LEAF*f=m->files+i;NODE*a=v->nodes+i;
  wcscpy(f->path,a->path);f->folder=!!(a->attrs&16);f->size=a->size;f->first=a->first;
 }
 memcpy(m->owner,v->owner,sizeof m->owner);memcpy(m->ordinal,v->ordinal,sizeof m->ordinal);
 return TRUE;
}
```

### bus.inc

```c
#pragma pack(push, 1)
typedef struct
{
    WORD kind, ax, bx, cx, dx, ds, es, status;
} REQUEST;
#pragma pack(pop)
typedef WORD(WINAPI *GET16)(void);
typedef BYTE *(__cdecl *MAP)(ULONG, ULONG, BYTE);
static GET16 g_ds,g_si;
static MAP g_map;
static BOOL ready;

static DISK44* units[26];
static unsigned attached;
static DISK44*attach(unsigned letter,const char*arg,BOOL boot){
 if(letter>=26||units[letter])return NULL;
 WCHAR path[128];
 if(!MultiByteToWideChar(CP_OEMCP,0,arg,-1,path,128)||path[1]!=':'||path[2]!='\\')return NULL;
 HANDLE h=CreateFileW(path,FILE_LIST_DIRECTORY,SHARE_ALL,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
 if(h==INVALID_HANDLE_VALUE)return NULL;
 BY_HANDLE_FILE_INFORMATION info;
 DISK44*d=calloc(1,sizeof *d);VOLUME*v=calloc(1,sizeof *v);
 if(!d||!v||!GetFileInformationByHandle(h,&info)||(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))goto fail;
 format_volume(v,letter,0x80+attached);
 if(boot){
  v->node_count=3;wcscpy(v->nodes[1].path,L"IO.SYS");wcscpy(v->nodes[2].path,L"MSDOS.SYS");
 }
 if(!refresh(v,h))goto fail;
 if(boot){
  if(!v->nodes[1].live||!v->nodes[2].live||v->nodes[1].first!=2)goto fail;
  v->nodes[1].attrs|=6;v->nodes[2].attrs|=6;
 }
 connect44(d,v,h);units[letter]=d;attached++;return d;
fail:
 free(v);free(d);CloseHandle(h);return NULL;
}
static void detach_all(void){
 for(unsigned i=0;i<26;i++)if(units[i]){
  DISK44*d=units[i];units[i]=NULL;
  for(unsigned j=0;j<PART+TOTAL;j++)if(d->pages[j])free(d->pages[j]);
  CloseHandle(d->root);free(d->base);free(d);
 }
 attached=0;
}
static DISK44*by_bios(BYTE n){
 for(unsigned i=0;i<26;i++)if(units[i]&&units[i]->base->bios==n)return units[i];
 return NULL;
}
typedef struct
{
    DWORD lba, count, buffer;
    BOOL write;
} TRANSFER;

static BOOL bios_request(REQUEST *r, TRANSFER *t)
{
    unsigned op = r->ax >> 8, head = r->dx >> 8, sector = r->cx & 63;
    if (op == 8)
    {
        r->cx = 0xff7f;
        r->dx = (WORD)(0x0f00 | attached);
    }
    else if (op == 2 || op == 3)
    {
        if (head >= 16 || !sector)
            return FALSE;
        t->count = r->ax & 255;
        t->write = op == 3;
        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 16 + head) * 63 + sector - 1;
        t->buffer = ((DWORD)r->es << 16) | r->bx;
        return TRUE;
    }
    else if (op != 0 && op != 0x0d)
        return FALSE;
    r->status = 0;
    return FALSE;
}
```

### services.inc

```c
static void services(REQUEST*r,DISK44*d){
 HANDLE dir=d->root;VOLUME*v=d->base;
 if(r->kind==6){
  static HANDLE searches[16];
  WORD *w=(WORD*)g_map(((DWORD)g_ds()<<16)|r->bx,332,FALSE); if(!w)return;
  char *path=(char*)(w+6);unsigned slot=w[3]-0xdd00;
  WIN32_FIND_DATAA f={0};DWORD err=0;w[5]=0;
  if(w[2]==0x714e){
   if(!memchr(path,0,260)||path[1]!=':'||path[2]!='\\'||strchr(path+2,':')||strstr(path,"..")){w[4]=3;return;}
   FILE *trace=fopen("ift.log","a");if(trace){fprintf(trace,"find %.260s\n",path);fclose(trace);}
   unsigned index=(path[0]&0xDF)-'A';
   if(index>=26||units[index]||!(GetLogicalDrives()&(1u<<index))){w[4]=15;return;}
   for(slot=0;slot<16&&searches[slot];slot++);
   if(slot==16){w[4]=4;return;}
   HANDLE h=FindFirstFileA(path,&f);
   if(h==INVALID_HANDLE_VALUE)err=GetLastError();
   else{searches[slot]=h;w[5]=0xdd00+slot;}
  }else if(slot>=16||!searches[slot])err=6;
  else if(w[2]==0x71a1){FindClose(searches[slot]);searches[slot]=0;}
  else if(w[2]!=0x714f)err=1;
  else if(!FindNextFileA(searches[slot],&f))err=GetLastError();
  FILE *l=fopen("ift.log","a");if(l){fprintf(l,"%04x %d %u %.60s\n",w[2],slot,(unsigned)err,"");fclose(l);}
  if(!err)memcpy(path,&f,318);
  w[4]=err;return;
 }
 if((r->kind==3||r->kind==4) && dir!=INVALID_HANDLE_VALUE){
  char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
  if(!arg||!memchr(arg,0,128))return;
  FILE *trace=fopen("exec.log","a");if(trace){fprintf(trace,"%u %.48s\n",r->kind,arg);fclose(trace);}
  if(_strnicmp(arg,"{boot}\\",3))return;
  char *tail=strpbrk(arg," \t");char rest[128]={0};
  if(tail){strcpy(rest,tail);*tail=0;}
  if(_stricmp(arg+3,"HOST64.EXE"))return;
  WCHAR rel[128],full[MAX_PATH]; BOOL lossy;
  int count=MultiByteToWideChar(CP_OEMCP,0,arg+3,-1,rel,128);
  if(count<=5||_wcsicmp(rel+count-5,L".EXE"))return;
  for(unsigned n=1;n<v->node_count;n++){
   NODE *f=&v->nodes[n];
   if(!f->live||(f->attrs&16)||_wcsicmp(f->path,rel))continue;
   HANDLE h=open_relative(dir,f->path,GENERIC_READ);
   if(h==INVALID_HANDLE_VALUE)return;
   BYTE hdr[64];DWORD read;LARGE_INTEGER pos;
   BOOL pe=ReadFile(h,hdr,sizeof(hdr),&read,NULL)&&read==64&&hdr[0]=='M'&&hdr[1]=='Z';
   if(pe){
     pos.QuadPart=*(DWORD*)(hdr+60);
     pe=SetFilePointerEx(h,pos,NULL,FILE_BEGIN)&&ReadFile(h,hdr,sizeof(hdr),&read,NULL)&&read==64&&
        !memcmp(hdr,"PE\0\0\x64\x86",6)&&*(WORD*)(hdr+24)==0x20b&&!(hdr[23]&0x20);
   }
   if(!pe){CloseHandle(h);return;}
   if(r->kind==4){CloseHandle(h);r->status=0;return;}
   DWORD len=GetFinalPathNameByHandleW(h,full,MAX_PATH,0);
   CloseHandle(h);
   if(len<7||len>=MAX_PATH||full[5]!=':'||wcschr(full,' '))return;
   int size=WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,full+4,-1,arg,124,NULL,&lossy);
   if(size&&!lossy&&size+strlen(rest)<128){strcpy(arg+size-1,rest);arg[strlen(arg)]=13;r->status=0;}
   return;
  }
  return;
 }
}
```

### w9xlfn.asm

```asm
cpu 386
bits 32
segment _LTEXT public align=16 class=CODE use32
control:
    pushad
    cmp eax,2
    jne .ok
    mov ecx,[ebx+4]
    movzx edx,word [ecx+182h]
    shl edx,4
    movzx eax,word [ecx+180h]
    add ecx,edx
    cmp dword [ecx+eax-4],'DB38'
    jne .ok
    movzx eax,word [ecx+eax-7]
    add ecx,eax
    cmp dword [ecx],'LF45'
    jne .ok
    mov [scratch],ecx
    push dword volume45
    push dword 210071h
    int 20h
    dd 400028h
    add esp,8
    mov [previous],eax

.ok:
    popad
    clc
    ret
volume45:
    pushfd
    pushad
    test edx,edx
    jnz .done
    movzx eax,word [ebp+28]
    mov esi,[ebp+4]
    cmp ax,714fh
    je .more
    cmp ax,71a1h
    jne .normal
.more:
    cmp byte [ebp+16],16
    jae .done
    cmp byte [ebp+17],0ddh
    jne .done
    mov edi,[scratch]
    jmp .find
.normal:
    cmp ax,716ch
    je .check
    mov esi,[ebp+20]
    cmp ax,714eh
    je .check
    cmp ax,7143h
    je .check
    cmp ax,7141h
    je .check
    cmp ax,7139h
    je .check
    cmp ax,713ah
    jne .done
.check:
    cmp esi,10000h
    jb .done
    cmp esi,80000000h-260
    ja .done
    push dword 0
    push ebx
    movzx eax,word [ebp+60]
    push eax
    int 20h
    dd 1007bh
    add esp,12
    test eax,0ffff0000h
    jnz .done
    test edx,0ff0000ffh
    jnz .done
    test edx,400000h
    jz .done
    movzx eax,byte [esi]
    and al,0dfh
    sub al,'A'
    cmp eax,25
    ja .done
    mov edi,[scratch]
    bt [edi+4],eax
    jnc .done
    cmp word [esi+1],':\'
    jne .done
    cmp word [ebp+28],714eh
    jne .regular
.find:
    cmp word [ebp+28],71a1h
    je .close
    cmp dword [ebp],10000h
    jb .done
    cmp dword [ebp],80000000h-318
    ja .done
.close:
    cld
    add edi,1128
    mov eax,1
    xchg [edi],eax
    test eax,eax
    jnz .done
    mov eax,[ebp+28]
    mov [edi+4],ax
    mov ax,[ebp+16]
    mov [edi+6],ax
    mov word [edi+8],1
    cmp word [edi+4],714eh
    jne .issue
    lea edx,[edi+12]
    mov ecx,260
.copyname:
    lodsb
    mov [edx],al
    inc edx
    test al,al
    loopnz .copyname
    jnz .release
.issue:
    pushad
    mov ebp,[ebx+8]
    sub esp,108
    mov edi,esp
    int 20h
    dd 1008dh
    int 20h
    dd 10082h
    mov word [ebp+28],3745h
    mov eax,60h
    int 20h
    dd 10084h
    int 20h
    dd 10086h
    mov esi,esp
    int 20h
    dd 1008eh
    add esp,108
    popad
    or byte [ebp+44],1
    movzx eax,word [edi+8]
    mov [ebp+28],eax
    test ax,ax
    jz .success
    push edi
    int 20h
    dd 10108h                  ; VMM Get_Cur_Thread_Handle
    mov ax,[ebp+28]
    mov [edi+34h],ax           ; VWIN32 INT 21h extended error
    pop edi
    jmp .release
.success:
    and byte [ebp+44],0feh
    movzx eax,word [edi+10]
    mov [ebp+28],eax
    cmp word [edi+4],71a1h
    je .release
    push edi
    lea esi,[edi+12]
    mov edi,[ebp]
    mov ecx,318
    cld
    rep movsb
    pop edi
.release:
    mov dword [edi],0
    popad
    popfd
    mov ecx,-1
    stc
    ret
.regular:
    mov ebx,esi
    add esi,3
    xor edx,edx
    mov ecx,256
    cld
.scan:
    lodsb
    test al,al
    jz .done
    cmp al,'\'
    je .reset
    cmp al,' '
    jbe .long
    cmp al,'.'
    jne .char
    test dh,dh
    jnz .long
    mov dx,105h
    jmp .again
.reset:
    xor edx,edx
    jmp .again
.char:
    inc dl
    cmp dl,8
    ja .long
.again:
    loop .scan
    jmp .done
.long:
    add edi,8
    xor ecx,ecx
.slot:
    mov eax,1
    xchg [edi],eax
    test eax,eax
    jz .copy
    inc ecx
    add edi,280
    cmp ecx,4
    jb .slot
    jmp .done
.copy:
    mov esi,ebx
    mov al,[esi]
    and al,0dfh
    mov [edi+4],al
    add cl,'0'
    mov [edi+11],cl
    mov ebx,edi
    add edi,20
    mov ecx,260
.next:
    lodsb
    stosb
    test al,al
    jz .ready
    loop .next
    mov dword [ebx],0
    jmp .done
.ready:
    add ebx,4
    cmp word [ebp+28],716ch
    jne .dx
    mov [ebp+4],ebx
    jmp .done
.dx:
    mov [ebp+20],ebx
.done:
    popad
    popfd
    jmp [previous]
segment _LDATA public align=16 class=DATA use32
global w9xlfn_ddb
w9xlfn_ddb:
    dd 0
    dw 300h,7fe4h
    db 0,1
    dw 0
    db 'LFNCMP95'
    dd 10000000h
    dd control,0,0,0,0,0,0,0
previous: dd 0
scratch: dd 0
segment _RCODE public align=16 class=RCODE use16
bits 16
..start:
    xor ax,ax
    xor bx,bx
    xor si,si
    ret
```

### w9xlfn.lnk

```text
format windows vxd static
option quiet
option map=w9xlfn.map
name C/W9XLFN.386
file w9xlfn.obj
segment _LTEXT shared resident
segment _LDATA shared resident
export w9xlfn_ddb.1
segment _RCODE loadoncall
```

### probe.c

```c
#include <windows.h>
static char result[2048];
static void note(char *k,DWORD n){wsprintfA(result+lstrlenA(result),"%s=%lu\r\n",k,n);}
static void file(char *name,char *key){
 char buf[32]={0};DWORD n;
 HANDLE h=CreateFileA(name,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 WriteFile(h,"DBT45",5,&n,NULL);FlushFileBuffers(h);CloseHandle(h);
 h=CreateFileA(name,GENERIC_READ,0,0,OPEN_EXISTING,0,0);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 ReadFile(h,buf,31,&n,NULL);CloseHandle(h);note(key,!lstrcmpA(buf,"DBT45")?0:999);
}
static void report(void){
 DWORD n;HANDLE h=CreateFileA("{host}\\TMP\\N64\\DBT45\\REPORT.TXT",GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(h!=INVALID_HANDLE_VALUE){WriteFile(h,result,lstrlenA(result),&n,NULL);CloseHandle(h);}
}

static void vol(char*drive){
 char fs[60]={0};DWORD max=0,flags=0;
 if(GetVolumeInformationA(drive,NULL,0,NULL,&max,&flags,fs,60)){
 note(drive,max);note("flags",flags);lstrcatA(result,fs);lstrcatA(result,"\r\n");}
 else note("volerr",GetLastError());
}
#define O "{host}\\TMP\\N64\\DBT45\\"
void start(void){
 note("type",GetDriveTypeA("{host}\\"));
 vol("{boot}\\");vol("{host}\\");
 file(O "BEFORE.TXT","before");
 file("{boot}\\LONGNAME Sample.txt","Ctest");
 file(O "Abcdefghi.TXT","nine");
 file(O "MIDDLE.TXT","middle");
 file("{boot}\\LONGNAME Sample.txt","Ctest");
 file(O "A B.txt","space");
 file(O "DEFGHIJK.TXT","eight");
 file(O "ABCD.1234","ext4");
 file(O "AFTER.TXT","after");
 file(O "Long Directory Name 45\\A new file.txt","nested");
 note("attr",GetFileAttributesA(O "Abcdefghi.TXT")==0xffffffff?GetLastError():0);
 WIN32_FIND_DATAA f;HANDLE z=FindFirstFileA(O "*.*",&f);int count=0;note("finderr",z==INVALID_HANDLE_VALUE?GetLastError():0);
 if(z!=INVALID_HANDLE_VALUE){do{if(!lstrcmpiA(f.cFileName,"Abcdefghi.TXT"))count++;}while(FindNextFileA(z,&f));note("end",GetLastError());note("close",FindClose(z)?0:GetLastError());}
 note("found",count);

 note("mkdir",CreateDirectoryA(O "directory with spaces",0)?0:GetLastError());
 file(O "directory with spaces\\win95 long file.txt","inside");
 note("delete",DeleteFileA(O "directory with spaces\\win95 long file.txt")?0:GetLastError());
 note("rmdir",RemoveDirectoryA(O "directory with spaces")?0:GetLastError());
 for(int i=0;i<10;i++)file(O "Repeat check 45.txt","repeat");
 WIN32_FIND_DATAA left,right;
 HANDLE a=FindFirstFileA(O "LIST\\*.*",&left),b=FindFirstFileA(O "Long Directory Name 45\\*.*",&right);
 int r=0,t=0,both=a!=INVALID_HANDLE_VALUE&&b!=INVALID_HANDLE_VALUE;
 if(both){
  int i=1,j=1;
  while(i||j){
   if(i){if(!lstrcmpiA(left.cFileName,"Explorer long example 45.txt"))r++;i=FindNextFileA(a,&left);}
   if(j){if(!lstrcmpiA(right.cFileName,"A new file.txt"))t++;j=FindNextFileA(b,&right);}
  }
  FindClose(a);FindClose(b);
 }
 note("pair",both);note("left",r);note("right",t);
 HANDLE miss=FindFirstFileA(O "LIST\\non existent test.txt",&left);
 note("missing",miss==INVALID_HANDLE_VALUE?GetLastError():0);
 if(miss!=INVALID_HANDLE_VALUE)FindClose(miss);
 int loops=0;
 for(int i=0;i<24;i++){
 HANDLE test=FindFirstFileA(O "LIST\\Explorer long example 45.txt",&left);
 if(test==INVALID_HANDLE_VALUE)break;
 if(!FindClose(test)||lstrcmpA(left.cFileName,"Explorer long example 45.txt"))break;
 loops++;
 }
 note("exact",loops);
 for(int pass=1;pass>=0;pass--){
  report();
  int ok=0;DWORD bad=0;
  for(int k=0;k<12;k++){
   HANDLE h=FindFirstFileA(pass?O "LIST\\*.txt":"{boot}\\WINDOWS\\SYSTEM.INI",&left);
   if(h==INVALID_HANDLE_VALUE){bad=GetLastError();break;}
   int remaining=16;do{SetLastError(333);}while(--remaining&&FindNextFileA(h,&left));
   DWORD e=GetLastError();
   if(e==18)ok++;else bad=e;
   FindClose(h);
  }
  note(pass?"O_end18":"C_end18",ok);note(pass?"O_other":"C_other",bad);
 }
 HWND tip=FindWindowA(0,"Welcome to Windows 95");
 if(tip)PostMessageA(tip,WM_CLOSE,0,0);
 note("explorer",WinExec("{boot}\\WINDOWS\\EXPLORER.EXE /n,{host}\\TMP\\N64\\DBT45\\LIST",SW_SHOWNORMAL));
 report();
 for(int n=0;n<40;n++){
  HWND w=FindWindowA(0,"\xBB\xB6\xD3\xAD");
  if(w){PostMessageA(w,WM_CLOSE,0,0);break;}
  Sleep(250);
 }
 ExitProcess(0);
}
```
