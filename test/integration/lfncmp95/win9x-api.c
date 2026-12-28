/* Authored Win95/98 API witness. Run only with an owned, mapped C drive.
 * Uses public APIs, no version-specific Shell ordinals or replaced OS code. */
#include <windows.h>
static DWORD report[32],before[10],after[10];
static char directory[MAX_PATH],file_name[MAX_PATH],previous[MAX_PATH],current[MAX_PATH];
static char short_name[MAX_PATH],pattern[MAX_PATH];
static char bytes[8];
static HANDLE log_file=INVALID_HANDLE_VALUE;
static void receipt(DWORD stage,DWORD error)
{
 DWORD written;
 report[1]=stage;report[2]=error;
 SetFilePointer(log_file,0,0,FILE_BEGIN);
 WriteFile(log_file,report,sizeof(report),&written,0);
 FlushFileBuffers(log_file);
}
static void fail(DWORD stage)
{DWORD error=GetLastError();receipt(stage,error?error:ERROR_INVALID_DATA);CloseHandle(log_file);ExitProcess(stage);}
/* Wininet omits the fourth result. Exercise both calls on the mapped drive.
 * Original retail Win95 may not export the extended API. */
static void space_contract(void)
{
 typedef BOOL (WINAPI *SPACE)(LPCSTR,PULARGE_INTEGER,PULARGE_INTEGER,PULARGE_INTEGER);
 union { FARPROC proc; SPACE query; } api;
 ULARGE_INTEGER available,total,actual;
 api.proc=GetProcAddress(GetModuleHandleA("KERNEL32.DLL"),"GetDiskFreeSpaceExA");
 if(!api.proc)return;
 receipt(26,0);
 if(!api.query("C:\\",&available,&total,NULL))fail(26);
 report[5]=total.LowPart;report[6]=total.HighPart;
 if(!total.QuadPart||available.QuadPart>total.QuadPart)fail(27);
 if(!api.query("C:\\",&available,&total,&actual))fail(28);
 if(total.LowPart!=report[5]||total.HighPart!=report[6])fail(29);
 report[7]=1;
}
static void unicode_root(void)
{
 static const WCHAR path[]=L"D:\\\x76ee\x5f55\\\x4e2d\x6587\x957f\x6587\x4ef6.bin";
 HANDLE file,search;
 DWORD got,i,prefix;
 WIN32_FIND_DATAA data;
 if(!WideCharToMultiByte(CP_ACP,0,path,-1,file_name,sizeof(file_name),0,0))fail(30);
 file=CreateFileA(file_name,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);
 if(file==INVALID_HANDLE_VALUE||!ReadFile(file,bytes,8,&got,0)||got!=8||!CloseHandle(file))fail(31);
 for(i=0;i<8;i++)if(bytes[i]!="ROOT-LFN"[i])fail(32);
 if(!WideCharToMultiByte(CP_ACP,0,L"D:\\\x76ee\x5f55\\",-1,pattern,sizeof(pattern),0,0))fail(33);
 prefix=lstrlenA(pattern);
 lstrcatA(pattern,"*.bin");
 search=FindFirstFileA(pattern,&data);
 if(search==INVALID_HANDLE_VALUE||lstrcmpA(data.cFileName,file_name+prefix))fail(34);
 if(FindNextFileA(search,&data)||GetLastError()!=ERROR_NO_MORE_FILES||!FindClose(search))fail(35);
 report[8]=1;
}
void entry(void)
{
 HANDLE file,search,device;DWORD n,got,index,count=0;WIN32_FIND_DATAA data;
 FILETIME stamp;SYSTEMTIME date={2020,5,0,6,12,0,0,0};
 static const WCHAR long_dir[]=L"C:\\LFN API \x4e2d\x6587";
 char image[MAX_PATH];
 BOOL timed=GetModuleFileNameA(NULL,image,sizeof(image)) && !lstrcmpiA(image,"C:\\TIMEDAPI.EXE");
#pragma warning(suppress:4996)
 report[0]=GetVersion();
 if(timed){
  DWORD start=GetTickCount();
  if((report[0]&0x800000ffu)!=0x80000004u)ExitProcess(91);
  while(!FindWindowA("Shell_TrayWnd",NULL)||!FindWindowA("Progman",NULL)){
   if(GetTickCount()-start>=30000)ExitProcess(92);
   Sleep(50);
  }
  report[9]=1;
 }
 log_file=CreateFileA("C:\\LFNAPI.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,0,0);
 if(log_file==INVALID_HANDLE_VALUE)ExitProcess(90);
 receipt(1,0);
 space_contract();
 device=CreateFileA("\\\\.\\LFNCMP95",0,0,0,OPEN_EXISTING,0,0);
 if(device==INVALID_HANDLE_VALUE)fail(2);
 if(!DeviceIoControl(device,1,0,0,before,sizeof(before),&got,0)||got!=sizeof(before))fail(2);
 if(!WideCharToMultiByte(CP_ACP,0,long_dir,-1,directory,sizeof(directory),0,0))fail(3);
 if(!CreateDirectoryA("C:\\LFNAPI~1",0)||!MoveFileA("C:\\LFNAPI~1",directory))fail(4);
 n=GetCurrentDirectoryA(sizeof(previous),previous);if(!n||n>=sizeof(previous))fail(5);
 if(!SetCurrentDirectoryA(directory))fail(6);
 n=GetCurrentDirectoryA(sizeof(current),current);if(!n||n>=sizeof(current)||lstrcmpiA(current,directory))fail(7);
 file=CreateFileA("relative long file.tmp",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_NEW,0,0);
 if(file==INVALID_HANDLE_VALUE)fail(8);
 if(!WriteFile(file,"LFN-data",8,&got,0)||got!=8||SetFilePointer(file,0,0,FILE_BEGIN)!=0)fail(9);
 if(!ReadFile(file,bytes,8,&got,0)||got!=8)fail(10);
 for(index=0;index<8;++index)if(bytes[index]!="LFN-data"[index])fail(10);
 if(!SystemTimeToFileTime(&date,&stamp)||!SetFileTime(file,0,0,&stamp))fail(11);
 if(!CloseHandle(file))fail(12);
 if(!SetCurrentDirectoryA(previous))fail(13);
 lstrcpyA(file_name,directory);lstrcatA(file_name,"\\relative long file.tmp");
 n=GetShortPathNameA(file_name,short_name,sizeof(short_name));if(!n||n>=sizeof(short_name))fail(14);
 file=CreateFileA(short_name,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);
 if(file==INVALID_HANDLE_VALUE||!ReadFile(file,bytes,8,&got,0)||got!=8||!CloseHandle(file))fail(15);
 lstrcpyA(pattern,directory);lstrcatA(pattern,"\\*.tmp");
 search=FindFirstFileA(pattern,&data);if(search==INVALID_HANDLE_VALUE)fail(16);
 do {if(lstrcmpA(data.cFileName,"relative long file.tmp"))fail(17);++count;}while(FindNextFileA(search,&data));
 if(GetLastError()!=ERROR_NO_MORE_FILES||count!=1||!FindClose(search))fail(18);
 if(!SetFileAttributesA(file_name,FILE_ATTRIBUTE_READONLY))fail(19);
 if(DeleteFileA(file_name)||GetLastError()!=ERROR_ACCESS_DENIED)fail(20);
 if(!SetFileAttributesA(file_name,FILE_ATTRIBUTE_NORMAL)||!DeleteFileA(file_name))fail(21);
 if(GetFileAttributesA(file_name)!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)fail(22);
 /* Retain an independently inspectable Unicode directory and byte witness. */
 lstrcpyA(file_name,directory);lstrcatA(file_name,"\\witness.bin");
 file=CreateFileA(file_name,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_NEW,0,0);
 if(file==INVALID_HANDLE_VALUE||!WriteFile(file,"LFN-data",8,&got,0)||got!=8||!CloseHandle(file))fail(23);
 unicode_root();
 if(!DeviceIoControl(device,1,0,0,after,sizeof(after),&got,0)||got!=sizeof(after))fail(24);
 report[3]=after[2]-before[2];report[4]=after[3]-before[3];
 if(!report[3]||!report[4])fail(25);
 CloseHandle(device);
 if(timed)report[10]=FindWindowA("Indicator",NULL)!=NULL;
 receipt(0,0);CloseHandle(log_file);
 /* WIN.INI run precedes some Run entries. Keep the actual API completion
    time, then synchronize with the registered indicator before shutdown. */
 if(timed && GetFileAttributesA("C:\\LFNIND.FLG")!=INVALID_FILE_ATTRIBUTES){
  HWND indicator=FindWindowA("Indicator",NULL);
  while(!indicator){Sleep(50);indicator=FindWindowA("Indicator",NULL);}
  SendMessageA(indicator,WM_NULL,0,0);
 }
 if(timed && !ExitWindowsEx(EWX_SHUTDOWN,0))ExitProcess(93);
 ExitProcess(0);
}
