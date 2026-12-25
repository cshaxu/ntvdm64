# DBT38 - VDMBOOT on DOS 3.30 and Windows 1.01 / 2.03

[Proposal](../../proposals/proposal-directory-dos-boot-001.md) and
[earlier DOS 6.22 archive](directory-dos-boot-dbt37.md).

## Question and inputs

Can the original Windows 1.01 installer assemble a persistent desktop on
a directory exposed as a BIOS hard disk under NEC MS-DOS 3.30?
Isolated scratch experiment only. No production changes. Supply authorized
loose Microsoft files separately. DOS files were extracted once from the
owner's softpc-dos330-win101-10m.img and Windows media came from ewin101.
No runtime image, host drive remapping, floppy emulation or INI. The original
NTVDM runtime is the private D36 package. Use a disposable directory and
fresh isolated instance. Do not use on a live installation or shared worker.

## Earlier no-mouse experiment

- Build the earlier assembly with NASM in flat binary mode. Apply geometry.diff
  to a private copy of the listed W9XFAT input, compile VDMFAT with the
  build.py recipe and put it beside VDMBOOT.COM. Adapt local paths and result
  log to owned scratch. Supply END.COM in the guest root for orderly disk
  reset and experiment shutdown. Use CRLF for DOS batch/config files. Use the final procedure below for reproduction.
- W101B contains IO.SYS, MSDOS.SYS, COMMAND.COM, the earlier startup files
  and the loose media in SETUP. Run run16 --id=<fresh-id> VDMBOOT.COM <root>.
  Run INSTALL at the DOS prompt then END. Repeat cold launch, cd WINDOWS,
  then WIN or WIN CALC.EXE. These are experimental commands outside delivery.
- DRVPROBE records 1226252008 and 1346450940. DOS AH=0Eh DL=0 left
  NTDOS in the source directory, but DOS 3.30 selected drive A. The latter
  then failed the relative SETUP.LBL lookup. Diagnostic SETUP trace
  1719942168 confirmed AH=43h in the A root. /Q with just a destination
  produced an empty directory. The full driver list avoided the drive change.
- 1371887719: original SETUP generated WIN.COM (4867), WIN.INI (1683),
  WIN100.BIN (181504), WIN100.OVL (217712) and WINOLDAP.GRB (1213).
  The batch copied 70 more files, checked byte-for-byte. END returned 0,
  3518 dirty sectors and 76 new objects including the directory.
- NTVDM EGA ROM C000:0898 invokes BOP 42h. Keep the font vector.
  Text teletype still needs a bridge because NTIO callback RAM is reused.
  1133317731: mode 10h to 03h, VER and END returned 0. Final graphics
  captures 1358910741 and 1712665121 show MS-DOS Executive and Calculator
  at 640 by 350. Both observations ended by timeout. They prove display
  only. Renamed byte-identical VDMBOOT.COM, originally tested as VGTEST.COM.
- Original handoff uses fixed NEC geometry and two initial IO.SYS sectors.
  Retained drives.inc is a 6.22 reference only. Do not install that
  redirector on 3.30. END requests a VDD termination, not a general DOS
  completion protocol. Add-only save has no transactional rollback and
  failures are logged separately from process exit. No proof of overwrite,
  rename, delete, concurrent host edits or crash recovery.

## Final mouse and exit experiment

The source below supersedes the no-mouse prototype. Only VDMBOOT.COM and
VDMFAT.DLL were added. A byte-identical copy of the same COM runs after
DOS startup via AUTOEXEC and again for experimental shutdown. Do not use
the older END, MON, trace or HOST utilities. This is a 3.30-only experiment.
No modification to the NTVDM host, NTDOS, Microsoft binaries or project
MOUSE.DRV. The mouse test uses synthetic frontend events on a private desktop.

1. Create fresh owned scratch equivalent to DBT38/final and W101C underneath.
   Restore placeholders as in DBT37, use LF source and CRLF guest text.
   Supply the three matching DOS files in W101C. Copy loose Windows 1.01
   media to W101C/SETUP. Select the [published mouse driver](../../../src/addon/mouse-drv/README.md)
   in that copy only, preserving original media separately. Match its hash.
   Put the listed guest BAT and SYS text in W101C before launching.
