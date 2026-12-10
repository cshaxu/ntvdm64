#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static struct {DWORD magic,opened,error,bytes,stats[6];LARGE_INTEGER freq;struct {LARGE_INTEGER a,b;} row[40];} report;
void __stdcall entry(void){HANDLE h,f;DWORD n;unsigned i;report.magic=0x38524d54;h=CreateFileA("\\\\.\\TMRCMP98",0,0,0,OPEN_EXISTING,0,0);report.opened=h!=INVALID_HANDLE_VALUE;report.error=GetLastError();QueryPerformanceFrequency(&report.freq);for(i=0;i<40;i++){QueryPerformanceCounter(&report.row[i].a);
__asm {mov eax,80000000h
mov ecx,4000
again:
bsf edx,eax
dec ecx
jnz again}
QueryPerformanceCounter(&report.row[i].b);if(i&1)Sleep(1);}
if(report.opened){DeviceIoControl(h,1,0,0,report.stats,sizeof(report.stats),&report.bytes,0);CloseHandle(h);}f=CreateFileA("C:\\WINDOWS\\PATCH\\TMRTEST.BIN",GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f!=INVALID_HANDLE_VALUE){WriteFile(f,&report,sizeof(report),&n,0);CloseHandle(f);}MessageBoxA(0,"Timer measurements saved.","TMRCMP98 probe",MB_OK);ExitProcess(0);}
