# DBT42 - Windows 95 enhanced-mode acceptance probes

[Queued proposal](../../proposals/proposal-directory-dos-boot-001.md).
Follow-up to [DBT41](directory-dos-boot-dbt41.md). No production changes.
Local working files and observer receipts are under `O:\tmp\n64\DBT42`.
All observer IDs below used a private desktop and a private guest copy.
The observer ignored COM1, COM2 and COM4 prompts. Its timeout kills the
test job. No timeout counts as a successful exit.

## Configuration

Boot DOS 7.0 from loose files. Run VDMBOOT /mouse then WIN /D:F.
In SYSTEM.INI use mouse=*vmd, 32BitDiskAccess=off, VirtualHDIRQ=off and
two device entries in 386Enh for INSIGNIA.386 and MLTITASK.386 at
the root of the guest boot drive.
The copied installation's original SYSTEM\IOSUBSYS\ESDI_506.PDR was
moved outside this private C drive after failures during IDE detection.
No conclusion about that driver's independent necessity follows.
The release VxD SHA256 prefixes were 549b932003bee2dc and 05177898d135969e
respectively. The VDMBOOT.COM and tracing VDMFAT.DLL prefixes were
ef321173355c0166 and 99339c879dac11be. Reads included both VxDs and
SYSTEM\MOUSE.DRV. Driver reads alone cannot prove correct initialization.

## Results

- 1176249677 reached Chinese Explorer and the Welcome window.
- 1012101120 at 28 seconds showed Length=201 and Roundtrip=1. The
  Win32 guest probe created five nested directories containing spaces,
  created Check Windows long filename roundtrip.txt, wrote ten bytes
  DBT42-VFAT, closed, reopened by the same long path and compared data.
  This covers guest VFAT during one session. Persistence of long names
  in the host directory after cold boot remains unverified.
- VMTEST.COM ran in a Windows DOS window. INT 2Fh 1684h with BX=7F80h
  returned an API and service 9 returned a command callback. BOP 54/08
  with default drive O returned AL=15. With default drive C, 1744353691
  and 1222315259 returned AL=227, including from the guest WINDOWS directory.
  1117796764 also returned 227 via cmd /c. No H64.OK appeared. The same
  AMD64 executable launched directly by the host wrote x64 and exited
  37 (native-only.OK). AL alone cannot identify the full host error.
  No successful native launch or transparent DOS EXEC claim.
- 1744353691 called guest ExitWindowsEx(EWX_SHUTDOWN,0). The shutdown
  wait screen persisted through second 85 of 90. No safe-to-power-off
  screen or normal host return was demonstrated.
- 1222315259 at second 46 selected restart in MS-DOS mode in the real
  shutdown dialog. The graphics window disappeared and disk reads
  reached root COMMAND.COM. In 1117796764 the private console accepted
  VER and ECHO DBT42DOS input at second 56. At timeout (78 seconds) the
  console contained only the Windows 95 copyright banner. No usable
  prompt or command result was established.

## Follow-up - native execution and cold VFAT read

The preceding failures used D36. Its NTVWM Git blob was
28dafc17e5c6610a205ecc5a382e237d73307b96 (T513 S33). In observer
1174155157 the diagnostic MLTITASK build recorded a successful B2/8
consume and the full returned value 0x3e3 (995). The DOS AL result was
0xe3 (227). Observer 1294325327 saw a nested RUN16 exit 995 and NTVWM
exit 1223 without creating the console target. The old embedded snapshot
reader lacked the cursor query required by NTVWM before launching text
tasks. See the independent regression evidence in [S40](t513-s40.md)
and fix 646a321626. No new host fix or guest error translation was used.
The same source linked as an AMD64 GUI application ran even on D36
(1194545314), wrote x64 and exited 37. RUN16 returned 0 on GUI launch.

For D43 use a complete current runtime with the matching published
components. Both release VxDs remained active. In 1533630067 and
1195567777 the AMD64 console target wrote x64 and exited 37, nested
RUN16 exited 37 and the DOS receipt VM42.TXT recorded byte 0x25 after
VM42SIGN. The latter trial used the actual DOS environment and no video
reset. VMTEST uses the existing command callback in a Windows DOS VM.
This does not prove automatic PE recognition by retail COMMAND.COM.

The experimental VDMFAT reader emits ordered UTF-16 VFAT slots and the
writer reconstructs names across sectors using ordinal and alias
checksum checks. A diagnostic checkpoint in 1195567777 exported 1183
entries to a new sibling tree from 1402 dirty sectors. The host file
contained DBT42-VFAT. Observer 1010349861 booted the exported tree
in a fresh process. Its read-only probe used OPEN_EXISTING without
creating directories or files and reported Length=201 and Roundtrip=1.
This proves cold name/data persistence for the tested path. It does
not establish automatic shutdown commit or crash recovery.