2. Copy [W9XFAT](../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c) into
   scratch as w9xfat.c and apply geometry.diff there, never to production.
   Restore one leading space for unified-diff context lines if formatting
   removed it. Adapt the include directory, the scratch result.log path and
   observer/package paths. Run build.py. The resulting guest copy of
   VDMBOOT.COM and the one beside VDMFAT.DLL must have identical bytes.
3. Launch with run16 --id=<unused-decimal-id> VDMBOOT.COM <absolute-root>.
   In DOS run INSTALL and then "vdmboot /end" in lower case. Reboot the
   same root, run GO, use Special / End Session and confirm OK. GO tests
   ERRORLEVEL before writing RETURN.TXT with VER and calling vdmboot /end.
   Use a fresh root for the first receipt. Reboot, TYPE RETURN.TXT, then
   vdmboot /end. The manual WIN command inside WINDOWS also works; leave
   Windows and return to the root before invoking vdmboot /end.
4. Equivalent archived observer arguments (literal backslash escapes):
   observe.py 'install\rVDMBOOT /end\r', desktop.py 'go\r',
   observe.py 'type return.txt\rdir win*.*\rvdmboot /end\r', click.py 'go\r'.
   Supply explicit arguments. These are timed diagnostic snapshots, not
   automated acceptance based on elapsed time. Inspect actual pixels, exit
   and saved file. Use the matching private-desktop observer binaries.
   click.py is desktop.py with "if t==10:" changed to "if t in (4,10):"
   to open Special before moving and clicking outside the menu.

### Observed results and interpretation

- 1214615609: INT 33h installed before kernel startup became 02C6:1445,
  INT 71h remained F000:EE00, AX=24h reported BX=0. Restore INT 33h through
  DOS after kernel initialization to the existing F000:ED00 entry, then
  reset. 1548263332: diagnostic trace recorded callback registration,
  position (319,174) to (479,254), button down and up. Initial redraw
  lagged until keyboard input. Restoring INT 1Ch from the resident timer
  allowed the cursor to move without subsequent keyboard input.
- 1823631405: new install with MOUSE.DRV yielded WIN100.BIN 183696 bytes,
  WIN100.OVL 217664, WIN.COM 4867. SETUP-OK, 3520 dirty sectors, 76 new
  objects, save=1 and run16 exit 0. Release and installed driver hashes match.
- 1258509345: MS-DOS Executive at 640x350. Before and after mouse snapshots
  at 6 and 10 seconds differ at both pointer positions before keyboard input.
  The observer acknowledged mouse input. Special opened, End Session selected,
  confirmation displayed. After OK the DOS batch wrote WIN101-RETURNED and
  MS-DOS Version 3.30, save=1 dirty=6 new=1, run16 exited 0.
- 1698155085: independent cold boot read the new 61-byte RETURN.TXT, exited 0.
  1033754059: menu open at 6s, closed after mouse click outside it by 10s,
  before the next key. Reopened Special and confirmed End Session, exit 0.
  The repeated run reused the receipt, so only the first proves creation.
- This proves a real Windows return to the upper DOS and a successful
  experiment shutdown via VDDTerminateVDM. It does not prove a general
  NTSRV completion contract or that every saved write succeeded from the
  exit code alone. Use result.log and cold reads. Other DOS/Windows versions,
  physical input, drag/double-click, complete writeback and error recovery
  remain separate tests. No runtime registry of installations is involved.

## Inventory

Historical 1.01 inventory. Retain the original hashes and listings for
reproduction. Apply the follow-up changes at the end for the fixed build.

SHA-256 of recorded inputs and outputs, before placeholder substitution or path edits. The two observer listings
correct only the unused no-argument example to use vdmboot /end. The observer and the VDD are experimental. No guest
system binaries are stored here. The VDD was reused from DBT38.

