# DBT41 - Windows 95 from a DOS 7.0 directory

[Queued proposal](../../proposals/proposal-directory-dos-boot-001.md).
Experimental boot proof only. This specific build selects the DOS 7 entry,
not a universal loader. Keep [DBT40](directory-dos-boot-dbt40.md) for 6.22.
No edits to the worker, NTDOS, Microsoft kernels or project drivers.

## Inputs and boundaries

Use private short-name copies. The original owner-provided 95 installation
was used offline to recover loose files, not as a run-time disk. The IO.SYS
in W95C matches the archived retail kernel. W95C has the NT command interpreter
(50620 bytes). Use its original 95 counterpart (93272 bytes) at root and in
WINDOWS. Recover WINDOWS and PROGRA~1 from the installed FAT16 file tree,
including the matching hives, preserving short names and FAT last-write
timestamps. Do not reuse the NTDOS PATCH profile. Create TEMP. No dependency
on an image, mounted drive, ntvdm64.ini, external DOS or Windows patches
at boot. This proves running an existing installation, not clean setup.

The retail loader reads four IO.SYS sectors, checks the MZ and BJ signatures
and enters 0070:0200. This experiment supplies the stack, diskette table
pointer and BPB data-sector parameter directly for the known kernel. Its
geometry is 256 cylinders, 16 heads, 63 sectors, partition LBA 63, FAT16,
126 sectors per FAT, first data LBA 348, 16 sectors per cluster. CP936
selection is experimental. No VFAT long-name identity or full writeback claim.

Use the DBT40 scratch build commands after applying the deltas below.
Keep VDMBOOT.COM beside VDMFAT.DLL. Run
`run16 --id=<fresh-id> VDMBOOT.COM <private-root>`
using the separate D36 runtime. No standard input commands required. Keep
BootGUI=0, Logo=0 and BootDelay=0 in MSDOS.SYS with the original guest
Windows paths. Use the guest text files below with CRLF. Set display.drv
in [boot] to vga.drv, omit the old permanent swap settings PagingFile and
MinPagingFileSize. The only project driver is the released MOUSE.DRV
under WINDOWS/SYSTEM. Keep the original Microsoft HIMEM and IFSHLP.
Do not include INSIGNIA.386, MLTITASK.386 or any W9X add-on in this profile.

## Evidence

- 1812882368 and 1302783870 showed Windows 95 version 4.00.950 with VER.
  Explicit HIMEM /MACHINE:1 and DOS=NOAUTO produced working XMS and HMA.
- 1700385477 (automatic GUI) and 1474140418 (plain WIN) stopped at Windows
  protection error with ESDI_506.PDR last observed. 1264658396 with WIN /D:F
  and the pair of project 386 drivers restarted before Explorer. Their joint
  removal reached the desktop; neither individual driver is proven causal.
- 1533967819 safe mode reported DDEML.DLL replacement despite identical
  backup bytes. Restoring original FAT timestamps removed that warning in
  1157048556. Safe mode launched Explorer. The trailing /B in that diagnostic
  was treated as a program, not used for the final test.
- 1211832398 started the normal shell via WIN /D:F (not /D:M), with
  EXPLORER.EXE reads and a Chinese Welcome window. No 386 add-ons.
- 1113647427 used the final non-tracing DLL and AUTOEXEC below with no
  observer-injected command. Welcome visible by sample 30 s. Enter at
  sample 36 s closed it; desktop, icons and taskbar visible at 42 s.
  Observer ignored COM1, COM2 and COM4 warnings and ended the running
  desktop at its timeout. This is not a clean shutdown receipt. Manual
  use can encounter these prompts. No installer, paging stress, non-C
  redirector, mouse motion, nested DOS VM or persistent shutdown acceptance.
  The ASCII-only DBT40 writeback is not suitable for this Chinese directory.
  Run only against isolated disposable copies.

## SHA256 of local evidence and inputs

- C/IO.SYS 325695a4b4022a6fb373263d41e51f8ca0947f449dba61741eafaabc8ad34673
- C/COMMAND.COM 4f3104c0123b83c69b27d9d9e7cd95bb67056e8d4210b10906f90f2d8e37b25f
- C/WINDOWS/WIN.COM 56423f6c7328b3b587e400c4ab57e8fac1c6a943563d96e04f9886a9d6d0cfcd
- C/WINDOWS/SYSTEM/VMM32.VXD 663ea19159b25ef1aa35ca29af0f44a975cf7cc97ef8778c283b166dd2fee3e9
- C/WINDOWS/SYSTEM/KRNL386.EXE 8dc06dd276b72a5c69558c649cfeb342398a4b05966d45bbb5ca33d1b8be8a73
- C/WINDOWS/SYSTEM/MOUSE.DRV 372f1e240cd309ad5e7526685237f472149c94894a4237ffc43e1f01e8c304b6
- C/WINDOWS/SYSTEM.INI 83dc48682d53f384db13abd166ebf54436e0f2b2b717618e88f6c8c648dd289e
- VDMBOOT.COM ef321173355c0166df04f33dd8017e83c348ab7bd3ea48e22251d3b52a646a05
- VDMFAT.DLL b73b2c0c475de847b4187c55c7a4fe3afef331af9a3ada7c46868e8efad64ce5
- 1113647427-30c.bmp 8f0f6fe456cc2c5ecc2312191a139d77541a0a8134424f41e2a3f2c3f15d34d8
- 1113647427-42c.bmp 3391861533d8ab3e75352c34fc0e9ef3520cc7a56b8773730119857cf65b09e6

## Experimental changes relative to DBT40