## DOS return and shutdown

The older D36 worker Git blob 307a02e311ca1bfad7b5273dc5c165a74b4fbac1
also matches the T513 S33 release. Do not rebuild a guest workaround for
its missing snapshot operation. The D43 worker and the native link map's
matching image had SHA256 prefix 222f2a9d48758744. All acceptance trials
used the unmodified release VxDs. No DOS kernel or host edits.

- With BUFFERS=10, 1650125574 repeatedly sampled real-mode CS:IP
  0201:0E12 through 0201:0E1B with IF clear. IO.SYS follows ES:DI links
  looking for a matching disk unit. In 1067805040 the pointer at
  0070:00F8 initially led to three records at segment 0F60, offsets
  0000, 0064 and 00C8. After MS-DOS mode selection the root directory
  beginning at physical 0F5AD overlapped the first record. Its next link
  became 1300:0018 and traversal cycled. DOS=LOW and an after-I/O XMS
  enable experiment did not fix this. The exact origin of the overlapping
  address is unresolved. Do not claim a proven A20 cause.
- Use BUFFERS=80 in CONFIG.SYS with the other DBT42 settings unchanged.
  1385659346 kept the first link intact and reached the prompt.
  1533353684 selected shutdown in the original dialog, read LOGOS.SYS
  and displayed the safe-to-power-off message at second 58. The observer
  subsequently stopped the job. This is guest shutdown only.
- 1174907421 executed DOSSTART.BAT with VER. For interactive input attach
  to the root RUN16 Console, not the observer's outer process.
  1766349114 ran the x64 console task (PID 18356, exit 37), switched via
  the shutdown dialog to MS-DOS, printed Windows 95 version 4.00.950,
  accepted VER and ECHO DBT42DOS and then VDMBOOT /end. The outer RUN16
  exited 0 without timeout. The export had 1404 dirty sectors, 1185
  entries and a DOSVER.TXT containing the same version. The full host
  path under C.next retained all five directories and the ten data bytes.
- 1608655448 started from that export with only the guest probe replaced
  by the read-only variant. The non-tracing VDMFAT.DLL (SHA256 prefix
  eef116b4d4159415) reopened the exact long name after a cold start.
  The dialog at second 29 reported Length=201 and Roundtrip=1. This
  tests named persistence, not arbitrary Unicode or interrupted commits.

## Experimental changes relative to DBT41

The VDMBOOT assembly is unchanged. Keep the loose-file mount and normal
VDMFAT entry points. The following diffs omit diagnostic instrumentation.

### w9xfat.c

```diff
--- DBT41/w9xfat.c
+++ DBT42/w9xfat.c
@@ -88,4 +88,22 @@
     }
 }
+
+static const BYTE lfnpos[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
+static BYTE check83(const BYTE *s){
+ BYTE v=0;
+ for(int i=0;i<11;i++)v=(BYTE)(((v>>1)|(v<<7))+s[i]);
+ return v;
+}
+static const WCHAR *leafname(const NODE *f){
+ const WCHAR *b=wcsrchr(f->path,L'\\');
+ return b?b+1:f->path;
+}
+static unsigned long_slots(const NODE *f){
+ const WCHAR *w=leafname(f);unsigned k=0;
+ for(unsigned i=0;i<11;i++)if(f->name[i]!=' '){
+   if((i==8 && w[k++]!='.')||w[k++]!=(BYTE)f->name[i])return (wcslen(w)+12)/13;
+ }
+ return w[k]?(wcslen(w)+12)/13:0;
+}
 static BOOL short_name(const WIN32_FIND_DATAW *f, char out[11])
 {
@@ -185,5 +203,5 @@
     node->attrs = f->dwFileAttributes;
     node->count = 0;
-    v->nodes[parent].count++;
+    v->nodes[parent].count+=1+long_slots(node);
     if (FileTimeToLocalFileTime(&f->ftLastWriteTime, &local))
         FileTimeToDosDateTime(&local, &node->date, &node->time);
@@ -234,6 +252,10 @@
         memcpy(f.cFileName, item->FileName, item->FileNameLength);
         memcpy(f.cAlternateFileName, item->ShortName, (BYTE)item->ShortNameLength);
-        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..") && short_name(&f, name))
+        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..") && !(item->FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))
         {
+            if(!short_name(&f,name)){
+                if(!*f.cFileName||wcslen(f.cFileName)>255)return FALSE;
+                memset(name,0,11);
+            }
             f.dwFileAttributes = item->FileAttributes;
             f.nFileSizeHigh = item->EndOfFile.HighPart;
@@ -366,4 +388,24 @@
     candidate->nodes[0].live = TRUE;
     ok = scan(work, root, 0, 0) && candidate->nodes[0].count <= 512;
+    for(unsigned a=1;ok && a<candidate->node_count;a++){
+        NODE *f=&candidate->nodes[a];
+        if(!f->live || f->name[0])continue;
+        const WCHAR *w=leafname(f),*dot=wcsrchr(w,L'.');
+        memset(f->name,' ',11);
+        for(unsigned j=0;j<3 && dot && dot[1+j];j++){
+            WCHAR ch=towupper(dot[j+1]);
+            f->name[j+8]=ch<128&&isalnum(ch)?(char)ch:'_';
+        }
+        for(unsigned k=1;;k++){
+            char alias[10];sprintf(alias,"V~%06u",k);
+            memcpy(f->name,alias,8);
+            unsigned b;
+            for(b=1;b<candidate->node_count;b++){
+                NODE *o=&candidate->nodes[b];
+                if(b!=a && o->live && f->parent==o->parent && !memcmp(o->name,f->name,11))break;
+            }
+            if(b==candidate->node_count)break;
+        }
+    }
     /* An identical enumeration preserves all chains. File data is read live. */
     if (ok && (candidate->node_count != v->node_count ||
@@ -411,4 +453,17 @@
         if (v->nodes[i].live && v->nodes[i].parent == parent)
         {
+            NODE *file=&v->nodes[i];
+            unsigned last=long_slots(file);
+            for(unsigned k=last;k;k--,index++){
+                if(index*32<offset||index*32>=offset+512)continue;
+                const WCHAR *w=leafname(file);
+                unsigned len=wcslen(w);
+                BYTE *p=b+index*32-offset;
+                p[0]=k|(k==last?64:0);p[11]=15;p[13]=check83((BYTE*)file->name);
+                for(unsigned a=0;a<13;a++){
+                    unsigned j=(k-1)*13+a;
+                    word(p+lfnpos[a],j<=len?w[j]:0xffff);
+                }
+            }
             if (index * 32 >= offset && index * 32 < offset + 512)
             {
```