~~~text
9f24e2bff71b8e746d247164282a85a8835d1d98403d20c295d979309bcaed73 W9XFAT input
bd6f854e590e7a0eafb236042df1b7036fff83ed23ac8a0c0f46e25c515bbfec vdmboot.asm
5c6be2de8700adfe58b186bdc537a9b34893082065f8d59135f729b27867830f drives.inc
0dd041cdfd4c9e9c6a5683f00afa4d0080fa649bf512a2ea4cfdbcf0973cf4e6 vdmfat.c
e011c55e275d1e0502673ac8d8a655b3cfabad55fb01d05040b60ab4d1712c23 persist.inc
21f6baf6dda4aa142d374fd901b353ca33a9061fb68dfd9b89575b8e8d0561e5 geometry.diff
af8abb03e84e5d7b33e4f8ffbed7c208bb4887dbad2f536cd1acf5722d3d1c04 build.py
9b70f4d9b68edc25354232ae531b2876c724fe7ff6787d950018a39d6b1d1b2e W101C/CONFIG.SYS
a41a7eb0338f7697c53e0ea58e7005bdedcc2f8d1836273b672c1fc56cd6b2c3 W101C/AUTOEXEC.BAT
400dd4e24a8a80c2d9d454d7c9cf515d793c54f72df7d7b7092f1477aeaf1ddf W101C/INSTALL.BAT
fa29fba131a8950cca5f552081dfb5531a0deab7aca37225e45c74662908c067 W101C/GO.BAT
c0431f967d4060e09826a0e0ed685aa277743eb6ca2569cec6c413d0fab4f6a8 observe.py
3feb14f119db14a5b4a7bf2189d639a8f7ca81bb3c61666276d4c65629020afd desktop.py
a98ace6c8848d4a9bde3040de8519b996271559c96651cbbc9cf61466a6d2421 VDMBOOT.COM
9fd0ef2cc6ec486e265d8c530c24ddaecb1f3f7037e858f038870addb4f62b3d VDMFAT.DLL
72409f20fe41e7de729e5961db8d634d85d69e3682ace37317d0c5078a9000bf W101C/IO.SYS
09cd823f8817c87406fbfc3aab49e39421e3ea90f815ff6d934a586aeeb56dcb W101C/MSDOS.SYS
1619d4e38e14ca649818a7be9c15d181964ff8d59693cb5a7d98ffde9a1811a7 W101C/COMMAND.COM
afc04027f24815d5b89b09094c5a116d9d8e77d144889fb4bc64f8bdbd073257 W101C/SETUP/SETUP.EXE
372f1e240cd309ad5e7526685237f472149c94894a4237ffc43e1f01e8c304b6 W101C/WINDOWS/MOUSE.DRV
12e7ae7fc958791aa461523e2549b794cfa3ff39040de4a468c8930aa728646d W101C/WINDOWS/WIN100.BIN
c7598187663a0bb1cc0d9781d9e36e99474cd15e05bbf0c1a9c422730089d6c1 W101C/WINDOWS/WIN100.OVL
0f121c320b859defb3b9367ceddaa0ffd44aa82c75a02c9fe8d23842ef0c64d5 W101C/WINDOWS/WIN.COM
e8b9ca5b583ee21568e9b1d0034b4c1b95d1ea263e8738f4e3e26d417147c6d9 W101C/RETURN.TXT
9f728a10ac0eb8c544b244551e8984de284c96fcd49ea927d56e8911d5bc051c ../../D36/SYSTEM32/NTVDM.EXE
eb111bca55b200e75162f3756ecc0470254b4c039c97ba4fda2d8952f0bee7df ../1358910741-10.bmp
f13a7308abec5bdc262f41aeea1c1653a07f0b284e73510a186f7e6e2c3bdaae ../1712665121-10.bmp
432433694e09b322fe8e60d0b9879f21bc60a81cf052a6594745724e505105eb 1258509345-18.bmp
bf08fce7c9294681df9b908de0198bce0c10b87f2b5037b6bdf8dbb4ce64a718 1033754059-6.bmp
0a2f9a575840c7a80386d018800e7c2b27b8e88b320c570391abe60081fd118f 1033754059-10.bmp
~~~

### vdmboot.asm

~~~text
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
cmp dword [es:bx-4],'DB37'
jne bad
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
vector 15h,decline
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
mov ax,202h
mov cx,51
mov dx,0280h
int 13h
jc abort
xor ax,ax
mov ss,ax
mov sp,7c00h
mov bx,113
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
pushad
push ds
push es
mov word [cs:req],13h
mov [cs:req+2],ax
mov [cs:req+4],bx
mov [cs:req+6],cx
mov [cs:req+8],dx
mov [cs:req+12],es
call send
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
mov cx,273fh
mov dx,0f01h
jmp .ok
.size:
mov ah,3
mov cx,0
mov dx,40320
clc
retf 2
db 'DB37'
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
%if last-$$ > 3000h
%error UMB
%endif
~~~

### drives.inc

~~~text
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
~~~

### vdmfat.c

