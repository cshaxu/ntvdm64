#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include "native_process.h"
#include "common/protocol/command_environment.h"
#include "lib-win32/process-launch/attributes.h"
#include <stdlib.h>
#include <wchar.h>

static PWSTR child_environment(VDM_TEXT block,HANDLE *caps)
{
    static const PCWSTR keys[]={L"NTVDM_FRONTEND_CAPABILITY=",
        L"NTVDM_EXECUTION_CONSOLE=",CONSOLE_COMMAND_STREAMS_WENTRY};
    /* Each replacement fits its key, two hex digits per byte and a NUL. */
    size_t room=block.size;
    if(caps[0])room+=wcslen(keys[0])+wcslen(keys[1])+4*sizeof(HANDLE)+2;
    PWSTR env=calloc(room,sizeof(WCHAR));
    if(!env)return NULL;
    PWSTR dst=env;
    for(PCWSTR p=block.data;*p;) {
        size_t len=wcslen(p)+1;
        unsigned k=0;
        while(k<ARRAYSIZE(keys) && _wcsnicmp(p,keys[k],wcslen(keys[k])))++k;
        if(k==ARRAYSIZE(keys)) {
            wmemcpy(dst,p,len);
            dst+=len;
        }
        p+=len;
    }
    if(caps[0])for(unsigned i=0;i<2;++i) {
        int n=swprintf_s(dst,room-(dst-env),L"%ls%llx",keys[i],(unsigned long long)(ULONG_PTR)caps[i]);
        if(n<0){free(env);return NULL;}
        dst+=n+1;
    }
    return env;
}

DWORD ntvwm_native_launch_start_suspended(const VDM_NATIVE *v,HANDLE sender,
    HANDLE frontend,HANDLE execution,PROCESS_INFORMATION *process)
{
    HANDLE self=GetCurrentProcess(),owners[5]={sender,sender,sender,self,self};
    HANDLE source[5]={NULL,NULL,NULL,frontend,execution},slots[5],list[5];
    STARTUPINFOEXW si={0};
    win32_process_attributes attrs={0};
    DWORD used=0,error=0;
    PWSTR env=NULL;
    *process=(PROCESS_INFORMATION){0};
    if((frontend==NULL)!=(execution==NULL))return ERROR_INVALID_PARAMETER;
    if(frontend==INVALID_HANDLE_VALUE || execution==INVALID_HANDLE_VALUE)return ERROR_INVALID_HANDLE;
    for(unsigned i=0;i<3;++i) {
        if(v->console_mask&(1u<<i)) {
            owners[i]=self;
            if(frontend)source[i]=GetStdHandle(i==0?STD_INPUT_HANDLE:i==1?STD_OUTPUT_HANDLE:STD_ERROR_HANDLE);
        } else source[i]=(HANDLE)(ULONG_PTR)v->standard[i];
    }
    /* Numeric handle equality is meaningful only within one source process. */
    for(unsigned i=0;i<5;++i) {
        slots[i]=source[i];
        if(!source[i] || source[i]==INVALID_HANDLE_VALUE)continue;
        unsigned j=0;
        while(j<i && (owners[j]!=owners[i] || source[j]!=source[i]))++j;
        if(j<i){slots[i]=slots[j];continue;}
        if(!DuplicateHandle(owners[i],source[i],self,&slots[i],0,TRUE,DUPLICATE_SAME_ACCESS)) {
            error=GetLastError();goto done;
        }
        list[used++]=slots[i];
        if(i<3 && !(v->console_mask&(1u<<i))) {
            DWORD type=GetFileType(slots[i]);
            if(type!=FILE_TYPE_DISK && type!=FILE_TYPE_PIPE && type!=FILE_TYPE_CHAR) {
                error=ERROR_INVALID_HANDLE;goto done;
            }
        }
    }
    env=child_environment(v->fields[3],slots+3);
    if(!env){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    error=win32_process_attributes_init(&attrs,used?PROC_THREAD_ATTRIBUTE_HANDLE_LIST:0,
        used?list:NULL,used*sizeof(HANDLE));
    if(error)goto done;
    si.lpAttributeList=attrs.list;
    si.StartupInfo.cb=sizeof(si);
    si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput=slots[0];
    si.StartupInfo.hStdOutput=slots[1];
    si.StartupInfo.hStdError=slots[2];
    if(!CreateProcessW(*v->fields[0].data?v->fields[0].data:NULL,v->fields[1].data,
        NULL,NULL,used!=0,CREATE_SUSPENDED|CREATE_UNICODE_ENVIRONMENT|EXTENDED_STARTUPINFO_PRESENT,
        env,v->fields[2].data,&si.StartupInfo,process))error=GetLastError();
done:
    win32_process_attributes_destroy(&attrs);
    free(env);
    while(used)CloseHandle(list[--used]);
    return error;
}
