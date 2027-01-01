#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/base/base_client_interface.h"
#include "compat/base/base_transport_interface.h"
#include "common/base-srv/base_command_interface.h"
#include <stdio.h>
#include <stdlib.h>
#define COMPAT_BASE_TEST_CHECK(x) do{ ++compat_base_test_checks; if(!(x)){fprintf(stderr,"FAIL %d %s err=%lu\n",__LINE__,#x,GetLastError());exit(1);} }while(0)
static NTSTATUS compat_base_test_status(DWORD e){return e?STATUS_UNSUCCESSFUL:STATUS_SUCCESS;}
static unsigned compat_base_test_calls,compat_base_test_checks;
static NTSTATUS compat_base_test_check(PBASE_CHECKVDM_MSG c)
{
    BASE_API_MSG d={0};
    STARTUPINFOA s={0};
    VDM_CHECK input;
    VDM_CHECK_RESULT result;
    common_base_srv_encode_check_command(c,&input);
    COMPAT_BASE_TEST_CHECK(common_base_srv_decode_check_command(&input,&d,&s));
    BASE_CHECKVDM_MSG *q=&d.u.CheckVDM;
    COMPAT_BASE_TEST_CHECK(!strcmp(q->AppName,c->AppName) && !strcmp(q->CmdLine,"/?\r\n") && q->CmdLen==5);
    COMPAT_BASE_TEST_CHECK(q->CurDirectoryLen && !strcmp(q->CurDirectory,c->CurDirectory) && q->CurDrive==c->CurDrive);
    COMPAT_BASE_TEST_CHECK(q->EnvLen==5 && !memcmp(q->Env,"A=B\0",5));
    COMPAT_BASE_TEST_CHECK(!strcmp(q->Reserved,"hotkey.42 test reserved") && !strcmp(q->Title,"Title") && !strcmp(q->Desktop,"default"));
    COMPAT_BASE_TEST_CHECK(c->ConsoleHandle==(compat_base_test_calls==2?INVALID_HANDLE_VALUE:compat_base_test_calls==1?(HANDLE)1:NULL));
    COMPAT_BASE_TEST_CHECK(q->ConsoleHandle==c->ConsoleHandle && q->StartupInfo==&s && s.wShowWindow==3);
    COMPAT_BASE_TEST_CHECK(!(s.dwFlags&STARTF_USEHOTKEY));
    COMPAT_BASE_TEST_CHECK(q->BinaryType==c->BinaryType && q->dwCreationFlags==c->dwCreationFlags);
    if(q->PifLen)COMPAT_BASE_TEST_CHECK(!strcmp(q->AppName,q->PifFile));
    q->VDMState=compat_base_test_calls==0 ? VDM_NOT_PRESENT : VDM_PRESENT_AND_READY;
    q->iTask=50+(++compat_base_test_calls);
    common_base_srv_check_result(&d,&result);
    COMPAT_BASE_TEST_CHECK(common_base_srv_apply_check_reply(&result,c));
    return result.status;
}
int main(void){
    const int wide=sizeof(void*)==8;
    COMPAT_BASE_TEST_CHECK(sizeof(BASE_API_MSG)==(wide?184:116) && sizeof(BASE_CHECKVDM_MSG)==(wide?160:100) && sizeof(BASE_GET_NEXT_VDM_COMMAND_MSG)==(wide?160:104));
    compat_base_transport t={.check=compat_base_test_check,.status=compat_base_test_status};
    compat_base_bind_transport(&t);
    for(int i=0;i<4;i++) {
        BASE_API_MSG reply={0}; ANSI_STRING e={5,5,"A=B\0"};ULONG task;
        STARTUPINFOW si={sizeof(si)};si.wShowWindow=3;si.dwFlags=STARTF_USEHOTKEY;
        si.hStdInput=(HANDLE)42;si.lpTitle=L"Title";si.lpReserved=L"test reserved";si.lpDesktop=L"default";
        ULONG kind=i==2?BINARY_TYPE_WIN16:i==3?BINARY_TYPE_DOS|BINARY_TYPE_DOS_PIF:BINARY_TYPE_DOS;
        COMPAT_BASE_TEST_CHECK(BaseCheckVDM(kind,L"MEM.EXE",L"\"some path\\MEM.EXE\" /?",NULL,&e,&reply,&task,i==3?CREATE_NEW_CONSOLE:0,i!=0,&si));
        COMPAT_BASE_TEST_CHECK(task==51+i && reply.u.CheckVDM.VDMState==(i==0?VDM_NOT_PRESENT:VDM_PRESENT_AND_READY));
        COMPAT_BASE_TEST_CHECK(si.hStdInput==NULL && !(si.dwFlags&STARTF_USEHOTKEY));
    }
    COMPAT_BASE_TEST_CHECK(compat_base_test_calls==4);
    compat_base_bind_transport(NULL);
    HANDLE pipe[3]={0},file[3]={0},streams[3]={0};
    COMPAT_BASE_TEST_CHECK(CreatePipe(pipe,pipe+1,NULL,0));
    WCHAR path[MAX_PATH]; COMPAT_BASE_TEST_CHECK(GetModuleFileNameW(NULL,path,MAX_PATH));
    file[0]=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    COMPAT_BASE_TEST_CHECK(file[0]!=INVALID_HANDLE_VALUE);
    SetLastError(123);
    COMPAT_BASE_TEST_CHECK(!compat_base_is_console_handle(pipe[0]) && !compat_base_is_console_handle(file[0]));
    COMPAT_BASE_TEST_CHECK(compat_base_is_console_handle((HANDLE)7) && GetLastError()==123);
    COMPAT_BASE_TEST_CHECK(compat_base_adopt_standard_handles(streams,pipe,file)==ERROR_INVALID_DATA);
    file[2]=file[0];file[0]=NULL;
    COMPAT_BASE_TEST_CHECK(compat_base_adopt_standard_handles(streams,pipe,file)==ERROR_SUCCESS);
    COMPAT_BASE_TEST_CHECK(!pipe[0] && !pipe[1] && !file[2]);
    for(int i=0;i<3;i++){DWORD f;COMPAT_BASE_TEST_CHECK(GetHandleInformation(streams[i],&f) && (f&HANDLE_FLAG_INHERIT));COMPAT_BASE_TEST_CHECK(CloseHandle(streams[i]));}
    printf("native capture bits=%zu checks=%u failures=0\n",sizeof(void*)*8,compat_base_test_checks);
    puts("PASS: real D command and reply codec, simulated endpoint, named-field and pipe/file ownership");
}
