# DBT45 follow-up - redirected names and live boot volume

In listings and transcripts substitute the guest drive C: for {boot}
and the redirected test drive O: for {host} before reconstruction.

[Proposal](../../proposals/proposal-directory-dos-boot-001.md) and
[base listings](directory-dos-boot-dbt45.md). Isolated experiments only.
No changes to NTVDM, NTDOS, INSIGNIA or MLTITASK. Preserve the base
configuration. For this fixture O is the only redirector drive enabled.

- R21 validated rename both ways and returned 255 for a redirected
  component via the protected-mode 71A0 request. The feature advertisement
  is experimental. It is not proof of every long-name operation.
- R22 reported guest ANSI and OEM 936. On a 1252/437 host it created
  测试 22.txt, read back DBT45, renamed it 中文 22.txt, queried attributes
  and found its exact name. The host independently read the five bytes.
  ASCII opens use DEM. For non-ASCII names convert at the VDD boundary,
  open wide and return the existing DEM handle layout. The normal I/O
  and close path remains in DEM. The fixture assumes 936 and includes
  restricted test paths. Do not generalize that to other guests.
- R23 1791166652 reported DOS VM IDs 0002 and 0003. The two batches each
  waited for the other VM receipt, then reported their separate O drive
  directories ending VA and VB. Chinese deletion succeeded. Win95 reached
  the safe power-off screen at 50 seconds. The C file was visible on the
  host before termination, without /end or a sibling export.
- R24 1382969943 booted a new process over that same host directory with
  FAT16, 1024 cylinders, 32 heads, 63 sectors and 64 sectors/cluster.
  Both the C file and Chinese O file were opened with OPEN_EXISTING and
  verified. Three entries were enumerated. VM ownership was added for
  searches. This test did not exercise a search handle across VM teardown.
- The observer deadline closes the job. Safe power-off does not establish
  natural process completion. DBT42 is still the separate MS-DOS mode
  receipt. No claim of full cross-VM or alias isolation, real-time
  external namespace refresh, interruption recovery or general PE dispatch.

## Receipts

R22

~~~text
type=4
{boot}\=255
flags=16390
FAT
{host}\=255
flags=16386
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
source=0
move=0
back=0
cn=0
cnmove=0
cnattr=0
cnfound=1
cp=936
oem=936
explorer=9406
~~~

R23

~~~text
vmA=9598
vmB=8950
persist=0
write=0
remove=0
~~~

R24

~~~text
ver=3221225476
{boot}\=255
flags=16390
FAT
{host}\=255
flags=16386
FAT
cold=0
coldCN=0
again=0
found=3
~~~

### VA.bat

```c
@echo off
O:
cd {host}\TMP\N64\DBT45\VA
{boot}\VMID.COM>{host}\TMP\N64\DBT45\VA\R23.TXT
:wait
if exist {host}\TMP\N64\DBT45\VB\R23.TXT goto ready
choice /c:y /t:y,1
goto wait
:ready
cd >{host}\TMP\N64\DBT45\VA\S23.TXT
choice /c:y /t:y,3
exit
```

### VB.bat

```c
@echo off
O:
cd {host}\TMP\N64\DBT45\VB
{boot}\VMID.COM>{host}\TMP\N64\DBT45\VB\R23.TXT
:wait
if exist {host}\TMP\N64\DBT45\VA\R23.TXT goto ready
choice /c:y /t:y,1
goto wait
:ready
cd >{host}\TMP\N64\DBT45\VB\S23.TXT
choice /c:y /t:y,3
exit
```

### vmid.asm

```asm
bits 16
org 100h
mov ax,1683h
int 2fh
mov di,hex+3
mov cx,4
next:
mov al,bl
and al,15
add al,48
cmp al,57
jbe short emit
add al,7
emit:
mov [di],al
dec di
shr bx,4
loop next
mov dx,hex
mov ah,9
int 21h
mov ax,4c00h
int 21h
hex db '0000',13,10,'$'
```

