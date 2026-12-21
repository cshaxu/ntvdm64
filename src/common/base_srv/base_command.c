/* Compose copied original command fields at the unavailable CSR transport
 * boundary. No selection, retry, resource duplication or record policy. */
#include <base.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "base_command.h"
#include "base_payload.h"
#include "base_startup.h"
#include <string.h>
#include <limits.h>
typedef struct check_prefix {
    broker_vdm_message_header header;
    broker_vdm_check_values values;
    broker_vdm_startup startup;
    uint32_t console_mode;
} check_prefix;
typedef char check_prefix_size[sizeof(check_prefix)==112?1:-1];

typedef struct check_reply {
    broker_vdm_message_header header;
    uint32_t task,state;
} check_reply;
typedef char check_reply_size[sizeof(check_reply)==40?1:-1];

static broker_vdm_message_header envelope(uint32_t operation,uint32_t request,
    uint32_t generation,uint32_t bytes)
{
    broker_vdm_message_header header={BROKER_VDM_MESSAGE_VERSION,bytes,operation,
        request,generation,0,0,bytes-sizeof(header)};
    return header;
}

BOOL OpenNtBaseEncodeCheckReply(const BASE_API_MSG *message,uint32_t request,uint32_t generation,
    void *output,uint32_t capacity,uint32_t *required)
{
    check_reply wire={0};
    if (!required) return FALSE;
    *required=0;
    if (!message || !request || !generation) return FALSE;
    wire.header=envelope(BROKER_VDM_CHECK,request,generation,sizeof(wire));
    wire.header.reply=1;
    wire.header.status=message->ReturnValue;
    if (NT_SUCCESS((NTSTATUS)message->ReturnValue)) {
        wire.task=message->u.CheckVDM.iTask;wire.state=message->u.CheckVDM.VDMState;
    }
    *required=sizeof(wire);
    if (!output) return TRUE;
    if (capacity<sizeof(wire)) return FALSE;
    memcpy(output,&wire,sizeof(wire));return TRUE;
}
BOOL OpenNtBaseApplyCheckReply(const void *input,uint32_t bytes,uint32_t generation,
    uint32_t request,PBASE_API_MSG message)
{
    check_reply wire;
    broker_vdm_message_header header;
    if (!message || bytes!=sizeof(wire) ||
        !broker_vdm_message_read(input,bytes,generation,1,&header) ||
        header.operation!=BROKER_VDM_CHECK || header.request_id!=request) return FALSE;
    memcpy(&wire,input,sizeof(wire));
    if (wire.state>0xffffu || (!NT_SUCCESS((NTSTATUS)header.status) && (wire.task || wire.state))) return FALSE;
    if (NT_SUCCESS((NTSTATUS)header.status)) {
        message->u.CheckVDM.iTask=wire.task;message->u.CheckVDM.VDMState=(USHORT)wire.state;
    }
    message->ReturnValue=header.status;
    return TRUE;
}
typedef struct get_prefix {
    broker_vdm_message_header header;
    broker_vdm_get_values values;
    broker_vdm_startup startup;
    common_dos_delivery observation;
} get_prefix;
typedef char get_prefix_size[sizeof(get_prefix)==112?1:-1];
/* GetNext requests reserve an output record. Only its presence is sent. */
static const broker_vdm_startup get_request_startup={1};

static BOOL valid_get(const broker_vdm_get_values *values)
{
    return values->drive<=USHRT_MAX && values->state<=USHRT_MAX &&
        values->from_bat<=UCHAR_MAX && values->standard_mask<=7;
}

static void decode_get(const broker_vdm_get_values *values,PBASE_GET_NEXT_VDM_COMMAND_MSG out)
{
    out->iTask=values->task;
    out->CodePage=values->code_page;
    out->dwCreationFlags=values->creation_flags;
    out->ExitCode=values->exit_code;
    out->CurrentDrive=(USHORT)values->drive;
    out->VDMState=(USHORT)values->state;
    out->fComingFromBat=(BOOLEAN)values->from_bat;
    /* Presence markers are replaced by authenticated attachments on receipt. */
    out->StdIn=(HANDLE)(ULONG_PTR)(values->standard_mask&1);
    out->StdOut=(HANDLE)(ULONG_PTR)((values->standard_mask>>1)&1);
    out->StdErr=(HANDLE)(ULONG_PTR)((values->standard_mask>>2)&1);
}

