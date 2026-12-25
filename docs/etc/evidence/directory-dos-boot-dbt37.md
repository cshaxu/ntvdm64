# DBT37 - MS-DOS 6.22 directory boot handoff

[Candidate and acceptance matrix](../../proposals/proposal-directory-dos-boot-001.md).
Question: can an add-on replace the running NTDOS kernel, preserve conventional
memory, shadow C: and still reach other host drives through existing services?

**Observed for DOS 6.22 in isolation.** DBT35 used partial in-memory media.
DBT36 booted a directory with a 192 KiB limit and lower DOS restoration.
DBT37 supersedes both for future work. No Windows installation, protected
mode, persistence or other DOS kernel has passed this design yet.

The [DBT38 successor](directory-dos-boot-dbt38.md) records a separate 3.30 build.
Current reproduction names are VDMBOOT.COM and vdmboot.asm. The inventory,
raw observer excerpts and archived scripts retain the names at capture time.

## Inputs and reproduction

This document preserves experimental code as text, outside product and test
builds. Drive labels in the archived commands, excerpts and listings are reversible
placeholders. Restore @A@, @C@, @c@ and @O@ to the enclosed letter followed
by a colon, preserving case, before comparing hashes. For a new fixture
replace the resulting historical paths with the chosen local paths.
Extract each named source block to fresh scratch only. Use the
SHA-256 column for the original bytes and the LF column for comparison after
Markdown extraction. Keep DOS text files CRLF. No guest binary is embedded.
The repository revision below identifies the checkout at archival time.
The host package is identified separately by file hashes.

1. Historical layout: siblings `O:\tmp\n64\DBT37` (loader, VDD and observer
   scripts) and `D36` (isolated unmodified host package with SYSTEM32 and
   no ntvdm64.ini). The guest used `@O@\DOS622`. Recreate owned fixtures
   under current test governance. Never overwrite an installation. Original
   loose DOS files came from the owner's ms-dos-rebuilt v6.22 reference
   targets. Supply authorized matching inputs separately. Preserve the
   original kernel files. Only the experimental root got the listed startup
   configuration, HOST, END and probes.
2. Assemble below in scratch with NASM and the x86 MinGW compiler. Supply the
   absolute include directory for the pinned [W9XFAT source](../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c).
   This is the original experiment recipe, not a production build entry.

~~~text
nasm -f bin vdmboot.asm -o VDMBOOT.COM
nasm -f bin host.asm -o HOST.COM
nasm -f bin end.asm -o END.COM
nasm -f bin scan.asm -o DSCAN37.COM
i686-w64-mingw32-gcc -Os -shared -static-libgcc -Wl,--kill-at -I <w9xfat/dll> vdmfat.c -o VDMFAT.DLL
~~~

3. Put VDMBOOT.COM and VDMFAT.DLL together. Put HOST.COM, END.COM,
   DSCAN37.COM and guest fixtures beside the DOS files. The last check
   also reads the loader directory's PROOF.TXT and SUB37 files captured
   below. Adapt all scratch literals together, including the observer,
   batch paths and command scripts. Use the existing console-startup-observer
   on an isolated desktop, a fresh service instance and no unrelated
   workers. The historical launcher does not enforce worker exclusivity.
   Other drives are **live and writable**. Use only owned test paths.
4. Run `run16 --id=<fresh-decimal-id> VDMBOOT.COM @O@\DOS622`. Wait for
   `@C@\>`, run `DBT37` and `DSCAN37`, then `END`. Check both output and
   process status. The preserved check.py expects fixtures from the copy run.
   The copy and mutation scripts are separate historical inputs. Review and
   restage each on clean disposable paths before use. Never replay a batch
   that changes drive or directory without verifying its destination.
   Run evidence includes selected output and the first four observer fields.

## Mechanism and limits

- VDMBOOT requests 400h paragraphs of UMB, relocates, clears 00500h through
  9FFFFh and replaces selected vectors. It prepares the BPB at 7C00h, root
  data at 0500h and three IO.SYS sectors at 0700h, entering 0070:0000.
  Fixed CHS, register values, BIOS stubs, RTC and US keyboard are experimental.
  DBT36 hit divide overflow after DIR when keyboard polling advanced the
  clock. Keep tick accounting independent of input and test midnight.