### probe22.c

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
 file(O "Alpha rename 21.txt","source");
 note("move",MoveFileA(O "Alpha rename 21.txt",O "Beta rename 21.txt")?0:GetLastError());
 note("back",MoveFileA(O "Beta rename 21.txt",O "Alpha rename 21.txt")?0:GetLastError());
 #define CN O "\xb2\xe2\xca\xd4 22.txt"
 #define CN2 O "\xd6\xd0\xce\xc4 22.txt"
 file(CN,"cn");
 note("cnmove",MoveFileA(CN,CN2)?0:GetLastError());
 note("cnattr",GetFileAttributesA(CN2)==0xffffffff?GetLastError():0);
 HANDLE ch=FindFirstFileA(CN2,&left);
 note("cnfound",ch!=INVALID_HANDLE_VALUE&&!lstrcmpA(left.cFileName,"\xd6\xd0\xce\xc4 22.txt"));
 if(ch!=INVALID_HANDLE_VALUE)FindClose(ch);
 note("cp",GetACP());
 note("oem",GetOEMCP());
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

### probe23.c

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
 note("vmA",WinExec("{boot}\\WINDOWS\\COMMAND.COM /C {boot}\\VA.BAT",SW_SHOWNORMAL));
 note("vmB",WinExec("{boot}\\WINDOWS\\COMMAND.COM /C {boot}\\VB.BAT",SW_SHOWNORMAL));
 file("{boot}\\Data Files\\Cold shutdown 23.txt","persist");
 file(O "\xd6\xd0\xce\xc4 23.txt","write");
 note("remove",DeleteFileA(O "\xd6\xd0\xce\xc4 23.txt")?0:GetLastError());
 report();
 for(int n=0;n<100;n++){
  HWND w=FindWindowA(0,"\xBB\xB6\xD3\xAD");if(w)PostMessageA(w,WM_CLOSE,0,0);
  if(GetFileAttributesA(O "VA\\S23.TXT")!=INVALID_FILE_ATTRIBUTES&&GetFileAttributesA(O "VB\\S23.TXT")!=INVALID_FILE_ATTRIBUTES)break;
  Sleep(250);
 }
 Sleep(4500);
 if(GetVersion()&0x80000000UL)ExitWindowsEx(EWX_SHUTDOWN,0);
 ExitProcess(0);
}
```

## Changes to base listings

Apply these differences in a separate experiment directory. Add names.inc
and use the R24 probe below. The two earlier probes above are alternatives.
The 1 GiB trial changes the BPB, reported geometry and FAT capacity, not
the boot partition offset. For R22 and R23 use the base geometry.

~~~diff
--- a/vdmboot.asm
+++ b/vdmboot.asm
@@ -609,13 +609,13 @@
 stc
 retf 2
 .geom:
-mov cx,0ff3fh
-mov dx,0f01h
+mov cx,0ffffh
+mov dx,1f01h
 jmp .ok
 .size:
 mov ah,3
-mov cx,3
-mov dx,61440
+mov cx,31
+mov dx,32768
 clc
 retf 2
 dw lfn45
@@ -930,7 +930,7 @@
 times 3 db 0
 times 260 db 0
 %endrep
-times 332 db 0
+times 540 db 0
 last:
 %if last-$$ > 1800h
 %error UMB
~~~

~~~diff
--- a/drives.inc
+++ b/drives.inc
@@ -204,6 +204,37 @@
 mov bx,[si+2e1h-9eh]
 mov cx,[si+2ddh-9eh]
 call resolve45
+cmp word [bp-16],0
+je .ascii
+push si
+.scan:
+lodsb
+test al,al
+jz .plain
+test al,80h
+jz .scan
+pop si
+mov word [es:di+2],bx
+mov word [cs:req],7
+mov [cs:req+2],bx
+mov [cs:req+4],si
+mov [cs:req+6],cx
+call send
+mov ax,[req+14]
+test ax,ax
+jnz fail
+mov ax,[req+8]
+mov [bp-14],ax
+mov bx,[req+12]
+mov cx,[req+6]
+mov ax,[req+2]
+push bp
+mov bp,[req+4]
+clc
+jmp got
+.plain:
+pop si
+.ascii:
 push cx
 mov dx,si
 xor ax,ax
~~~

~~~diff
--- a/w9xlfn.asm
+++ b/w9xlfn.asm
@@ -50,6 +50,10 @@
     cmp ax,716ch
     je .check
     mov esi,[ebp+20]
+    cmp ax,7156h
+    je .check
+    cmp ax,71a0h
+    je .check
     cmp ax,714eh
     je .check
     cmp ax,7143h
@@ -88,11 +92,18 @@
     jnc .done
     cmp word [esi+1],':\'
     jne .done
+    cmp word [ebp+28],7156h
+    je .find
+    cmp word [ebp+28],71a0h
+    je .find
+    cmp word [ebp+28],716ch
+    je .regular
+.find:
     cmp word [ebp+28],714eh
-    jne .regular
-.find:
-    cmp word [ebp+28],71a1h
-    je .close
+    je .pointer
+    cmp word [ebp+28],714fh
+    jne .close
+.pointer:
     cmp dword [ebp],10000h
     jb .done
     cmp dword [ebp],80000000h-318
@@ -108,10 +119,28 @@
     mov [edi+4],ax
     mov ax,[ebp+16]
     mov [edi+6],ax
+    mov ax,[ebp+24]
+    mov [edi+532],ax
+    mov [edi+536],ebx
     mov word [edi+8],1
-    cmp word [edi+4],714eh
-    jne .issue
+    cmp word [edi+4],714fh
+    je .issue
+    cmp word [edi+4],71a1h
+    je .issue
+    cmp word [edi+4],7156h
+    jne .one
+    push esi
+    mov esi,[ebp]
+    lea edx,[edi+272]
+    call .copyarg
+    pop esi
+    jnz .release
+.one:
     lea edx,[edi+12]
+    call .copyarg
+    jnz .release
+    jmp .issue
+.copyarg:
     mov ecx,260
 .copyname:
     lodsb
@@ -119,7 +148,7 @@
     inc edx
     test al,al
     loopnz .copyname
-    jnz .release
+    ret
 .issue:
     pushad
     mov ebp,[ebx+8]
@@ -156,8 +185,26 @@
     and byte [ebp+44],0feh
     movzx eax,word [edi+10]
     mov [ebp+28],eax
-    cmp word [edi+4],71a1h
-    je .release
+    cmp word [edi+4],71a0h
+    jne .result
+    mov word [ebp+16],4002h
+    mov word [ebp+24],255
+    mov word [ebp+20],260
+    mov esi,[ebp]
+    mov dword [esi],00544146h
+    jmp .release
+.result:
+    cmp word [edi+4],7143h
+    jne .isfind
+    mov ax,[edi+532]
+    mov [ebp+24],ax
+    jmp .release
+.isfind:
+    cmp word [edi+4],714eh
+    je .data
+    cmp word [edi+4],714fh
+    jne .release
+.data:
     push edi
     lea esi,[edi+12]
     mov edi,[ebp]
@@ -184,6 +231,8 @@
     jz .done
     cmp al,'\'
     je .reset
+    cmp al,80h
+    jae .long
     cmp al,' '
     jbe .long
     cmp al,'.'
~~~

~~~diff
--- a/vdmfat.c
+++ b/vdmfat.c
@@ -7,6 +7,7 @@
 #include "decode.inc"
 #include "writeback.inc"
 #include "bus.inc"
+#include "names.inc"
 #include "services.inc"
 enum {BOOT_LETTER=2};
 __declspec(dllexport) void WINAPI Begin(void){
~~~

~~~diff
--- a/services.inc
+++ b/services.inc
@@ -1,28 +1,7 @@
 static void services(REQUEST*r,DISK44*d){
  HANDLE dir=d->root;VOLUME*v=d->base;
- if(r->kind==6){
-  static HANDLE searches[16];
-  WORD *w=(WORD*)g_map(((DWORD)g_ds()<<16)|r->bx,332,FALSE); if(!w)return;
-  char *path=(char*)(w+6);unsigned slot=w[3]-0xdd00;
-  WIN32_FIND_DATAA f={0};DWORD err=0;w[5]=0;
-  if(w[2]==0x714e){
-   if(!memchr(path,0,260)||path[1]!=':'||path[2]!='\\'||strchr(path+2,':')||strstr(path,"..")){w[4]=3;return;}
-   FILE *trace=fopen("ift.log","a");if(trace){fprintf(trace,"find %.260s\n",path);fclose(trace);}
-   unsigned index=(path[0]&0xDF)-'A';
-   if(index>=26||units[index]||!(GetLogicalDrives()&(1u<<index))){w[4]=15;return;}
-   for(slot=0;slot<16&&searches[slot];slot++);
-   if(slot==16){w[4]=4;return;}
-   HANDLE h=FindFirstFileA(path,&f);
-   if(h==INVALID_HANDLE_VALUE)err=GetLastError();
-   else{searches[slot]=h;w[5]=0xdd00+slot;}
-  }else if(slot>=16||!searches[slot])err=6;
-  else if(w[2]==0x71a1){FindClose(searches[slot]);searches[slot]=0;}
-  else if(w[2]!=0x714f)err=1;
-  else if(!FindNextFileA(searches[slot],&f))err=GetLastError();
-  FILE *l=fopen("ift.log","a");if(l){fprintf(l,"%04x %d %u %.60s\n",w[2],slot,(unsigned)err,"");fclose(l);}
-  if(!err)memcpy(path,&f,318);
-  w[4]=err;return;
- }
+ if(r->kind==7){open_dbcs(r);return;}
+ if(r->kind==6){names(r);return;}
  if((r->kind==3||r->kind==4) && dir!=INVALID_HANDLE_VALUE){
   char *arg=(char*)g_map(((DWORD)g_ds()<<16)|(g_si()+sizeof(REQUEST)),128,FALSE);
   if(!arg||!memchr(arg,0,128))return;
~~~

~~~diff
--- a/fat-layout.inc
+++ b/fat-layout.inc
@@ -8,12 +8,12 @@
 #include <winternl.h>
 #define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
 #define NFILES 8192
-#define CLUSTERS 16108
-#define SPC 16
+#define CLUSTERS 32252
+#define SPC 64
 #define PART 63
 #define ROOT 253
 #define DATA 285
-#define TOTAL 257985
+#define TOTAL 2064321
 #define CLUSTER_BYTES (SPC * 512u)
 typedef NTSTATUS (NTAPI *OPENREL)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
                                  PIO_STATUS_BLOCK, ULONG, ULONG);
@@ -498,8 +498,8 @@
         v->mbr[447] = 1;
         v->mbr[448] = 1;
         v->mbr[450] = 6;
-        v->mbr[451] = 15;
-        v->mbr[452] = 63;
+        v->mbr[451] = 31;
+        v->mbr[452] = 255;
         v->mbr[453] = 255;
         dword(v->mbr + 454, PART);
         dword(v->mbr + 458, TOTAL);
@@ -516,7 +516,7 @@
         v->vbr[21] = 0xf8;
         word(v->vbr + 22, 126);
         word(v->vbr + 24, 63);
-        word(v->vbr + 26, 16);
+        word(v->vbr + 26, 32);
         dword(v->vbr + 28, PART);
         dword(v->vbr + 32, TOTAL);
         v->vbr[36] = (BYTE)v->bios;
~~~

~~~diff
--- a/bus.inc
+++ b/bus.inc
@@ -57,16 +57,16 @@
     unsigned op = r->ax >> 8, head = r->dx >> 8, sector = r->cx & 63;
     if (op == 8)
     {
-        r->cx = 0xff7f;
-        r->dx = (WORD)(0x0f00 | attached);
+        r->cx = 0xffff;
+        r->dx = (WORD)(0x1f00 | attached);
     }
     else if (op == 2 || op == 3)
     {
-        if (head >= 16 || !sector)
+        if (head >= 32 || !sector)
             return FALSE;
         t->count = r->ax & 255;
         t->write = op == 3;
-        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 16 + head) * 63 + sector - 1;
+        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 32 + head) * 63 + sector - 1;
         t->buffer = ((DWORD)r->es << 16) | r->bx;
         return TRUE;
     }
~~~

## Experiment source listings

### names.inc

```c
/* DBT45 Chinese guest probe, isolated O drive. */
#define GUESTCP 936
static DWORD guest_path(char *s,WCHAR *out){
 if(!memchr(s,0,260)||_strnicmp(s,"{host}\\",3)||strchr(s+2,':')||strstr(s,".."))return 3;
 if(!MultiByteToWideChar(GUESTCP,MB_ERR_INVALID_CHARS,s,-1,out,260))return 123;
 return 0;
}
static BOOL guest_string(char*s,int len,WCHAR*w){
 BOOL lost=0;
 return WideCharToMultiByte(GUESTCP,WC_NO_BEST_FIT_CHARS,w,-1,s,len,0,&lost)&&!lost;
}
static void names(REQUEST*r){
 static HANDLE searches[16];
 static DWORD owner[16];
 WORD *w=(WORD*)g_map(((DWORD)g_ds()<<16)|r->bx,540,FALSE); if(!w)return;
 DWORD vm;memcpy(&vm,w+268,4);
 char *path=(char*)(w+6);unsigned slot=w[3]-0xdd00;
 WIN32_FIND_DATAW f={0};WCHAR p[260],q[260];DWORD err=0;w[5]=0;
 if(w[2]!=0x714f&&w[2]!=0x71a1){
  err=guest_path(path,p);
  if(!err&&w[2]==0x7143){
    if(w[3]==0){DWORD a=GetFileAttributesW(p);if(a==INVALID_FILE_ATTRIBUTES)err=GetLastError();else w[266]=(WORD)a;}
    else if(w[3]==1){if(!SetFileAttributesW(p,w[266]))err=GetLastError();}
    else err=1;
  }else if(!err&&w[2]==0x7139){if(!CreateDirectoryW(p,NULL))err=GetLastError();}
  else if(!err&&w[2]==0x713a){if(!RemoveDirectoryW(p))err=GetLastError();}
  else if(!err&&w[2]==0x7141){if(!DeleteFileW(p))err=GetLastError();}
  else if(!err&&w[2]==0x7156){
   err=guest_path(path+260,q);
   if(!err&&!MoveFileW(p,q))err=GetLastError();
  }else if(!err&&w[2]==0x714e){
   for(slot=0;slot<16&&searches[slot];slot++);
   if(slot==16)err=4;
   else{
    HANDLE h=FindFirstFileW(p,&f);
    if(h==INVALID_HANDLE_VALUE)err=GetLastError();
    else{owner[slot]=vm;searches[slot]=h;w[5]=0xdd00+slot;}
   }
  }
 }else if(slot>=16||!searches[slot]||owner[slot]!=vm)err=6;
 else if(w[2]==0x71a1){FindClose(searches[slot]);searches[slot]=0;}
 else if(w[2]!=0x714f)err=1;
 else if(!FindNextFileW(searches[slot],&f))err=GetLastError();
 if(!err&&(w[2]==0x714e||w[2]==0x714f)){
  WIN32_FIND_DATAA a={0};
  memcpy(&a,&f,44);
  while(!guest_string(a.cFileName,260,f.cFileName)){
   if(!FindNextFileW(searches[slot],&f)){err=GetLastError();break;}
   memcpy(&a,&f,44);
  }
  if(err&&w[2]==0x714e){FindClose(searches[slot]);searches[slot]=0;}
  if(!err){guest_string(a.cAlternateFileName,14,f.cAlternateFileName);memcpy(path,&a,318);}
 }
 FILE*l=fopen("ift.log","a");if(l){fprintf(l,"%04x %u %lu\n",w[2],slot,err);fclose(l);}
 w[4]=err;
}

