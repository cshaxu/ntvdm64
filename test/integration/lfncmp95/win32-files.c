/* Authored Win95 Win32 caller. No CRT or host-side file substitute. */
#include <windows.h>
typedef struct { DWORD opened, error, wrote, writeCount, seek, read, readCount,
 matched, closed, duplicateClose, duplicateError, reopened; } RESULT;
static const char *names[] = {
 "C:\\WINDOWS\\LFNSHORT.TMP", "C:\\WINDOWS\\Long file name.tmp",
 "C:\\WINDOWS\\ LEAD.TMP", "C:\\WINDOWS\\\xd6\xd0\xce\xc4 long.tmp",
 "C:\\No such directory\\missing.tmp", "C:\\WINDOWS\\Missing long file.tmp",
 "C:\\WINDOWS\\Euro \x80.tmp"
};
static const char payload[]="LFN-data";
static DWORD report[2+10+7*12];
static char buffer[8];
static char trace[6740];
static DWORD bounds[4];
static DWORD codepages[2];
static DWORD conversion[8];
static DWORD volume[12];
static char volumeTrace[6][6740];
static DWORD volumeTraceBytes[6];
static void snapshot(HANDLE dev, DWORD index)
{
 if(dev!=INVALID_HANDLE_VALUE)
  DeviceIoControl(dev,3,0,0,volumeTrace[index],6740,volumeTraceBytes+index,0);
}
static char filesystem[32];
static WCHAR converted[4];
static MEMORY_BASIC_INFORMATION protection[2];
static void relative_paths(void)
{
 static const char *paths[]={"Relative long.tmp","C:Drive relative.tmp","\\WINDOWS\\Root relative.tmp"};
 static DWORD result[26]; DWORD i,j,n,got,*r; char previous[260],bytes[8];
 HANDLE h,log;
 result[0]=GetCurrentDirectoryA(sizeof(previous),previous);
 if(result[0] && result[0]<sizeof(previous)) {
  result[1]=SetCurrentDirectoryA("C:\\WINDOWS");
  if(result[1]) for(i=0;i<3;i++) {
   r=result+2+i*8;
   h=CreateFileA(paths[i],GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
   r[0]=h!=INVALID_HANDLE_VALUE;r[1]=r[0]?0:GetLastError();
   if(!r[0])continue;
   r[2]=WriteFile(h,payload,8,&n,0) && n==8;r[3]=CloseHandle(h);
   h=CreateFileA(paths[i],GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);
   r[4]=h!=INVALID_HANDLE_VALUE;
   if(!r[4])continue;
   r[5]=ReadFile(h,bytes,8,&n,0) && n==8;r[6]=r[5];
   if(r[5])for(j=0;j<8;j++)if(bytes[j]!=payload[j])r[6]=0;
   r[7]=CloseHandle(h);
  }
  SetCurrentDirectoryA(previous);
 }
 log=CreateFileA("C:\\LFNPATH.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(95);
 WriteFile(log,result,sizeof(result),&got,0);CloseHandle(log);
}

#include "win32-lifetime.h"
#include "win32-directory.h"

/* Two guest drives backed by distinct directories in the isolated runner. */
static void mapped_paths(void)
{
 static DWORD result[8];
 const char *paths[]={"C:\\Mapped \xd6\xd0\xce\xc4.tmp","D:\\Mapped \xd6\xd0\xce\xc4.tmp"};
 DWORD i,n; HANDLE file,log; char value;
 for(i=0;i<2;i++){
  file=CreateFileA(paths[i],GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
  result[i*2]=file!=INVALID_HANDLE_VALUE;
  if(result[i*2]){
   value=(char)('C'+i);
   result[i*2+1]=WriteFile(file,&value,1,&n,0)&&n==1;
   CloseHandle(file);
  }
 }
 for(i=0;i<2;i++){
  file=CreateFileA(paths[i],GENERIC_READ,0,0,OPEN_EXISTING,0,0);
  if(file!=INVALID_HANDLE_VALUE){
   result[4+i]=ReadFile(file,&value,1,&n,0)&&n==1&&value==(char)('C'+i);
   result[6+i]=CloseHandle(file);
  }
 }
 log=CreateFileA("C:\\LFNMAP.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE)ExitProcess(97);
 WriteFile(log,result,sizeof(result),&n,0);CloseHandle(log);
}

enum { concurrent_iterations = 256 };
static const char concurrent_dir[] = "C:\\LFN concurrent directory";
static const char concurrent_file[] = "C:\\LFN concurrent directory\\finding this file.txt";
static HANDLE concurrent_start;
static DWORD concurrent_report[8];

static DWORD WINAPI enumerate_concurrently(void *unused)
{
 DWORD index, error;
 WIN32_FIND_DATAA data;
 HANDLE search;
 (void)unused;
 if(WaitForSingleObject(concurrent_start,INFINITE)!=WAIT_OBJECT_0)return 1;
 for(index=0;index<concurrent_iterations;index++) {
  search=FindFirstFileA(concurrent_file,&data);
  if(search==INVALID_HANDLE_VALUE) {
   error=GetLastError();
   concurrent_report[3]=error?error:ERROR_INVALID_DATA;
   return 1;
  }
  if(lstrcmpA(data.cFileName,"finding this file.txt")!=0 || !FindClose(search)) {
   concurrent_report[3]=ERROR_INVALID_DATA;
   return 1;
  }
  ++concurrent_report[2];
 }
 return 0;
}

static BOOL read_contentions(HANDLE dev, DWORD *count)
{
 DWORD bytes,stats[10]={0};
 DeviceIoControl(dev,1,0,0,stats,sizeof(stats),&bytes,0);
 if(stats[0]!=0x314e464c || stats[1]!=1)return FALSE;
 *count=stats[5];
 return TRUE;
}

static void concurrent_directory(void)
{
 DWORD index,attributes,error,got,thread_id;
 HANDLE file,thread,dev=INVALID_HANDLE_VALUE;
 concurrent_report[0]=concurrent_iterations;
 concurrent_report[1]=0xffffffff;
 concurrent_report[7]=0xffffffff;
 concurrent_report[5]=1;
 dev=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(dev==INVALID_HANDLE_VALUE)goto record;
 concurrent_report[5]=2;
 if(!CreateDirectoryA(concurrent_dir,0))goto record;
 file=CreateFileA(concurrent_file,GENERIC_WRITE,0,0,CREATE_NEW,0,0);
 if(file==INVALID_HANDLE_VALUE || !CloseHandle(file))goto record;
 concurrent_report[5]=3;
 if(!read_contentions(dev,concurrent_report+6))goto record;
 concurrent_report[5]=4;
 concurrent_start=CreateEventA(0,TRUE,FALSE,0);
 if(!concurrent_start)goto record;
 thread=CreateThread(0,0,enumerate_concurrently,0,0,&thread_id);
 if(!thread || !SetEvent(concurrent_start))goto record;
 concurrent_report[5]=0;
 for(index=0;index<concurrent_iterations;index++) {
  attributes=GetFileAttributesA(concurrent_dir);
  if(attributes==INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
   error=attributes==INVALID_FILE_ATTRIBUTES?GetLastError():0;
   concurrent_report[5]=error?error:ERROR_INVALID_DATA;
   break;
  }
  ++concurrent_report[4];
 }
 concurrent_report[1]=WaitForSingleObject(thread,30000);
 CloseHandle(thread);CloseHandle(concurrent_start);
 read_contentions(dev,concurrent_report+7);
record:
 if(dev!=INVALID_HANDLE_VALUE)CloseHandle(dev);
 /* Keep inputs in the isolated copy for independent verification. */
 file=CreateFileA("C:\\LFNCONC.BIN",GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
 if(file==INVALID_HANDLE_VALUE)ExitProcess(98);
 if(!WriteFile(file,concurrent_report,sizeof(concurrent_report),&got,0) ||
    got!=sizeof(concurrent_report))ExitProcess(98);
 CloseHandle(file);
 if(concurrent_report[1]!=WAIT_OBJECT_0)ExitProcess(98);
}

#include "win32-io-regression.h"

static void smoke_file(void)
{
 static DWORD result[32]; /* before and after statistics, I/O result, error, initial query, returned bytes, Windows version */
 char file[MAX_PATH], marker[MAX_PATH], content[8], root[4];
 char *leaf;
 DWORD got=0, length=GetModuleFileNameA(NULL,file,sizeof(file));
 HANDLE dev,h=INVALID_HANDLE_VALUE;
 if(!length || length>=sizeof(file)-64)ExitProcess(90);
 leaf=file+length;
 while(leaf>file && leaf[-1]!='\\')--leaf;
 if(leaf==file)ExitProcess(90);
 lstrcpyA(leaf,"LFS.DON");
 lstrcpyA(marker,file);
 lstrcpyA(leaf,"Long filename test.tmp");
 /* This authored Win95 executable must distinguish Win9x from a native launch. */
#pragma warning(suppress:4996)
 result[24]=GetVersion();
 dev=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(dev==INVALID_HANDLE_VALUE)result[21]=GetLastError();
 else {
  result[22]=DeviceIoControl(dev,1,0,0,result,40,&got,0);
  result[23]=got;
  if(!result[22])result[21]=GetLastError();
 }
 if(result[22] && result[23]==40) {
  h=CreateFileA(file,GENERIC_READ|GENERIC_WRITE,0,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);
  if(h!=INVALID_HANDLE_VALUE) {
   result[20]=WriteFile(h,payload,8,&got,0) && got==8 && SetFilePointer(h,0,0,FILE_BEGIN)==0 &&
    ReadFile(h,content,8,&got,0) && got==8;
   if(result[20])for(DWORD i=0;i<8;++i)if(content[i]!=payload[i])result[20]=0;
   if(!CloseHandle(h))result[20]=0;
  }
  if(!result[20])result[21]=GetLastError();
  root[0]=file[0];root[1]=':';root[2]='\\';root[3]=0;
  SetLastError(0);
  result[25]=GetVolumeInformationA(root,0,0,result+27,0,0,0,0);
  result[26]=GetLastError();
  if(!result[25])result[20]=0;
  if(!DeviceIoControl(dev,1,0,0,result+10,40,&got,0) || got!=40) {
   result[20]=0;
   result[21]=GetLastError();
  }
 }
 if(dev!=INVALID_HANDLE_VALUE)CloseHandle(dev);
 if(result[20] && !io_regression(file,leaf,result+28))result[20]=0;
 lstrcpyA(leaf,"LFS.TMP");
 h=CreateFileA(file,GENERIC_WRITE,0,0,CREATE_NEW,0,0);
 if(h==INVALID_HANDLE_VALUE)ExitProcess(91);
 if(!WriteFile(h,result,sizeof(result),&got,0) || got!=sizeof(result) || !CloseHandle(h) ||
    !MoveFileA(file,marker))ExitProcess(91);
 ExitProcess(result[20] ? 0 : 92);
}

void mainCRTStartup(void)
{
 HANDLE log,dev,h,again; HMODULE shell; BOOL (WINAPI *is_lfn)(LPCSTR);
 DWORD n,i,j,got,oldProtect,address; RESULT *r; char *pages,*argument;
 for(argument=GetCommandLineA();*argument;argument++) {
  if(!lstrcmpA(argument,"/lfn-child"))lifetime_child();
  if(!lstrcmpA(argument,"/lfn-smoke"))smoke_file();
 }
 report[0]=0x314e464c; report[1]=7;
 conversion[0]=MultiByteToWideChar(CP_ACP,0,"\xd6\xd0\xce\xc4",4,converted,4);
 conversion[1]=converted[0];conversion[2]=converted[1];
 converted[0]=0;SetLastError(0);
 conversion[3]=MultiByteToWideChar(CP_ACP,0,"\x80",1,converted,4);
 conversion[4]=converted[0];conversion[5]=GetLastError();
 converted[0]=0;
 conversion[6]=MultiByteToWideChar(CP_OEMCP,0,"\x80",1,converted,4);
 conversion[7]=converted[0];
 h=CreateFileA("C:\\LFNCP.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(h==INVALID_HANDLE_VALUE)ExitProcess(92);
 WriteFile(h,conversion,sizeof(conversion),&got,0);CloseHandle(h);

 codepages[0]=GetACP();codepages[1]=GetOEMCP();
 dev=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(dev!=INVALID_HANDLE_VALUE)DeviceIoControl(dev,2,0,0,0,0,&got,0);
 snapshot(dev,0);
 SetLastError(0);
 volume[0]=GetVolumeInformationA("C:\\",0,0,0,volume+2,volume+3,filesystem,sizeof(filesystem));
 volume[1]=GetLastError();
 snapshot(dev,1);
 shell=LoadLibraryA("SHELL32.DLL");
 /* Ordinal119 is IsLFNDrive in the exact admitted Win95 SHELL32 binary. */
 is_lfn=shell?(BOOL (WINAPI *)(LPCSTR))GetProcAddress(shell,(LPCSTR)119):0;
 volume[4]=is_lfn!=0;volume[5]=is_lfn?is_lfn("C:\\"):0;
 if(shell)FreeLibrary(shell);
 snapshot(dev,2);
 SetLastError(0);volume[6]=CreateDirectoryA("C:\\LFDIR1",0);volume[7]=GetLastError();
 snapshot(dev,3);
 if(volume[6]) {
  SetLastError(0);volume[8]=MoveFileA("C:\\LFDIR1","C:\\Long directory name");volume[9]=GetLastError();
  snapshot(dev,4);
  volume[10]=GetFileAttributesA("C:\\Long directory name");
  volume[11]=RemoveDirectoryA(volume[8]?"C:\\Long directory name":"C:\\LFDIR1");
 }
 directory_paths();
 snapshot(dev,5);
 if(dev!=INVALID_HANDLE_VALUE)CloseHandle(dev);
 h=CreateFileA("C:\\LFNVOL.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(h==INVALID_HANDLE_VALUE)ExitProcess(93);
 WriteFile(h,volume,sizeof(volume),&got,0);WriteFile(h,filesystem,sizeof(filesystem),&got,0);CloseHandle(h);
 h=CreateFileA("C:\\LFNVTR.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(h==INVALID_HANDLE_VALUE)ExitProcess(94);
 WriteFile(h,volumeTraceBytes,sizeof(volumeTraceBytes),&got,0);
 WriteFile(h,volumeTrace,sizeof(volumeTrace),&got,0);CloseHandle(h);

 log=CreateFileA("C:\\LFNTEST.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log==INVALID_HANDLE_VALUE) ExitProcess(91);
 dev=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(dev!=INVALID_HANDLE_VALUE){
  DeviceIoControl(dev,2,0,0,0,0,&got,0);
  pages=(char *)VirtualAlloc(0,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
  for(i=0;i<4;i++) bounds[i]=0xffffffff;
  if(pages && VirtualProtect(pages+4096,4096,PAGE_NOACCESS,&oldProtect)) {
   VirtualQuery(pages+4096,protection,sizeof(protection[0]));
   pages[4094]='X';pages[4095]=0;address=(DWORD)(pages+4094);
   DeviceIoControl(dev,4,&address,4,bounds,4,&got,0);
   pages[4095]='Y';
   DeviceIoControl(dev,4,&address,4,bounds+1,4,&got,0);
   VirtualQuery(pages+4096,protection+1,sizeof(protection[0]));
   address=0xffffffff;
   DeviceIoControl(dev,4,&address,4,bounds+2,4,&got,0);
   for(i=0;i<260;i++) pages[i]='X';address=(DWORD)pages;
   DeviceIoControl(dev,4,&address,4,bounds+3,4,&got,0);
  }
  if(pages)VirtualFree(pages,0,MEM_RELEASE);
  CloseHandle(dev);
 }
 for(i=0;i<7;i++) {
  r=(RESULT *)(report+12+i*12);
  h=CreateFileA(names[i],GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,
                i==5?OPEN_EXISTING:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
  r->opened=h!=INVALID_HANDLE_VALUE; r->error=r->opened?0:GetLastError();
  if(r->opened) {
   r->wrote=WriteFile(h,payload,8,&n,0);r->writeCount=n;
   r->seek=SetFilePointer(h,0,0,FILE_BEGIN);
   r->read=ReadFile(h,buffer,8,&n,0);r->readCount=n;r->matched=n==8;
   for(j=0;j<8;j++) if(buffer[j]!=payload[j]) r->matched=0;
   r->closed=CloseHandle(h);
   r->duplicateClose=CloseHandle(h);r->duplicateError=GetLastError();
   again=CreateFileA(names[i],GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);
   r->reopened=again!=INVALID_HANDLE_VALUE;
   if(r->reopened)CloseHandle(again);
  }
  SetFilePointer(log,0,0,FILE_BEGIN);WriteFile(log,report,sizeof(report),&got,0);
 }
 dev=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(dev!=INVALID_HANDLE_VALUE){DeviceIoControl(dev,1,0,0,report+2,40,&got,0);DeviceIoControl(dev,3,0,0,trace,sizeof(trace),&got,0);CloseHandle(dev);}
 SetFilePointer(log,0,0,FILE_BEGIN);WriteFile(log,report,sizeof(report),&got,0);WriteFile(log,trace,sizeof(trace),&got,0);WriteFile(log,bounds,sizeof(bounds),&got,0);WriteFile(log,protection,sizeof(protection),&got,0);WriteFile(log,codepages,sizeof(codepages),&got,0);CloseHandle(log);
 relative_paths();
 mapped_paths();
 concurrent_directory();
 lifetime_cases();
 ExitProcess(0);
}