- VDMFAT includes W9XFAT in one translation unit, opens the selected root,
  seeds the two system files and builds a FAT16 view. Directory metadata
  comes from mount time. Data reads use host files. Only 128 distinct
  512-byte sectors can be shadowed in memory and **all C: writes disappear
  on exit**. Reported free space is not write capacity. Never install on
  this build. Other letters come from GetLogicalDrives minus C.
- HOST.COM is invoked by AUTOEXEC. It checks INT 12h, allocates the largest
  DOS block (at least 512 KiB), checks that it ends at A000h and writes
  and reads one word at 9FFF:0000. This proves the upper boundary, not
  640 KiB free for programs. HOST passes the list of lists and SDA to
  resident INT 60h. The INT 2Fh redirector uses DOS 6.22 CDS and SFT
  layouts. Do not assume other versions share them.
- [DEM dispatch](../../../src/mvdm-host/dos/dem/demdisp.c) writes the hard
  error packet on entry. Rebind it and the DTA, PSP and error pointers
  using 50h/32h and 50h/1Bh. The dummy SFT is insufficient for general
  DOS/WOW services. Review [NTDOS initialization](../../../src/mvdm-guest/dos/v86/doskrnl/dos/msinit.asm),
  [file](../../../src/mvdm-guest/dos/v86/doskrnl/dos/file.asm) and
  [handle](../../../src/mvdm-guest/dos/v86/doskrnl/dos/handle.asm) contracts.
  Before attempting LFN audit 50h/4Ah, 50h/49h and every cached pointer in
  [DEM LFN](../../../src/mvdm-host/dos/dem/demlfn.c). No complete LFN path
  was tested. Reference [redirector extended open](https://fd.lod.bz/rbil/interrup/network/2f112e.html)
  and [DOS SDA](https://fd.lod.bz/rbil/interrup/dos_kernel/215d0b.html).
- During debugging TYPE needed 112Eh. COPY to O: initially failed when
  probing a missing destination as a directory. Returning path error 3
  for that probe and delegating 1123h to DOS allowed both copy directions.
  Their individual effects were not isolated. Review error mapping, CDS
  bounds, sharing, SFT close counts, search lifetime, time and attribute
  preservation, wildcards, locks and multi-process use.
- END requests VDDTerminateVDM. No NTDOS return. INT 18h/19h and boot
  abort currently terminate too. A zero exit alone does not prove boot,
  clean shutdown or reboot. HOST also exits zero on its error path.

## Results

- 1453605427: final interactive marker-based check, version, high memory,
  separate C: and O: sentinel contents, relative directory and exit.
- 1550791430: DSCAN37 prints + for free-space query and * for first root
  entry. C, D, G, O, Z passed both. Host probes of E, X and Y returned
  0x80310000 (FVE_E_LOCKED_VOLUME). A and B were not probed. Only O was
  exercised for host mutations.
- 1662911401: two COPY directions. BACK37.TXT matched the C: proof hash.
  1482951394: later launch, volatile copy absent, directory create, rename,
  read, delete and removal. The assertions also checked absence of TEST37
  on the host. The @C@\WINDOWS check is a smoke test only. The evidence
  does not establish full C: isolation or all file semantics.
- 1131697141: DBT36 still entered and exited with the updated guest helpers.
  This historical check used a different loader.

## Inventory

Checkout at capture: 646a321626e5451871f0a9db7dd365170f9c2e82.

| Input or output | Bytes | SHA-256 | LF SHA-256 (listings) |
| --- | ---: | --- | --- |
| DBT37/bootdos.asm | 6769 | 2891587a5a5a1cac624b3a07e9912ca67c038575bbfefbca2ab7e404ebfee5b2 | fadba868ab2828d4dcd6330a46de3464d3e90c6fb9ba7c1a4f0f28582a880202 |
| DBT37/drives.inc | 5871 | 5c6be2de8700adfe58b186bdc537a9b34893082065f8d59135f729b27867830f | 1fefb993c30b809fc3dcd75cb6d6c76c39a17d501829815d1107b0d34030107f |
| DBT37/vdmfat.c | 2809 | fc5d21de082684878651bdbbaa90243bcfee3adbc09ab1f76cc5c4e13950951c | 340b76e534b052e1c791d7e528fe30a320cbac01c59d64c566c516c099aabd9f |
| DBT37/host.asm | 805 | 454acc627728dfd081df685f40ddb52040786281a94aaf8468e3aeb92dcee35b | 44222829c48d44ebe1f5d0cc97a69d8682e83d8ce0688366134d503e79d911b9 |
| DBT37/end.asm | 246 | a29dc5f43c1dc979207c3e38e9af26b37515eabc7971775919c2912d5924a024 | 29a619147c62fcaa2bba479b2e6e48c7c742eb0770a44d47dca4246e4d033892 |
| DBT37/scan.asm | 414 | cfa795034bc6fa0eaf270106c80dc70de16a16d7ac21d6b6093a7b78de87c26a | a4d33fdb10813765e6d73fc89a65b8a627cb92ee395d3fb58667f4dc8b924849 |
| DBT37/START.CMD | 161 | e11f57f737130068f8ccd2d37aebd5d5f8864d6a2bab95d0aa6f3b985e890a48 | f27fab25a51e240cb3ff8e737316fdb8475724994c91975338e38499e460c80a |
| DBT37/check.py | 1375 | e1f3b24bd4593636a61e37e538bd544a1690777327c62af85e7b13ce30d4635c | 8a8b385e58cc9bbfae1795d214efa68e60488b048091aa1b22616be28d105457 |
| DBT37/scan.py | 1095 | 655aa82a03b9de3202e2225d7e2409097b9376e40081a885fe94542c92ec3076 | 98f0b7330f7158629f65a6d87d399dac37d40a480f3a8aa9e6a37d80f0812864 |
| DBT37/proof.txt | 15 | 2c62a357464f4f1f7ebee3ac35f73b4e3294da564f6a34552f96ced91aa5bccf | d32caddbc9d909dc3008e556ee635d9c892de75b0960419625de9589aaefc065 |
| DBT37/sub37/MOVED.TXT | 10 | d6b86f2f2cc6142e4f110288ec23a0168450134c42f66c149c8a9324a0b83bb7 | 256d76cf488efd65f289e55a2a60cfc75d11b2328c75512fb57f38b336303a49 |
| DBT37/sub37/FROMC.TXT | 20 | 2373a8ad73d5f1ebced0156a3b2937e18abc375c9ce46c9c70b2ab41189c638c | 2a4ea972a65276fd4e71fc762971af0aba1341b4270991f61137bc4a2b58237b |
| DBT37/sub37/BACK37.TXT | 20 | 2373a8ad73d5f1ebced0156a3b2937e18abc375c9ce46c9c70b2ab41189c638c | 2a4ea972a65276fd4e71fc762971af0aba1341b4270991f61137bc4a2b58237b |
| DOS622/CONFIG.SYS | 34 | 6081a9dba8be6821763650e7dd794a7bfd2ff22a9538672c65916de4523069a6 | 3877dedb94a9b684e5d7db9dd8b2769a375a3cf9cc7cf92e5157f2794ba5e603 |
| DOS622/AUTOEXEC.BAT | 47 | b59beabc843d5e25a14f51b4b21c7c3c0b9453cf3e7de940f61c659f6872ae66 | 42afccaba4ec8299e0e65958fa28dbcabe48a78a28ff762d4b8ccf7d81a95cef |
| DOS622/DBT37.BAT | 107 | f3b43415565d42b175d3575aeb7aabea175dcb8662d79c58046bf72f55f01f86 | e94a5cd58c874eb40362fcda009287c94bca4df5f2b5f18b5472079a2eec0570 |
| DOS622/PROOF.TXT | 20 | 2373a8ad73d5f1ebced0156a3b2937e18abc375c9ce46c9c70b2ab41189c638c | 2a4ea972a65276fd4e71fc762971af0aba1341b4270991f61137bc4a2b58237b |
| DBT37/copy.bat | 219 | eb497be61468dea07b4ac67bb78bdef8de886d422911548786414fc910dbec35 | 52fb3f84966c3df8a00398cfc158c8acd69e1acc3168c4955d30f425d06e84e9 |
| DBT37/tested-batch.txt | 281 | 0692177c170e39a75b9820abe4dd7360cdea30b298313571b610d40c320671e9 | 174a876a44f21de4c871f1efa167b5f1539899baa543194b7cdf0229f42e5f76 |
| DOS622/IO.SYS | 40774 | e443d6fb7303cd341d59a260262ae2aa20029a54d8e8daac83c1d4efa9042d75 | - |
| DOS622/MSDOS.SYS | 38138 | 6db133420bf04ddbafe310a720fab934db3e7dc9f5a53fc6692d5a01cbbc0d4e | - |
| DOS622/COMMAND.COM | 54645 | 65fa71b0a34e91feffc31297fb5e24d40767c72fb513e46aaac721bda7836110 | - |
| DOS622/HOST.COM | 193 | f0b24af423beabc5bb8252c4ee9da29b0a84fcc8414279cf459cdb0d8697d46e | - |
| DOS622/END.COM | 51 | c946352424153f501dc4c433c9b149372913002919ab562d8fb7b06428bcea9c | - |
| DOS622/DSCAN37.COM | 82 | b9284a87d4220d9c5240d035d2a233256300feed45f5deb6aeeef920ef75acba | - |
| DBT37/BOOTDOS.COM | 3307 | 67d628578eb1731531cc9ff16447d8d4137b965a151d83f7c5c30669b22fce2b | - |
| DBT37/VDMFAT.DLL | 60198 | 3249bdb7cde87289dd0c66d74055d0337a9c8424c053a04cd97198672132b254 | - |
| D36/SYSTEM32/run16.exe | 211456 | 29393fd1c7ab40c7a899242c5ad042cc632972095d5961705c851212edfaf799 | - |
| D36/SYSTEM32/ntvdm.exe | 2008576 | 9f728a10ac0eb8c544b244551e8984de284c96fcd49ea927d56e8911d5bc051c | - |
| D36/SYSTEM32/ntdos.sys | 27866 | 66cdd0ab42e21058926a946ded7f19e080404dd703f801b4003deafeac93be85 | - |
| D36/SYSTEM32/ntio.sys | 33840 | 560532c538bbcef4dda5fff0f9146e906f7adc3af5765d342a6df080edb58f02 | - |
| D36/SYSTEM32/config.nt | 2577 | ebc37f53e865370b569fa2d6e7f864fbacb625b0033e91215d1ac8cbe30e715f | - |
| D36/SYSTEM32/autoexec.nt | 1688 | 730f91694eeaa5043e6bf4e999f6cc4324cce87799fa35daa037d50827fa5193 | - |
| W9XFAT/w9xfat.c | 24985 | 9f24e2bff71b8e746d247164282a85a8835d1d98403d20c295d979309bcaed73 | - |

## Observer excerpts

### Run 1453605427

~~~text
O:\tmp\n64\D36\SYSTEM32\run16.exe --id=1453605427 BOOTDOS.COM @O@\DOS622
container=console-owning-nondebug
pid=15432
result=exited
exit=0x00000000
# buffer=120,9001 viewport=0,0,119,29
[0] Starting MS-DOS...
[2] DOS622 READY
[4] MS-DOS Version 6.22
[6] 640K / 9FFF:0000 RAM OK / HOST ready
[8] @C@\>
[9] @C@\>dbt37
[10] HOST-DIRECTORY-622
[11] REAL-O-DEM-37
[13]  Volume in drive O is code
[14]  Directory of O:\TMP\N64\DBT37\SUB37
[16] BACK37   TXT            20 12-22-26  11:29p
[17] FROMC    TXT            20 12-22-26  11:28p
[18] MOVED    TXT            10 12-22-26  11:27p
[19]         3 file(s)             50 bytes
[20]                    1,023,932,928 bytes free
[21] @C@\>end
~~~

### Run 1550791430

~~~text
O:\tmp\n64\D36\SYSTEM32\run16.exe --id=1550791430 BOOTDOS.COM @O@\DOS622
container=console-owning-nondebug
pid=11476
result=exited
exit=0x00000000
# buffer=120,9001 viewport=0,0,119,29
[0] Starting MS-DOS...
[2] DOS622 READY
[4] MS-DOS Version 6.22
[6] 640K / 9FFF:0000 RAM OK / HOST ready
[8] @C@\>
[9] @C@\>dscan37
[10] C+* D+* E F G+* H I J K L M N O+* P Q R S T U V W X Y Z+*
[11] @C@\>end
~~~

### Run 1662911401

~~~text
O:\tmp\n64\D36\SYSTEM32\run16.exe --id=1662911401 BOOTDOS.COM @O@\DOS622
container=console-owning-nondebug
pid=2064
result=exited
exit=0x00000000
# buffer=120,9001 viewport=0,0,119,29
[0] Starting MS-DOS...
[2] DOS622 READY
[4] MS-DOS Version 6.22
[6] 640K / 9FFF:0000 RAM OK / HOST ready
[8] @C@\>
[9] @C@\>dbt37
[10] REAL-O-DEM-37
[11]         1 file(s) copied
[12] WRITE-37
[13]         1 file(s) copied
[14] HOST-DIRECTORY-622
[16]  Volume in drive O is code
[17]  Directory of O:\TMP\N64\DBT37\SUB37
[19] BACK37   TXT            20 12-22-26  11:29p
[20] FROMC    TXT            20 12-22-26  11:28p
[21] MOVED    TXT            10 12-22-26  11:27p
[22]         3 file(s)             50 bytes
[23]                    1,023,932,928 bytes free
[24] @C@\>end
~~~

### Run 1482951394

~~~text
O:\tmp\n64\D36\SYSTEM32\run16.exe --id=1482951394 BOOTDOS.COM @O@\DOS622
container=console-owning-nondebug
pid=23632
result=exited
exit=0x00000000
# buffer=120,9001 viewport=0,0,119,29
[0] Starting MS-DOS...
[2] DOS622 READY
[4] MS-DOS Version 6.22
[6] 640K / 9FFF:0000 RAM OK / HOST ready
[8] @C@\>
[9] @C@\>dbt37
[10] HOST-DIRECTORY-622
[11] RENAME-PASS
[12] @C@\>end
~~~

### Run 1131697141

~~~text
O:\tmp\n64\D36\SYSTEM32\run16.exe --id=1131697141 VDMBOOT.COM @O@\DOS622
container=console-owning-nondebug
pid=21204
result=exited
exit=0x00000000
# buffer=120,9001 viewport=0,0,119,29
[0] Starting MS-DOS...
[2] DOS622 READY
[4] MS-DOS Version 6.22
[7] @C@\>
[8] @C@\>ver
[10] MS-DOS Version 6.22
[13] @C@\>type proof.txt
[14] HOST-DIRECTORY-622
[16] @C@\>end
~~~

## Experimental source and fixture listings

Each heading names its original file. DBT37/copy.bat and DBT37/tested-batch.txt were staged as DOS622/DBT37.BAT for their respective runs. Only extract listings to fresh scratch.

### DBT37/vdmboot.asm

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
mov cx,2
mov dx,0580h
int 13h
jc abort
mov bx,700h
mov ax,203h
mov cx,34
mov dx,0580h
int 13h
jc abort
xor ax,ax
mov ss,ax
mov sp,7c00h
mov bx,348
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
cmp word [cs:bootkeys],40
jae .real
inc word [cs:bootkeys]
xor ax,ax
retf 2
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
cmp bx,[1ch]
jne .get
sti
hlt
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
pop ax
pop ds
iret
disk:
cmp dl,80h
jne .err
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

.err:
mov ah,4
stc
retf 2
.geom:
mov cx,0ffffh
mov dx,0f01h
jmp .ok
.size:
mov ah,3
mov cx,0fh
mov dx,0c000h
clc
retf 2
db 'DB37'
finish:
cmp ax,3701h
je install
cmp ax,3700h
jne empty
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
bootkeys dw 0

video:
cmp ah,0fh
je .mode
cmp ah,3
je .pos
cmp ah,2
je .set
cmp ah,0eh
jne .out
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
.mode:
mov ax,5003h
xor bh,bh
iret
.pos:
push ds
push word 0
pop ds
mov dx,[450h]
mov cx,607h
pop ds
iret
.set:
push ds
push word 0
pop ds
mov [450h],dx
pop ds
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

### DBT37/drives.inc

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

### DBT37/vdmfat.c

~~~text
#define _WIN32_WINNT 0x0602
#ifndef OBJ_DONT_REPARSE
#define OBJ_DONT_REPARSE 0x1000
#endif
#include "w9xfat.c"

static HANDLE dir=INVALID_HANDLE_VALUE;
static UCHAR __cdecl single(UCHAR letter){return letter==2?DRIVE_FIXED:DRIVE_UNKNOWN;}
static struct {DWORD sector; BYTE data[512];} writes[128];
static unsigned used;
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
  for(j=0;j<used;j++)if(writes[j].sector==t.lba+i)break;
  if(t.write){
   if(j==128)return;
   if(j==used)writes[used++].sector=t.lba+i;
   memcpy(writes[j].data,data,512);
  }else if(j<used)memcpy(data,writes[j].data,512);
  else if(!read_sector(v,dir,t.lba+i,data))return;
 }
 r->status=0;
}
~~~