static void open_dbcs(REQUEST*r){
 WCHAR p[260];char *s=(char*)g_map(((DWORD)g_ds()<<16)|r->bx,260,FALSE);
 if(!s||guest_path(s,p)){r->status=3;return;}
 unsigned mode=r->ax&7,share=(r->ax>>4)&7;
 DWORD acc=mode==0?GENERIC_READ:mode==1?GENERIC_WRITE:GENERIC_READ|GENERIC_WRITE;
 DWORD allow=share==1?0:share==2?FILE_SHARE_READ:share==3?FILE_SHARE_WRITE:FILE_SHARE_READ|FILE_SHARE_WRITE;
 DWORD how=r->cx==0x11?OPEN_ALWAYS:r->cx==0x12?CREATE_ALWAYS:r->cx==0x10?CREATE_NEW:r->cx==2?TRUNCATE_EXISTING:OPEN_EXISTING;
 HANDLE h=CreateFileW(p,acc,allow,NULL,how,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE){r->status=GetLastError();return;}
 BOOL exists=GetLastError()==ERROR_ALREADY_EXISTS;
 r->dx=(how==CREATE_NEW||((how==OPEN_ALWAYS||how==CREATE_ALWAYS)&&!exists))?2:(how==CREATE_ALWAYS||how==TRUNCATE_EXISTING)?3:1;
 DWORD bytes=GetFileSize(h,NULL);
 r->ax=HIWORD((ULONG_PTR)h);r->bx=LOWORD((ULONG_PTR)h);
 r->es=HIWORD(bytes);r->cx=LOWORD(bytes);r->status=0;
}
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


