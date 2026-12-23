#include <windows.h>
#include <winternl.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "common/base_srv/base_command.h"
#include <stdio.h>

#define REQUIRE(x) do { if (!(x)) {fprintf(stderr,"%d: %s\n",__LINE__,#x);return 1;} } while (0)
int main(void)
{
    BASE_API_MSG msg={0},caller={0};
    VDM_CHECK input={0};
    VDM_CHECK_RESULT result={STATUS_UNSUCCESSFUL,1,0};
    VDM_GET request={0};
    VDM_GET_RESULT reply;
    STARTUPINFOA startup,local;
    uint64_t direct;
    BYTE text[]="X\0";
    char cmd[4]="old",pif[1]={'?'};
    PBASE_GET_NEXT_VDM_COMMAND_MSG out=&caller.u.GetNextVDMCommand;
    REQUIRE(!OpenNtBaseDecodeCheckCommand(&input,&msg,&startup));
    for (int i=0;i<8;i++) {
        input.fields[i].data=text;
        input.fields[i].size=3;
        REQUIRE(OpenNtBaseDecodeCheckCommand(&input,&msg,&startup));
        input.fields[i].size=1;
        REQUIRE(!OpenNtBaseDecodeCheckCommand(&input,&msg,&startup));
        input.fields[i].size=3;
    }
    input.fields[BROKER_VDM_ENVIRONMENT].size=2;
    REQUIRE(!OpenNtBaseDecodeCheckCommand(&input,&msg,&startup));
    input.fields[BROKER_VDM_ENVIRONMENT].size=3;
    input.fields[0].size=65536;
    REQUIRE(!OpenNtBaseDecodeCheckCommand(&input,&msg,&startup));
    REQUIRE(!OpenNtBaseApplyCheckReply(&result,&caller.u.CheckVDM));
    puts("PASS: typed Check fields");

    request.capacity[0]=65536;
    REQUIRE(OpenNtBasePrepareGetCommand(&request,&msg,&startup,&reply)==ERROR_INVALID_PARAMETER);
    request.capacity[0]=4;
    request.capacity[4]=0xffffffffu;
    request.present=17;
    REQUIRE(OpenNtBasePrepareGetCommand(&request,&msg,&startup,&reply)==ERROR_ARITHMETIC_OVERFLOW);
    out->StartupInfo=&local;
    out->CmdLine=cmd; out->CmdLen=sizeof(cmd);
    out->PifFile=pif; out->PifLen=1;
    out->Title=cmd; /* Present with zero capacity. */
    REQUIRE(OpenNtBaseEncodeGetCommand(&caller,&request));
    REQUIRE(!OpenNtBasePrepareGetCommand(&request,&msg,&startup,&reply));
    REQUIRE(msg.u.GetNextVDMCommand.Title && !msg.u.GetNextVDMCommand.AppName);
    msg.u.GetNextVDMCommand.CmdLen=27;
    msg.u.GetNextVDMCommand.PifLen=0;
    OpenNtBaseFinishGetCommand(&msg,&reply);
    reply.direct=123;
    reply.fields[2].size=2;
    REQUIRE(!OpenNtBaseApplyGetCommand(&reply,&caller,&direct));
    REQUIRE(cmd[0]=='o' && out->CmdLen==4 && pif[0]=='?' && !direct);
    reply.fields[2].size=1;
    REQUIRE(OpenNtBaseApplyGetCommand(&reply,&caller,&direct));
    REQUIRE(!pif[0] && !out->PifLen && out->CmdLen==27 && direct==123);
    OpenNtBaseReleaseGetCommand(&reply);
    REQUIRE(!reply.fields[0].data);
    puts("PASS: typed Get capacities");
    return 0;
}