### DBT37/host.asm

~~~text
bits 16
org 100h
mov ax,3560h
int 21h
mov ax,es
cmp ax,0c000h
jb quit
cmp dword [es:bx-4],'DB37'
jne quit
mov ax,cs
mov ss,ax
mov sp,1000h
push cs
pop es
mov bx,100h
mov ah,4ah
int 21h
jc bad
int 12h
cmp ax,640
jne bad
mov bx,0ffffh
mov ah,48h
int 21h
cmp bx,8000h
jb bad
push bx
mov ah,48h
int 21h
jc bad
pop bx
mov es,ax
add ax,bx
cmp ax,0a000h
jne bad
dec ax
mov ds,ax
mov word [0],622h
cmp word [0],622h
push cs
pop ds
jne bad
mov ah,49h
int 21h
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
mov dx,ok
jmp show
bad:
mov dx,fail
show:
mov ah,9
int 21h
quit:
mov ax,4c00h
int 21h
ok db '640K / 9FFF:0000 RAM OK / HOST ready',13,10,'$'
fail db 'HOST failed',13,10,'$'
~~~

### DBT37/end.asm

~~~text
bits 16
org 100h
mov ax,3560h
int 21h
mov ax,es
cmp ax,0c000h
jb .old
cmp dword [es:bx-4],'DB37'
jne .bad
mov ax,3700h
int 60h
.old:
cmp ax,9a00h
jne .bad
cmp dword [es:bx-4],'DB36'
jne .bad
int 60h
.bad:
mov ax,4c01h
int 21h
~~~

