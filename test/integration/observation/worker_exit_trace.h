/* Diagnostic image only: record exit callers without changing their result. */
#include <windows.h>
#include <stdio.h>
#include <intrin.h>
extern unsigned int VdmExitCode;
extern unsigned short c_getDS(void),c_getDX(void);
extern int c_getPE(void);
extern unsigned char *Start_of_M_area;
extern unsigned long Length_of_M_area;
static int exit_guest_read(DWORD offset,void *buffer,SIZE_T bytes)
{
    SIZE_T count=0;
    return offset<=Length_of_M_area && bytes<=Length_of_M_area-offset &&
        ReadProcessMemory(GetCurrentProcess(),Start_of_M_area+offset,buffer,bytes,&count) && count==bytes;
}
static void worker_exit_trace(void *caller, void **stack)
{
    DWORD saved=GetLastError(),written;
    MEMORY_BASIC_INFORMATION region;
    char path[32768],line[2048];
    void *frames[32];
    USHORT count,index;
    HANDLE file;
    int used;
    DWORD size=GetEnvironmentVariableA("NTVDM_TEST_EXIT_TRACE",path,sizeof(path));
    if(!size || size>=sizeof(path))return;
    count=CaptureStackBackTrace(0,32,frames,NULL);
    used=sprintf_s(line,sizeof(line),"pid=%lu tid=%lu base=%p exit=%u tick=%llu\n",
        GetCurrentProcessId(),GetCurrentThreadId(),GetModuleHandleW(NULL),VdmExitCode,GetTickCount64());
    if(!c_getPE()) {
        WORD words[18];
        DWORD address=(DWORD)c_getDS()*16+c_getDX();
        if(exit_guest_read(address,words,sizeof(words))) {
            char image[261]={0};
            DWORD image_address=(DWORD)words[14]*16+words[15];
            DWORD bytes=words[16]<260?words[16]:260;
            if(!exit_guest_read(image_address,image,bytes))image[0]=0;
            used+=sprintf_s(line+used,sizeof(line)-used,
                "cmdinfo=%08lx return=%u tsr=%u batch=%u image=%s\n",
                address,words[7],words[12],words[13],image);
        }
    } else used+=sprintf_s(line+used,sizeof(line)-used,"guest-protected=1\n");
    for(index=0;index<count && used>0 && used<1800;++index)
        used+=sprintf_s(line+used,sizeof(line)-used,"frame=%u pc=%p\n",index,frames[index]);
    if(used>0)used+=sprintf_s(line+used,sizeof(line)-used,"caller=%p\n",caller);
    if(VirtualQuery(stack,&region,sizeof(region)) && region.State==MEM_COMMIT &&
       !(region.Protect&(PAGE_NOACCESS|PAGE_GUARD))) {
        for(index=0;index<32 && used>0 && used<1800 &&
            (char *)(stack+index+1)<=(char *)region.BaseAddress+region.RegionSize;++index)
            used+=sprintf_s(line+used,sizeof(line)-used,"stack=%u pc=%p\n",index,stack[index]);
    }
    file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
    if(file!=INVALID_HANDLE_VALUE){if(used>0)WriteFile(file,line,(DWORD)used,&written,NULL);CloseHandle(file);}
    SetLastError(saved);
}