### persist.inc

```diff
--- DBT41/persist.inc
+++ DBT42/persist.inc
@@ -33,10 +33,10 @@
 }
 static BOOL walk(VOLUME*,HANDLE,WORD,unsigned,unsigned,FILE*);
-static BOOL materialize(VOLUME *v,HANDLE parent,BYTE *e,unsigned depth,unsigned id,FILE *log){
+static BOOL materialize(VOLUME *v,HANDLE parent,BYTE *e,unsigned depth,unsigned id,FILE *log,WCHAR *longname){
  if(!e[0]||e[0]==0xe5||e[0]=='.'||e[11]&8)return TRUE;
- WCHAR leaf[14]; WORD cl=u16(e+26);
+ WCHAR shortbuf[14],*leaf=longname?longname:shortbuf; WORD cl=u16(e+26);
  DWORD size=u16(e+28)+((DWORD)u16(e+30)<<16);
  BOOL folder=(e[11]&16)!=0;
- if(!dosname(e,leaf)){fprintf(log,"bad %.11s\n",e);return FALSE;}
+ if(!longname&&!dosname(e,leaf)){fprintf(log,"bad %.11s\n",e);return FALSE;}
  HANDLE h=make_relative(parent,leaf,folder);
  if(h==INVALID_HANDLE_VALUE){
@@ -73,5 +73,6 @@
 }
 static BOOL walk(VOLUME *v,HANDLE parent,WORD cl,unsigned depth,unsigned id,FILE *log){
- if(depth>12)return FALSE;
+ if(depth>32)return FALSE;
+ WCHAR w[261]={0};int expect=-1;BYTE check=0;
  do {
   if(depth&&(cl<2||cl>=CLUSTERS||seen[cl]++))return FALSE;
@@ -82,5 +83,21 @@
    for(unsigned j=0;j<512;j+=32){
     if(!data[j])return TRUE;
-    if(!materialize(v,parent,data+j,depth,id,log))return FALSE;
+    BYTE *p=data+j;
+    if(*p==0xe5){expect=-1;continue;}
+    if(p[11]==15){
+      unsigned n=*p&31;
+      if(!n||n>20||(*p&0xa0)||p[12]||u16(p+26))return FALSE;
+      if(*p&64){expect=n;check=p[13];w[13*n]=0;}
+      if(n!=expect||check!=p[13])return FALSE;
+      for(int a=0;a<13;a++)w[(n-1)*13+a]=u16(p+lfnpos[a]);
+      --expect;continue;
+    }
+    if(expect>=0){
+      size_t len=wcslen(w);
+      if(expect||check!=check83(p)||!len||len>255||w[len-1]=='.'||w[len-1]==' ')return FALSE;
+      for(unsigned k=0;k<len;k++)if(w[k]<32||w[k]==0xffff||wcschr(L"\\/:*?\"<>|",w[k]))return FALSE;
+    }
+    if(!materialize(v,parent,p,depth,id,log,expect==0?w:NULL))return FALSE;
+    expect=-1;
    }
   }
```