### DBT37/scan.asm

~~~text
bits 16
org 100h
mov byte [path],'C'
.loop:
mov dl,[path]
mov ah,2
int 21h
mov dl,[path]
sub dl,'A'-1
mov ah,36h
int 21h
cmp ax,-1
je .find
mov dl,'+'
mov ah,02h
int 21h
.find:
mov ah,4eh
mov cx,37h
mov dx,path
int 21h
jc .skip
mov dl,'*'
mov ah,02h
int 21h
.skip:
mov dl,' '
mov ah,2
int 21h
inc byte [path]
cmp byte [path],'Z'
jbe .loop
mov ax,4c00h
int 21h
path db '@A@\*.*',0
~~~

### DBT37/START.CMD

~~~text
@echo off
setlocal
pushd "%~dp0" || exit /b 1
"..\D36\SYSTEM32\run16.exe" --id=1637%RANDOM% BOOTDOS.COM @O@\DOS622
set "rc=%errorlevel%"
popd
exit /b %rc%
~~~

### DBT37/check.py

~~~text
from pathlib import Path as P
import subprocess as sp,secrets,os
pkg=P('../D36').resolve()
assert not any(pkg.rglob('ntvdm64.ini'))
wd=P.cwd()
exe=P('O:/repos.hobby/ntvdm64/build/.ninja/fixtures-x64/console-startup-observer.exe')
n=str(secrets.randbelow(900000000)+1000000000)
report=wd/(n+'.txt')
print(n,flush=True)
cmd=[str(exe),str(pkg/'SYSTEM32/run16.exe'),str(wd),str(report),'--id='+n,'BOOTDOS.COM',r'@O@\DOS622','--observation-timeout-ms','11000','--observe-console-input-marker','@C@\\>','--observe-console-input-escaped',r'dbt37\rend\r']
env=dict(os.environ,MVDM_OBSERVER_PRIVATE_DESKTOP='1',MVDM_OBSERVER_OWN_JOB='1',MVDM_OBSERVER_SERIAL_NTVDM=str(pkg/'SYSTEM32/ntvdm.exe'))
r=sp.run(cmd,env=env,capture_output=True,timeout=27)
print(r.returncode,r.stderr[:300])
for f in wd.glob(n+'*.txt'):
 if f.name==n+'.txt.console.txt': print(f.name,f.read_bytes()[:1250])
 if 'timeout-live' in f.name:
  for l in f.read_text().splitlines():
   if 'dialog-static-' in l: print(bytes.fromhex(l.split('=')[1]).decode('utf-16-be'))

