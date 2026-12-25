#include <windows.h>
#include <winternl.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "common/base-srv/base_command_interface.h"
#include <stdio.h>

#define COMMON_BASE_SRV_TEST_REQUIRE(x) do { if (!(x)) {fprintf(stderr,"%d: %s\n",__LINE__,#x);return 1;} } while (0)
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
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_decode_check_command(&input,&msg,&startup));
    for (int i=0;i<8;i++) {
        input.fields[i].data=text;
        input.fields[i].size=3;
        COMMON_BASE_SRV_TEST_REQUIRE(common_base_srv_decode_check_command(&input,&msg,&startup));
        input.fields[i].size=1;
        COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_decode_check_command(&input,&msg,&startup));
        input.fields[i].size=3;
    }
    input.fields[COMMON_PROTOCOL_BROKER_VDM_ENVIRONMENT].size=2;
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_decode_check_command(&input,&msg,&startup));
    input.fields[COMMON_PROTOCOL_BROKER_VDM_ENVIRONMENT].size=3;
    input.fields[0].size=65536;
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_decode_check_command(&input,&msg,&startup));
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_apply_check_reply(&result,&caller.u.CheckVDM));
    puts("PASS: typed Check fields");

    request.capacity[0]=65536;
    COMMON_BASE_SRV_TEST_REQUIRE(common_base_srv_prepare_get_command(&request,&msg,&startup,&reply)==ERROR_INVALID_PARAMETER);
    request.capacity[0]=4;
    request.capacity[4]=0xffffffffu;
    request.present=17;
    COMMON_BASE_SRV_TEST_REQUIRE(common_base_srv_prepare_get_command(&request,&msg,&startup,&reply)==ERROR_ARITHMETIC_OVERFLOW);
    out->StartupInfo=&local;
    out->CmdLine=cmd; out->CmdLen=sizeof(cmd);
    out->PifFile=pif; out->PifLen=1;
    out->Title=cmd; /* Present with zero capacity. */
    COMMON_BASE_SRV_TEST_REQUIRE(common_base_srv_encode_get_command(&caller,&request));
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_prepare_get_command(&request,&msg,&startup,&reply));
    COMMON_BASE_SRV_TEST_REQUIRE(msg.u.GetNextVDMCommand.Title && !msg.u.GetNextVDMCommand.AppName);
    msg.u.GetNextVDMCommand.CmdLen=27;
    msg.u.GetNextVDMCommand.PifLen=0;
    common_base_srv_finish_get_command(&msg,&reply);
    reply.direct=123;
    reply.fields[2].size=2;
    COMMON_BASE_SRV_TEST_REQUIRE(!common_base_srv_apply_get_command(&reply,&caller,&direct));
    COMMON_BASE_SRV_TEST_REQUIRE(cmd[0]=='o' && out->CmdLen==4 && pif[0]=='?' && !direct);
    reply.fields[2].size=1;
    COMMON_BASE_SRV_TEST_REQUIRE(common_base_srv_apply_get_command(&reply,&caller,&direct));
    COMMON_BASE_SRV_TEST_REQUIRE(!pif[0] && !out->PifLen && out->CmdLen==27 && direct==123);
    common_base_srv_release_get_command(&reply);
    COMMON_BASE_SRV_TEST_REQUIRE(!reply.fields[0].data);
    puts("PASS: typed Get capacities");
    return 0;
}