~~~text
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
 if(r->kind==2){
  FILE *log=fopen("@O@/tmp/n64/DBT38/result.log","a");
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
 if(!t.count||t.lba+t.count>PART+TOTAL)return;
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
~~~

### persist.inc

~~~text
/* Isolated add-only experiment. Never replace or delete a host object. */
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
  if(!e[i]||!strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-$~!",e[i]))return FALSE;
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
 if(id!=NFILES){
  for(unsigned n=1;n<v->node_count;n++){
   NODE *f=&v->nodes[n];
   if(!f->live||f->parent!=id||memcmp(f->name,e,11))continue;
   if(f->first!=cl||f->size!=size||folder!=((f->attrs&16)!=0))return FALSE;
   if(!folder)return TRUE;
   HANDLE sub=open_relative(parent,f->path,FILE_LIST_DIRECTORY);
   if(sub==INVALID_HANDLE_VALUE)return FALSE;
   BOOL ok=walk(v,sub,cl,depth+1,n,log);CloseHandle(sub);return ok;
  }
 }
 if(!dosname(e,leaf))return FALSE;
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
   if(cl<2||cl>=CLUSTERS||v->owner[cl]||seen[cl]++){ok=FALSE;break;}
   for(unsigned i=0;i<SPC&&size;i++){
    DWORD part=size<512?size:512,done;
    BYTE *data=changes[PART+DATA+(cl-2)*SPC+i];
    if(!data||!WriteFile(h,data,part,&done,NULL)||done!=part){ok=FALSE;break;}
    size-=part;
   }
   if(!ok)break;
   cl=links[cl];
  }
  ok=ok&&(!cl||cl>=0xfff8)&&FlushFileBuffers(h);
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
  if(!fetch(v,PART+1+i,a)||!fetch(v,PART+41+i,b)||memcmp(a,b,512))return FALSE;
  for(unsigned k=0;k<256&&256*i+k<CLUSTERS;k++)links[256*i+k]=u16(a+2*k);
 }
 return walk(v,dir,0,0,0,log);
}
~~~

### geometry.diff

~~~text
--- a/w9xfat.c
+++ b/w9xfat.c
@@ -12,10 +12,10 @@
 #define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
 #define NFILES 8192
-#define CLUSTERS 32236
-#define SPC 32
+#define CLUSTERS 10038
+#define SPC 4
 #define PART 63
-#define ROOT 253
-#define DATA 285
-#define TOTAL 1031773
+#define ROOT 81
+#define DATA 113
+#define TOTAL 40257
 #define CLUSTER_BYTES (SPC * 512u)
 #pragma pack(push, 1)
