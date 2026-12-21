#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include "common/base_srv/base_command.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{ ++checks; if(!(x)){fprintf(stderr,"FAIL %d %s err=%lu\n",__LINE__,#x,GetLastError());exit(1);} }while(0)
static NTSTATUS status(DWORD e){return e?STATUS_UNSUCCESSFUL:STATUS_SUCCESS;}
static unsigned calls,checks;
static NTSTATUS check(PBASE_CHECKVDM_MSG c)
{
    BASE_API_MSG m={0},d={0};
    STARTUPINFOA s={0}; uint32_t n,id;
    unsigned char buffer[4096];
    m.u.CheckVDM=*c;
    CHECK(OpenNtBaseEncodeCheckCommand(&m,7,5,buffer,sizeof buffer,&n));
    CHECK(!OpenNtBaseDecodeCheckCommand(buffer,n,6,&d,&s,&id));
    CHECK(OpenNtBaseDecodeCheckCommand(buffer,n,5,&d,&s,&id)&&id==7);
    BASE_CHECKVDM_MSG *q=&d.u.CheckVDM;
    CHECK(!strcmp(q->AppName,c->AppName) && !strcmp(q->CmdLine,"/?\r\n") && q->CmdLen==5);
    CHECK(q->EnvLen==5 && !memcmp(q->Env,"A=B\0",5));
    CHECK(!strcmp(q->Reserved,"hotkey.42 test reserved") && !strcmp(q->Title,"Title") && !strcmp(q->Desktop,"default"));
    CHECK(q->ConsoleHandle==c->ConsoleHandle && q->StartupInfo==&s && s.wShowWindow==3);
    CHECK(!(s.dwFlags&STARTF_USEHOTKEY));
    CHECK(q->BinaryType==c->BinaryType && q->dwCreationFlags==c->dwCreationFlags);
    if(q->PifLen)CHECK(!strcmp(q->AppName,q->PifFile));
    q->VDMState=calls==0 ? VDM_NOT_PRESENT : VDM_PRESENT_AND_READY;
    q->iTask=50+(++calls);
    CHECK(OpenNtBaseEncodeCheckReply(&d,7,5,buffer,sizeof buffer,&n));
    CHECK(OpenNtBaseApplyCheckReply(buffer,n,5,7,&m));
    *c=m.u.CheckVDM;
    return m.ReturnValue;
}
int main(void){
    const int wide=sizeof(void*)==8;
    CHECK(sizeof(BASE_API_MSG)==(wide?184:116) && sizeof(BASE_CHECKVDM_MSG)==(wide?160:100) && sizeof(BASE_GET_NEXT_VDM_COMMAND_MSG)==(wide?160:104));
    ntvdm_base_transport t={.check=check,.status=status,.decode=BaseDecodeVdmRequest};
    ntvdm_base_bind_transport(&t);
    launcher_current()->ProcessParameters->ConsoleHandle=(HANDLE)1;
    for(int i=0;i<4;i++) {
        BASE_API_MSG reply={0}; ANSI_STRING e={5,5,"A=B\0"};ULONG task;
        STARTUPINFOW si={sizeof(si)};si.wShowWindow=3;si.dwFlags=STARTF_USEHOTKEY;
        si.hStdInput=(HANDLE)42;si.lpTitle=L"Title";si.lpReserved=L"test reserved";si.lpDesktop=L"default";
        ULONG kind=i==2?BINARY_TYPE_WIN16:i==3?BINARY_TYPE_DOS|BINARY_TYPE_DOS_PIF:BINARY_TYPE_DOS;
        CHECK(BaseCheckVDM(kind,L"MEM.EXE",L"\"some path\\MEM.EXE\" /?",NULL,&e,&reply,&task,i==3?CREATE_NEW_CONSOLE:0,&si));
        CHECK(task==51+i && reply.u.CheckVDM.VDMState==(i==0?VDM_NOT_PRESENT:VDM_PRESENT_AND_READY));
        CHECK(si.hStdInput==NULL && !(si.dwFlags&STARTF_USEHOTKEY));
    }
    CHECK(calls==4);
    ntvdm_base_bind_transport(NULL);
    HANDLE pipe[2],file[1],streams[3]={0};
    CHECK(CreatePipe(pipe,pipe+1,NULL,0));
    WCHAR path[MAX_PATH]; CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    file[0]=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(file[0]!=INVALID_HANDLE_VALUE);
    SetLastError(123);
    CHECK(!OpenNtBaseIsConsoleHandle(pipe[0]) && !OpenNtBaseIsConsoleHandle(file[0]));
    CHECK(OpenNtBaseIsConsoleHandle((HANDLE)7) && GetLastError()==123);
    CHECK(OpenNtBaseAdoptStandardHandles(streams,3,1,pipe,4,1,file)==ERROR_INVALID_DATA);
    CHECK(OpenNtBaseAdoptStandardHandles(streams,3,2,pipe,4,1,file)==ERROR_SUCCESS);
    CHECK(!pipe[0] && !pipe[1] && !file[0]);
    for(int i=0;i<3;i++){DWORD f;CHECK(GetHandleInformation(streams[i],&f) && (f&HANDLE_FLAG_INHERIT));CHECK(CloseHandle(streams[i]));}
    printf("native capture bits=%zu checks=%u failures=0\n",sizeof(void*)*8,checks);
    puts("PASS: real D command and reply codec, simulated endpoint, named-field and pipe/file ownership");
}