print(report.read_text().splitlines()[:5])


out=P(str(report)+'.console.txt').read_text()
assert 'exit=0x00000000' in report.read_text() and 'result=exited' in report.read_text()
assert all(x in out for x in ['MS-DOS Version 6.22','9FFF:0000 RAM OK','HOST-DIRECTORY-622','REAL-O-DEM-37','BACK37','MOVED'])
print('PASS')
~~~

### DBT37/scan.py

~~~text
from pathlib import Path as P
import subprocess as sp,secrets,os
pkg=P('../D36').resolve()
assert not any(pkg.rglob('ntvdm64.ini'))
wd=P.cwd()
exe=P('O:/repos.hobby/ntvdm64/build/.ninja/fixtures-x64/console-startup-observer.exe')
n=str(secrets.randbelow(900000000)+1000000000)
report=wd/(n+'.txt')
print(n,flush=True)
cmd=[str(exe),str(pkg/'SYSTEM32/run16.exe'),str(wd),str(report),'--id='+n,'BOOTDOS.COM',r'@O@\DOS622','--observation-timeout-ms','11000','--observe-console-input-marker','@C@\\>','--observe-console-input-escaped',r'dscan37\rend\r']
env=dict(os.environ,MVDM_OBSERVER_PRIVATE_DESKTOP='1',MVDM_OBSERVER_OWN_JOB='1',MVDM_OBSERVER_SERIAL_NTVDM=str(pkg/'SYSTEM32/ntvdm.exe'))
r=sp.run(cmd,env=env,capture_output=True,timeout=27)
print(r.returncode,r.stderr[:300])
for f in wd.glob(n+'*.txt'):
 if f.name==n+'.txt.console.txt': print(f.name,f.read_bytes()[:1250])
 if 'timeout-live' in f.name:
  for l in f.read_text().splitlines():
   if 'dialog-static-' in l: print(bytes.fromhex(l.split('=')[1]).decode('utf-16-be'))