@@ -442,5 +442,5 @@
     if (relative < ROOT)
     {
-        DWORD at = (relative - 1) % 126 * 256;
+        DWORD at = (relative - 1) % 40 * 256;
         unsigned k;
         for (k = 0; k < 256; k++)
@@ -583,8 +583,8 @@
         v->mbr[447] = 1;
         v->mbr[448] = 1;
-        v->mbr[450] = 6;
+        v->mbr[450] = 4;
         v->mbr[451] = 15;
-        v->mbr[452] = 0x7f;
-        v->mbr[453] = 0xff;
+        v->mbr[452] = 63;
+        v->mbr[453] = 39;
         dword(v->mbr + 454, PART);
         dword(v->mbr + 458, TOTAL);
@@ -600,9 +600,9 @@
         word(v->vbr + 17, 512);
         v->vbr[21] = 0xf8;
-        word(v->vbr + 22, 126);
+        word(v->vbr + 22, 40);
         word(v->vbr + 24, 63);
         word(v->vbr + 26, 16);
         dword(v->vbr + 28, PART);
-        dword(v->vbr + 32, TOTAL);
+        word(v->vbr + 19, TOTAL);
         v->vbr[36] = (BYTE)v->bios;
         v->vbr[38] = 0x29;
~~~

### build.py

~~~text
import subprocess as s
for x in ('vdmboot',):
 s.run(['nasm','-f','bin',x+'.asm','-o',x.upper()+'.COM'],check=True)
s.run(['i686-w64-mingw32-gcc','-Os','-shared','-static-libgcc','-Wl,--kill-at','-I','@O@/repos.hobby/ntvdm64/src/addon/win9x-drv/w9xfat/dll','vdmfat.c','-o','VDMFAT.DLL'],check=True)

import shutil
shutil.copyfile('VDMBOOT.COM','W101C/VDMBOOT.COM')
~~~

### W101C/CONFIG.SYS

~~~text
FILES=16
BUFFERS=8
LASTDRIVE=Z
~~~

### W101C/AUTOEXEC.BAT

~~~text
@echo off
vdmboot /mouse
if errorlevel 1 echo MOUSE-ERROR
ver
prompt $p$g
~~~

### W101C/INSTALL.BAT

~~~text
@echo off
cd \setup
setup /Q @C@\WINDOWS SYSTEM.DRV KEYBUS.DRV MOUSE.DRV EGAHIRES.DRV SOUND.DRV COMM.DRV HIFONTS.FON
if not exist @C@\WINDOWS\WIN100.BIN goto fail
if not exist @C@\WINDOWS\WIN100.OVL goto fail
if not exist @C@\WINDOWS\WIN.COM goto fail
copy *.exe @C@\WINDOWS >nul
copy *.fon @C@\WINDOWS >nul
copy *.txt @C@\WINDOWS >nul
copy *.doc @C@\WINDOWS >nul
copy *.drv @C@\WINDOWS >nul
copy WINOLDAP.MOD @C@\WINDOWS >nul
if not exist @C@\WINDOWS\SPOOLER.EXE goto fail
echo SETUP-OK
goto done
:fail
echo SETUP-FAILED
:done
cd \
~~~

### W101C/GO.BAT

~~~text
@echo off
cd \windows
win
if errorlevel 1 goto fail
cd \
echo WIN101-RETURNED>RETURN.TXT
ver>>RETURN.TXT
type RETURN.TXT
vdmboot /end
:fail
echo FAILED
~~~

### observe.py

~~~text
from pathlib import Path as P
import subprocess as sp,secrets,os
pkg=P('../../D36').resolve()
assert not any(pkg.rglob('ntvdm64.ini'))
wd=P.cwd()
exe=P('@O@/repos.hobby/ntvdm64/build/.ninja/fixtures-x64/console-startup-observer.exe')
n=str(secrets.randbelow(900000000)+1000000000)
report=wd/(n+'.txt')
print(n,flush=True)
cmd=[str(exe),str(pkg/'SYSTEM32/run16.exe'),str(wd),str(report),'--id='+n,'VDMBOOT.COM',str((wd/'W101C').resolve()),'--observation-timeout-ms','11000','--observe-console-input-marker','@C@\\>','--observe-console-input-escaped',__import__('sys').argv[1] if len(__import__('sys').argv)>1 else r'ver\rvdmboot /end\r']
env=dict(os.environ,MVDM_OBSERVER_PRIVATE_DESKTOP='1',MVDM_OBSERVER_OWN_JOB='1',MVDM_OBSERVER_SERIAL_NTVDM=str(pkg/'SYSTEM32/ntvdm.exe'))
r=sp.run(cmd,env=env,capture_output=True,timeout=27)
print(r.returncode,r.stderr[:300])
for f in wd.glob(n+'*.txt'):
 if f.name==n+'.txt.console.txt': print(f.name,''.join(chr(c) if c<127 else ' ' for c in f.read_bytes()))
 if 'timeout-live' in f.name:
  for l in f.read_text().splitlines():
   if 'dialog-static-' in l: print(bytes.fromhex(l.split('=')[1]).decode('utf-16-be'))

print(report.read_text().splitlines()[:5])
~~~

### desktop.py

~~~text
from pathlib import Path as P
import subprocess as sp,secrets,os
pkg=P('../../D36').resolve()
assert not any(pkg.rglob('ntvdm64.ini'))
wd=P.cwd()
exe=P('@O@/repos.hobby/ntvdm64/build/.ninja/fixtures-x64/console-startup-observer.exe')
n=str(secrets.randbelow(900000000)+1000000000)
report=wd/(n+'.txt')
print(n,flush=True)
cmd=[str(exe),str(pkg/'SYSTEM32/run16.exe'),str(wd),str(report),'--id='+n,'VDMBOOT.COM',str((wd/'W101C').resolve()),'--observation-timeout-ms','22500','--observe-console-input-marker','@C@\\>','--observe-console-input-escaped',__import__('sys').argv[1] if len(__import__('sys').argv)>1 else r'ver\rvdmboot /end\r']
env=dict(os.environ,MVDM_OBSERVER_PRIVATE_DESKTOP='1',MVDM_OBSERVER_OWN_JOB='1',MVDM_OBSERVER_SERIAL_NTVDM=str(pkg/'SYSTEM32/ntvdm.exe'))
import ctypes as c,time
stage=wd/(n+'.ready')
env.update(MVDM_OBSERVER_MOUSE_STAGE=str(stage),MVDM_OBSERVER_MOUSE_HOOK=str(exe.parent/'mouse-tools'/'mouse-hook.dll'),MVDM_OBSERVER_MOUSE_CLICK_CENTER='1')
u=c.WinDLL("user32")
u.OpenDesktopW.restype=c.c_void_p
with sp.Popen(cmd,env=env,stdout=sp.PIPE,stderr=sp.PIPE) as proc:
 desktop='NTVDMConsoleTest-'+str(proc.pid)
 @c.WINFUNCTYPE(c.c_int,c.c_void_p,c.c_ssize_t)
 def visit(w,x):
  cls=c.create_unicode_buffer(100)
  u.GetClassNameW(c.c_void_p(w),cls,100)
  if cls.value=='LibKvmWindow':
   pid=c.c_uint32()
   u.GetWindowThreadProcessId(c.c_void_p(w),c.byref(pid))
   ids.add((pid.value,w))
  return 1
 begin=time.monotonic()
 for t in (4,6,8,10,13,16,18):
  time.sleep(max(0,t+begin-time.monotonic()))
  if proc.poll()!=None:break
  h=u.OpenDesktopW(desktop,0,0,0xc3)
  ids=set()
  if h:
   assert u.SetThreadDesktop(c.c_void_p(h))
   u.EnumDesktopWindows(c.c_void_p(h),visit,0)

  print(t,bool(h),ids,flush=True)
  for pid,w in ids:
   sp.run([str(exe.with_name('window-surface-snapshot.exe')),str(pid),desktop,n+'-'+str(t)+'.bmp'])
   def key(v,sc,alt=False):
    for up in (0,1):
     assert u.PostMessageW(c.c_void_p(w),(0x104 if alt else 0x100)+up,v,(sc<<16)|1|(0x20000000 if alt else 0)|(0xc0000000 if up else 0))
     time.sleep(0.12)
   if t==10:
    for m,v,sc in [(0x104,18,0x38),(0x104,0x53,0x1f),(0x105,0x53,0x1f),(0x105,18,0x38)]:
     assert u.PostMessageW(c.c_void_p(w),m,v,(sc<<16)|1|0x20000000|(0xc0000000 if m==0x105 else 0))
     time.sleep(.12)
   if t==13:key(0x45,0x12)
   if t in (16,18):key(0x0d,0x1c)
  if t==6:stage.touch()
 print(proc.communicate(timeout=25)[1][:200])
print(report.read_text().splitlines()[:5])
~~~

## DBT38 follow-up - nested writes and PEHOOK16

Private research only. The direct run16 VDMBOOT.COM directory entry is the
tested path. No production binary, NTDOS, NTVDM, installed system or upstream
source was changed. Original MS-DOS 3.30 and loose Windows media are required
separately. The 2.03 fixture uses the existing experimental SETUP preparation
and MOUSE.DRV. Retain SETUP\PIF under SETUP, with no root PIF workaround.

### Writeback

The scan stores a Unicode path relative to the volume root. The recursive
walk already holds the parent directory. Use only the final native component
under that handle, keeping the original parent, DOS name, cluster, size,
type, reparse and create-only checks. In the persist.inc listing above replace
the single open_relative(parent,f->path,FILE_LIST_DIRECTORY) declaration with

~~~c
   const WCHAR *last=wcsrchr(f->path,L'\\');
   HANDLE sub=open_relative(parent,last?last+1:f->path,FILE_LIST_DIRECTORY);
~~~

- fix203/1132375612, old DLL, original nested layout. SETUP exited 0 but
  save=0 dirty=3208 new=0 and no WINDOWS directory.
- fix203/1411996255, fixed DLL, same layout. SETUP exited 0,
  save=1 dirty=3208 new=39. All 38 installed files matched the prior
  successful layout byte for byte. The 46 pre-existing PIF files stayed intact.
- fix203/1197539351 created SETUP\PIF\RECEIPT.TXT with ECHO NESTED.
  Cold boot 1447282714 used TYPE to copy it to COLD.TXT. Both contained
  NESTED plus CRLF. Both saves succeeded, six dirty sectors and one new file
  each. Existing file overwrite and deletion are still outside this experiment.

### PE launch and return

Keep PEHOOK16.EXE in the 1.01 and 2.03 profiles. Its resident and request
instances still classify the target independently. Capture the NTDOS-only
5307h policy before takeover. On the DB38 path both the application and
the PIF target consult it. Do not issue this NTDOS query against DOS 3.30.
A missing DB38 signature leaves the original PEHOOK16 NTDOS path in place.
The guest PIF uses VDMBOOT.COM /z instead of assuming that historical
COMMAND.COM implements NT's private /z. Only a mounted, existing regular
C: EXE with its original name is resolved by VDMFAT. The existing host
command service receives the OEM path. The VDD never creates a host process.

Use the preceding fixed build, apply the deltas below to the original DBT38
assembly and C wrapper and the project PEHOOK16 source. Use NASM -f bin for
both guest programs, the same DLL build recipe and an identical COM inside
and outside each guest. In WINDOWS install PEHOOK16.EXE, set windows/run
in WIN.INI to PEHOOK16.EXE in the empty fixture, and create PEHOST.PIF with
the release PIF.EXE using an absolute private output filename. Set the title to Host PE launch, the program to VDMBOOT.COM in the
guest C root and the directory to WINDOWS under that root. Use empty
arguments, CONFIG.NT and AUTOEXEC.NT in the guest C root, close-on-exit,
128 KiB minimum and 256 KiB maximum. Use absolute DOS paths for these fields.
The historical guest only needs the DOS program fields. From WINDOWS use
WIN MSDOS.EXE in GO.BAT to open Executive in the foreground. Use a fresh
receipt and RETURN.TXT for each case. Build the receipt app below with
MinGW -Os -mwindows -s for the indicated machine. The marker is created
by the host app beside itself and RETURN.TXT by DOS after End Session.

- pe203/1768688989, direct /z, host receipt OK and DOS STATUS.TXT OK.
  This receipt was moved out before testing Executive.
- pe203/1592486353, Windows 2.03 Executive File / Run, PROOF.EXE x64.
  pe101/1215368741, Windows 1.01 Executive X then Enter, XPROOF.EXE x86.
  Same COM, DLL and PEHOOK16 on both. Each wrote a fresh OK, returned to
  Executive and exited via Special / End Session. Each DOS batch wrote the
  version-specific WINxxx-RETURNED and MS-DOS Version 3.30, save=1,
  run16 exit 0. Earlier 1.01 menu automation missed the target or clicked
  a different file after launch. The successful case clicked before selection.
- Separate OUTER PIF checks, not the inner PEHOST.PIF. With CONFIG.NT
  DOSONLY, deny/1772890382 rejected direct /z, DENIED.TXT contained BLOCKED
  and there was no host receipt. Without DOSONLY, pifok/1568027084 obtained
  a fresh host receipt. Both wrote AFTER.TXT with DOS 3.30 and both returned
  0xff to the observer. This outer PIF completion is unresolved. The negative
  case covers the loader gate, not a separate GUI DOSONLY session.

No evidence here for arbitrary aliases, names containing spaces, other
drives, pending guest writes as PE inputs, DOS re-entry during a host call
or the complete production return contract. Retain the existing NTDOS
profile. Keep the COM and DLL paired with this experimental PEHOOK16.

### Follow-up hashes and deltas

Join the adjacent C drive string literals in the diff to reproduce the
recorded source hash. They were separated only for document path hygiene.

~~~text
c6d54b9e43c9f902157e541c73c222ad026788f969169dbf056b04e7672c5af5 final/persist.inc
3ea0296765c7df14eb79d51a08081233e07092709db50fe809c6361aba8f393c fix203/VDMFAT.DLL
4a4239c2fa0894e0a6234293bba19e7cf24f61a42f7639e00ddc7c281269432e pe203/vdmboot.asm
ba1641a6528d4ce47e830359b49fa1b59b27f92118359acda5f878fd2aade307 pe203/vdmfat.c
dfeb63357d8ff80da0b5f2100b280ec73e25b67a28326430b4bd65933c7fd290 pe203/pehook16.asm
5fb806565ef9b028ff3e288922df91db7e4a9947646fca0be1c3015e3efa01a0 pe203/VDMBOOT.COM
89555e8bf7df3d69fcccf040b3fa09935f38f485cf32f289f62adfba662a249b pe203/VDMFAT.DLL
d940266ac95551ea9822d06ee55b271b7a647505c9acb90cff3a57dcc86df882 pe203/W203C/WINDOWS/PEHOOK16.EXE
f45f89465ed6fa1cc1140c253351d1e13bc2e3212a1668665bb49ec689c0f9c3 pe203/W203C/WINDOWS/PEHOST.PIF
~~~

~~~diff
--- a/vdmboot.asm
+++ b/vdmboot.asm
@@ -27,4 +27,11 @@
 cld
 rep movsb
+xor bp,bp
+xor si,si
+mov ax,5307h
+int 21h
+jc .restricted
+mov [dosonly],al
+.restricted:
 mov ax,5803h
 mov bx,1
@@ -93,6 +100,46 @@
 cmp ax,0c000h
 jb bad
-cmp dword [es:bx-4],'DB37'
-jne bad
+cmp dword [es:bx-4],'DB38'
+jne bad
+cmp cx,8
+jb .local
+cmp byte [si],'/'
+jne bad
+mov al,[si+1]
+or al,20h
+cmp al,'z'
+jne bad
+cmp byte [es:bx-5],0
+jne bad
+cmp byte [si+2],' '
+jne bad
+add si,3
+sub cx,3
+push word [es:handle]
+push ds
+pop es
+mov di,root
+cld
+rep movsb
+mov word [req],3
+pop ax
+mov si,req
+db 0c4h,0c4h,58h,2
+cmp word [req+14],0
+jne bad
+mov si,root
+mov es,[2ch]
+push dword -1
+push dword -1
+push dword -1
+mov bp,sp
+mov al,[root]
+sub al,'A'
+xor ah,ah
+db 0c4h,0c4h,54h,8
+jc bad
+mov ah,4ch
+int 21h
+.local:
 cmp cx,4
 jne .mouse
@@ -448,5 +495,6 @@
 clc
 retf 2
-db 'DB37'
+dosonly db 1
+db 'DB38'
 finish:
 cmp ax,3701h
--- a/vdmfat.c
+++ b/vdmfat.c
@@ -43,4 +43,24 @@
   return;
  }