BOOL OpenNtBaseEncodeCheckCommand(const BASE_API_MSG *message, uint32_t request,
    uint32_t generation, void *output, uint32_t capacity, uint32_t *required)
{
    check_prefix prefix={0};
    uint32_t payloadBytes,room;
    BOOL encoded;
    if (!required) return FALSE;
    *required=0;
    if (!message || !request || !generation) return FALSE;
    /* A short payload reports its exact size without touching the output.
     * Never form a pointer past the caller's available prefix. */
    room=output && capacity>sizeof(prefix) ? capacity-sizeof(prefix) : 0;
    encoded=OpenNtBaseEncodeCheckPayload(&message->u.CheckVDM,
        room ? (unsigned char *)output+sizeof(prefix) : NULL,room,&payloadBytes);
    if (!payloadBytes || payloadBytes>UINT32_MAX-sizeof(prefix)) return FALSE;
    *required=sizeof(prefix)+payloadBytes;
    if (!output) return TRUE;
    if (!room || !encoded) return FALSE;
    /* iTask is output-only; VDMState is initialized to FALSE by BaseCheckVDM.
     * Neither caller scratch value is a command request field. */
    prefix.values.binary_type=message->u.CheckVDM.BinaryType;
    prefix.values.code_page=message->u.CheckVDM.CodePage;
    prefix.values.creation_flags=message->u.CheckVDM.dwCreationFlags;
    prefix.values.drive=message->u.CheckVDM.CurDrive;
    prefix.values.std_in=(uint32_t)(ULONG_PTR)message->u.CheckVDM.StdIn;
    prefix.values.std_out=(uint32_t)(ULONG_PTR)message->u.CheckVDM.StdOut;
    prefix.values.std_err=(uint32_t)(ULONG_PTR)message->u.CheckVDM.StdErr;
    if (message->u.CheckVDM.ConsoleHandle==OPENNT_BASE_CONSOLE_WOW)
        prefix.console_mode=2;
    else if (!message->u.CheckVDM.ConsoleHandle)
        prefix.console_mode=0;
    else
        prefix.console_mode=1;
    OpenNtBaseEncodeStartup(message->u.CheckVDM.StartupInfo,&prefix.startup);
    prefix.header=envelope(BROKER_VDM_CHECK,request,generation,*required);
    memcpy(output,&prefix,sizeof(prefix));
    return TRUE;
}

BOOL OpenNtBaseDecodeCheckCommand(void *input, uint32_t bytes, uint32_t generation,
    PBASE_API_MSG message, STARTUPINFOA *startup, uint32_t *request)
{
    check_prefix prefix;
    broker_vdm_message_header header;
    PBASE_CHECKVDM_MSG target;
    STARTUPINFOA decodedStartup;
    if (!message || !startup || !request || bytes<sizeof(prefix) ||
        !broker_vdm_message_read(input,bytes,generation,0,&header) ||
        header.operation!=BROKER_VDM_CHECK) return FALSE;
    memcpy(&prefix,input,sizeof(prefix));
    target=&message->u.CheckVDM;
    if (prefix.values.task || prefix.values.state || prefix.console_mode>2 ||
        prefix.values.drive>USHRT_MAX ||
        !OpenNtBaseDecodeStartup(&prefix.startup,&decodedStartup) ||
        !OpenNtBaseDecodeCheckPayload((unsigned char *)input+sizeof(prefix),
            bytes-sizeof(prefix),target)) return FALSE;
    target->iTask=0;
    target->VDMState=0;
    target->BinaryType=prefix.values.binary_type;
    target->CodePage=prefix.values.code_page;
    target->dwCreationFlags=prefix.values.creation_flags;
    target->CurDrive=(USHORT)prefix.values.drive;
    target->StartupInfo=prefix.startup.present?startup:NULL;
    target->ConsoleHandle=prefix.console_mode==2 ? OPENNT_BASE_CONSOLE_WOW :
        prefix.console_mode==1 ? OPENNT_BASE_CONSOLE_EXISTING : OPENNT_BASE_CONSOLE_NEW;
    target->StdIn=(HANDLE)(ULONG_PTR)prefix.values.std_in;
    target->StdOut=(HANDLE)(ULONG_PTR)prefix.values.std_out;
    target->StdErr=(HANDLE)(ULONG_PTR)prefix.values.std_err;
    *startup=decodedStartup;
    *request=header.request_id;
    return TRUE;
}

BOOL OpenNtBaseEncodeGetCommand(const BASE_API_MSG *message,uint32_t request,uint32_t generation,
    void *output,uint32_t capacity,uint32_t *required)
{
    get_prefix prefix={0};
    const uint32_t bytes=OPENNT_GET_REQUEST_BYTES;
    if (!required) return FALSE;
    *required=0;
    if (!message || !request || !generation || !message->u.GetNextVDMCommand.StartupInfo) return FALSE;
    *required=bytes;
    if (!output) return TRUE;
    if (capacity<bytes) return FALSE;
    /* Original vdm.c initializes only these scalar inputs. In particular,
     * StartupInfo is an output capture, not an initialized STARTUPINFO. */
    prefix.values.state=message->u.GetNextVDMCommand.VDMState;
    prefix.values.exit_code=message->u.GetNextVDMCommand.ExitCode;
    if (prefix.values.state & ASKING_FOR_PIF) prefix.values.task=message->u.GetNextVDMCommand.iTask;
    prefix.startup=get_request_startup;
    prefix.header=envelope(BROKER_VDM_GET_NEXT,request,generation,bytes);
    OpenNtBaseEncodeGetRequest(&message->u.GetNextVDMCommand,(unsigned char *)output+sizeof(prefix));
    memcpy(output,&prefix,sizeof(prefix));
    return TRUE;
}