print(report.read_text().splitlines()[:5])

~~~

### DBT37/proof.txt

~~~text
REAL-O-DEM-37
~~~

### DBT37/sub37/MOVED.TXT

~~~text
WRITE-37
~~~

### DBT37/sub37/FROMC.TXT

~~~text
HOST-DIRECTORY-622
~~~

### DBT37/sub37/BACK37.TXT

~~~text
HOST-DIRECTORY-622
~~~

### DOS622/CONFIG.SYS

~~~text
FILES=12
BUFFERS=4
LASTDRIVE=Z
~~~

### DOS622/AUTOEXEC.BAT

~~~text
@ECHO DOS622 READY
@VER
@PROMPT $P$G
@HOST
~~~

### DOS622/DBT37.BAT

~~~text
@echo off
type @c@\proof.txt
type o:\tmp\n64\dbt37\proof.txt
o:
cd \tmp\n64\dbt37\sub37
dir *.txt
c:
~~~

### DOS622/PROOF.TXT

~~~text
HOST-DIRECTORY-622
~~~

### DBT37/copy.bat

~~~text
@echo off
if exist @c@\windows\nul echo BAD-C
type o:\tmp\n64\dbt37\proof.txt
o:
cd \tmp\n64\dbt37\sub37
copy moved.txt @c@\fromo.txt
type @c@\fromo.txt
copy @c@\proof.txt back37.txt
type back37.txt
dir *.txt
c:
~~~

### DBT37/tested-batch.txt

~~~text
@echo off
if exist @c@\fromo.txt echo BAD-OVERLAY
if exist @c@\windows\nul echo BAD-C
type @c@\proof.txt
o:
cd \tmp\n64\dbt37
md test37
cd test37
echo RENAME-PASS>one.txt
ren one.txt two.txt
type two.txt
del two.txt
if exist two.txt echo BAD-DELETE
cd ..
rd test37
c:
~~~