+ if(r->kind==3 && dir!=INVALID_HANDLE_VALUE){
+  char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
+  if(!arg||!memchr(arg,0,128)||_strnicmp(arg,"C" ":\\",3))return;
+  WCHAR rel[128],full[MAX_PATH]; BOOL lossy;
+  int count=MultiByteToWideChar(CP_OEMCP,0,arg+3,-1,rel,128);
+  if(count<=5||_wcsicmp(rel+count-5,L".EXE"))return;
+  for(unsigned n=1;n<v->node_count;n++){
+   NODE *f=&v->nodes[n];
+   if(!f->live||(f->attrs&16)||_wcsicmp(f->path,rel))continue;
+   HANDLE h=open_relative(dir,f->path,GENERIC_READ);
+   if(h==INVALID_HANDLE_VALUE)return;
+   DWORD len=GetFinalPathNameByHandleW(h,full,MAX_PATH,0);
+   CloseHandle(h);
+   if(len<7||len>=MAX_PATH||full[5]!=':'||wcschr(full,' '))return;
+   int size=WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,full+4,-1,arg,124,NULL,&lossy);
+   if(size&&!lossy){arg[size-1]=13;r->status=0;}
+   return;
+  }
+  return;
+ }
  if(r->kind==2){
   FILE *log=fopen("O:/tmp/n64/DBT38/result.log","a");
--- a/pehook16.asm
+++ b/pehook16.asm
@@ -186,4 +186,14 @@
     cmp ax,2
     jne .no
+    mov ax,3560h
+    call dos
+    mov ax,es
+    cmp ax,0c000h
+    jb .ntdos
+    cmp dword [es:bx-4],'DB38'
+    jne .ntdos
+    mov al,[es:bx-5]
+    jmp .policy
+.ntdos:
     xor bp,bp
     xor si,si
@@ -191,4 +201,5 @@
     call dos
     jc .no
+.policy:
     test al,al
     jnz .no
~~~

~~~c
#include <windows.h>
int WINAPI WinMain(HINSTANCE i,HINSTANCE p,LPSTR a,int n){
 char path[MAX_PATH];GetModuleFileNameA(NULL,path,MAX_PATH);
 lstrcpyA(strrchr(path,'\x5c')+1,"proof.receipt");
 HANDLE h=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
 if(h==INVALID_HANDLE_VALUE)return 9;
 DWORD done;WriteFile(h,"OK",2,&done,NULL);CloseHandle(h);return 0;
}
~~~