Replace @C@ with the drive letter C and a colon. Restore empty context
lines when applying a unified diff with tools that require the prefix.

### vdmboot.asm

```diff
--- a/vdmboot.asm
+++ b/vdmboot.asm
@@ -316,27 +316,35 @@
 mov dx,0180h
 int 13h
 jc abort
-mov bx,500h
-mov ax,201h
-mov cx,19
-mov dx,0280h
-int 13h
-jc abort
 mov bx,700h
-mov ax,203h
-mov cx,51
-mov dx,0280h
+mov ax,204h
+mov cx,34
+mov dx,0580h
 int 13h
 jc abort
 xor ax,ax
 mov ss,ax
-mov sp,7c00h
-mov bx,176
-mov cx,0f800h
+mov sp,7bfch
+lds si,[78h]
+push ds
+push si
+push ss
+push word 78h
+mov di,522h
+mov cx,11
+cld
+rep movsb
+mov ds,ax
+mov word [78h],522h
+mov [7ah],ax
+mov byte [52bh],15
+mov byte [526h],63
+mov bp,7c00h
+mov dword [bp-4],348
+mov di,2
 mov dx,80h
-lds si,[78h]
 sti
-jmp 70h:0
+jmp 70h:200h
 clock:
 cmp ah,4
 jne .time
@@ -546,13 +554,13 @@
 stc
 retf 2
 .geom:
-mov cx,7f3fh
+mov cx,0ff3fh
 mov dx,0f01h
 jmp .ok
 .size:
 mov ah,3
-mov cx,1
-mov dx,63488
+mov cx,3
+mov dx,61440
 clc
 retf 2
 dosonly db 1
```

### w9xfat.c

```diff
--- a/w9xfat.c
+++ b/w9xfat.c
@@ -11,12 +11,12 @@
 #include <winternl.h>
 #define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
 #define NFILES 8192
-#define CLUSTERS 8055
+#define CLUSTERS 16108
 #define SPC 16
 #define PART 63
-#define ROOT 81
-#define DATA 113
-#define TOTAL 128961
+#define ROOT 253
+#define DATA 285
+#define TOTAL 257985
 #define CLUSTER_BYTES (SPC * 512u)
 #pragma pack(push, 1)
 typedef struct
@@ -94,7 +94,7 @@
     const char *dot;
     size_t a, b, i;
     BOOL substituted = FALSE;
-    if (!WideCharToMultiByte(CP_OEMCP, WC_NO_BEST_FIT_CHARS, wide, -1, name, sizeof(name), NULL,
+    if (!WideCharToMultiByte(936, WC_NO_BEST_FIT_CHARS, wide, -1, name, sizeof(name), NULL,
                              &substituted) ||
         substituted)
         return FALSE;
@@ -105,7 +105,7 @@
         return FALSE;
     for (i = 0; name[i]; i++)
     {
-        if (IsDBCSLeadByteEx(CP_OEMCP, (BYTE)name[i]))
+        if (IsDBCSLeadByteEx(936, (BYTE)name[i]))
         {
             if (!name[i + 1])
                 return FALSE;
@@ -441,7 +441,7 @@
     }
     if (relative < ROOT)
     {
-        DWORD at = (relative - 1) % 40 * 256;
+        DWORD at = (relative - 1) % 126 * 256;
         unsigned k;
         for (k = 0; k < 256; k++)
             if (at + k < CLUSTERS)
@@ -585,7 +585,7 @@
         v->mbr[450] = 6;
         v->mbr[451] = 15;
         v->mbr[452] = 63;
-        v->mbr[453] = 127;
+        v->mbr[453] = 255;
         dword(v->mbr + 454, PART);
         dword(v->mbr + 458, TOTAL);
         word(v->mbr + 510, 0xaa55);
@@ -599,7 +599,7 @@
         v->vbr[16] = 2;
         word(v->vbr + 17, 512);
         v->vbr[21] = 0xf8;
-        word(v->vbr + 22, 40);
+        word(v->vbr + 22, 126);
         word(v->vbr + 24, 63);
         word(v->vbr + 26, 16);
         dword(v->vbr + 28, PART);
```

### persist.inc

```diff
--- a/persist.inc
+++ b/persist.inc
@@ -91,9 +91,9 @@
 }
 static BOOL save_changes(VOLUME *v,FILE *log){
  if(!dirty)return TRUE;
- for(unsigned i=0;i<40;i++){
+ for(unsigned i=0;i<126;i++){
   BYTE a[512],b[512];
-  if(!fetch(v,PART+1+i,a)||!fetch(v,PART+41+i,b)||memcmp(a,b,512)){fprintf(log,"fat %u\n",i);return FALSE;}
+  if(!fetch(v,PART+1+i,a)||!fetch(v,PART+127+i,b)||memcmp(a,b,512)){fprintf(log,"fat %u\n",i);return FALSE;}
   for(unsigned k=0;k<256&&256*i+k<CLUSTERS;k++)links[256*i+k]=u16(a+2*k);
  }
  WCHAR stage[MAX_PATH];
```

### C/CONFIG.SYS

```bat
DOS=NOAUTO
DEVICE=@C@\WINDOWS\HIMEM.SYS /MACHINE:1 /VERBOSE
DEVICE=@C@\WINDOWS\IFSHLP.SYS
FILES=40
BUFFERS=10
```

### C/AUTOEXEC.BAT

```bat
@echo off
set TEMP=@C@\TEMP
path @C@\;@C@\WINDOWS;@C@\WINDOWS\COMMAND
ver
prompt $p$g
@C@\WINDOWS\WIN.COM /D:F
```