DWORD OpenNtBasePrepareGetCommand(const void *input,uint32_t bytes,uint32_t generation,
    PBASE_API_MSG message,OPENNT_BASE_GET_COMMAND *state)
{
    get_prefix prefix;
    broker_vdm_message_header header;
    DWORD error;
    if (!message || !state || state->reply || bytes!=OPENNT_GET_REQUEST_BYTES ||
        !broker_vdm_message_read(input,bytes,generation,0,&header) ||
        header.operation!=BROKER_VDM_GET_NEXT) return ERROR_INVALID_PARAMETER;
    memcpy(&prefix,input,sizeof(prefix));
    if (prefix.observation.direct || memcmp(&prefix.startup,&get_request_startup,sizeof(prefix.startup)) ||
        prefix.values.code_page || prefix.values.creation_flags || prefix.values.drive || prefix.values.from_bat ||
        (!(prefix.values.state & ASKING_FOR_PIF) && prefix.values.task) ||
        !valid_get(&prefix.values)) return ERROR_INVALID_PARAMETER;
    error=OpenNtBasePrepareGetPayload((const unsigned char *)input+sizeof(prefix),
        &message->u.GetNextVDMCommand,sizeof(prefix),&state->reply,&state->reply_bytes);
    if (error) return error;
    decode_get(&prefix.values,&message->u.GetNextVDMCommand);
    state->request=header;
    ZeroMemory(&state->startup,sizeof(state->startup));
    state->startup.cb=sizeof(state->startup);
    message->u.GetNextVDMCommand.StartupInfo=&state->startup;
    return 0;
}

BOOL OpenNtBaseFinishGetCommand(const BASE_API_MSG *message,OPENNT_BASE_GET_COMMAND *state)
{
    get_prefix prefix={0};
    const BASE_GET_NEXT_VDM_COMMAND_MSG *result;
    if (!message || !state || !state->reply) return FALSE;
    result=&message->u.GetNextVDMCommand;
    prefix.values.task=result->iTask;
    prefix.values.code_page=result->CodePage;
    prefix.values.creation_flags=result->dwCreationFlags;
    prefix.values.exit_code=result->ExitCode;
    prefix.values.drive=result->CurrentDrive;
    prefix.values.state=result->VDMState;
    prefix.values.from_bat=result->fComingFromBat;
    prefix.values.standard_mask=(result->StdIn ? 1u : 0u) |
        (result->StdOut ? 2u : 0u) | (result->StdErr ? 4u : 0u);
    OpenNtBaseEncodeStartup(&state->startup,&prefix.startup);
    prefix.header=state->request;
    prefix.header.reply=1; prefix.header.status=message->ReturnValue;
    prefix.header.bytes=state->reply_bytes;
    prefix.header.payload_bytes=state->reply_bytes-sizeof(prefix.header);
    prefix.observation=state->observation;
    memcpy(state->reply,&prefix,sizeof(prefix));
    OpenNtBaseFinishGetPayload(&message->u.GetNextVDMCommand,
        (broker_vdm_payload_span *)((unsigned char *)state->reply+sizeof(prefix)));
    return TRUE;
}

BOOL OpenNtBaseApplyGetCommand(const void *input,uint32_t bytes,uint32_t generation,
    uint32_t request,PBASE_API_MSG message,uint64_t *direct)
{
    get_prefix prefix;
    broker_vdm_message_header header;
    STARTUPINFOA startup;
    *direct=0;
    if (!message || !message->u.GetNextVDMCommand.StartupInfo || bytes<sizeof(prefix) ||
        !broker_vdm_message_read(input,bytes,generation,1,&header) ||
        header.operation!=BROKER_VDM_GET_NEXT || header.request_id!=request) return FALSE;
    memcpy(&prefix,input,sizeof(prefix));
    if (prefix.startup.present!=1 ||
        !valid_get(&prefix.values) ||
        !OpenNtBaseDecodeStartup(&prefix.startup,&startup) ||
        !OpenNtBaseApplyGetPayload((const unsigned char *)input+sizeof(prefix),bytes-sizeof(prefix),
            &message->u.GetNextVDMCommand)) return FALSE;
    /* Every validation precedes publication, including buffer capacity. */
    decode_get(&prefix.values,&message->u.GetNextVDMCommand);
    *message->u.GetNextVDMCommand.StartupInfo=startup;
    message->ReturnValue=header.status;
    *direct=prefix.observation.direct;
    return TRUE;
}

void OpenNtBaseReleaseGetCommand(OPENNT_BASE_GET_COMMAND *state)
{
    if (!state) return;
    if (state->reply) HeapFree(GetProcessHeap(),0,state->reply);
    memset(state,0,sizeof(*state));
}