static void verify(char *path,char *key){
 HANDLE h=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(h==INVALID_HANDLE_VALUE){note(key,GetLastError());return;}
 char data[12]={0};DWORD bytes=0;
 note(key,ReadFile(h,data,11,&bytes,NULL)&&bytes==5&&!lstrcmpA(data,"DBT45")?0:999);
 CloseHandle(h);
}
void start(void){
 note("ver",GetVersion());vol("{boot}\\");vol("{host}\\");
 verify("{boot}\\Data Files\\Cold shutdown 23.txt","cold");
 verify(O "\xd6\xd0\xce\xc4 22.txt","coldCN");
 file(O "Reopen file 24.txt","again");
 WIN32_FIND_DATAA a;HANDLE h=FindFirstFileA(O "LIST\\*.txt",&a);
 int count=0;if(h!=INVALID_HANDLE_VALUE){do{count++;}while(FindNextFileA(h,&a));FindClose(h);}
 note("found",count);report();ExitProcess(0);
}
```

## R25 - original DOS 7 COMMAND to AMD64

Use R24 with the [real-mode registration](directory-dos-boot-dbt47.md)
in W9XLFN.386, retaining both release multitasking VxDs. Replace the
probe entry below. Build host64.c for AMD64 with the no-CRT entry start,
link kernel32, install as HOST64.EXE in the private C root alongside
EXEC25.BAT. Start with fresh receipts. PATH begins with the boot root.

Observer 1751666751 saw COMMAND launched by WinExec (9598), then a
nested run16 and NTVWM. The VDD logged the eligibility check for
{boot}\HOST64.EXE and the subsequent execution request with arg25.
The native receipt H25.OK contained {host}\tmp\n64\DBT45\C\HOST64.EXE arg25.
Both HOST64 and the nested launcher exited 0x25 (37 decimal). RC25.TXT
on the boot volume and REPORT.TXT on the redirected drive each contained
PASS37. The observer deadline ended the desktop session, not a shutdown
test. No explicit launcher in the batch. This validates the known fixture
only. The eligibility check restricts paths to that executable and the
prototype does not cover arbitrary PATHs, quoting or general PE dispatch.

### host64.c

~~~c
#include <windows.h>
void start(void){DWORD n;HANDLE h=CreateFileA("{host}\\tmp\\n64\\DBT45\\H25.OK",GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);if(sizeof(void*)!=8||h==INVALID_HANDLE_VALUE)ExitProcess(1);LPCSTR line=GetCommandLineA();WriteFile(h,line,lstrlenA(line),&n,0);CloseHandle(h);ExitProcess(37);}
~~~

### EXEC25.BAT

~~~bat
@echo off
echo START25
cd \WINDOWS
HOST64 arg25
if errorlevel 38 goto bad
if not errorlevel 37 goto bad
echo PASS37>{boot}\RC25.TXT
echo PASS37
goto end
:bad
echo FAIL25>{boot}\RC25.TXT
echo FAIL25
:end
~~~

### probe.c

~~~c
void start(void){
 note("ver",GetVersion());vol("{host}\\");
 note("exec",WinExec("{boot}\\WINDOWS\\COMMAND.COM /C {boot}\\EXEC25.BAT",SW_SHOWNORMAL));
 for(int i=0;i<180;i++){
 HANDLE h=CreateFileA("{boot}\\RC25.TXT",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(h!=INVALID_HANDLE_VALUE){DWORD n;char txt[64]={0};if(ReadFile(h,txt,60,&n,NULL))lstrcatA(result,txt);CloseHandle(h);break;}
 Sleep(100);}
 report();ExitProcess(0);
}
~~~
