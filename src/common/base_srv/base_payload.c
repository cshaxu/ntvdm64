/* Native-field binding for original basemsg.h BASE_CHECKVDM_MSG. Original
 * capture/copy policy stays in vdm.c/srvvdm.c; only unavailable CSR address
 * translation is replaced by explicitly copied, lifetime-bounded bytes. */
#include <base.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include "base_payload.h"
#include <string.h>
#define CHECK_FIELDS(X) \
    X(0,CmdLine,CmdLen,USHORT) X(1,AppName,AppLen,USHORT) \
    X(2,PifFile,PifLen,USHORT) X(3,CurDirectory,CurDirectoryLen,USHORT) \
    X(4,Env,EnvLen,ULONG) X(5,Desktop,DesktopLen,ULONG) \
    X(6,Title,TitleLen,ULONG) X(7,Reserved,ReservedLen,ULONG)

BOOL OpenNtBaseEncodeCheckPayload(const BASE_CHECKVDM_MSG *message,
    void *output, uint32_t capacity, uint32_t *required)
{
    broker_vdm_payload_input input[BROKER_VDM_PAYLOAD_FIELDS];
    if (!message) { if (required) *required=0; return FALSE; }
#define ENCODE(i,p,n,t) input[i].present=message->p!=NULL; input[i].length=message->n; \
    input[i].data_bytes=message->p?message->n:0; input[i].data=message->p;
    CHECK_FIELDS(ENCODE)
#undef ENCODE
    return broker_vdm_payload_encode(input,output,capacity,required);
}

BOOL OpenNtBaseDecodeCheckPayload(void *payload, uint32_t bytes,
    PBASE_CHECKVDM_MSG message)
{
    broker_vdm_payload_span spans[BROKER_VDM_PAYLOAD_FIELDS];
    uint32_t i;
    if (!message || !broker_vdm_payload_validate(payload,bytes)) return FALSE;
    memcpy(spans,payload,sizeof(spans));
    for (i=0;i<BROKER_VDM_PAYLOAD_FIELDS;++i) {
        if (spans[i].length!=spans[i].data_bytes ||
            (i<4 && spans[i].length>0xffffu)) return FALSE;
        if (spans[i].present) {
            const unsigned char *data=(const unsigned char *)payload+spans[i].offset;
            if (!spans[i].length || data[spans[i].length-1]!=0) return FALSE;
            /* Original BaseCreateVDMEnvironment emits one NUL for an empty
             * environment; nonempty entries end in a double NUL. */
            if (i==BROKER_VDM_ENVIRONMENT && spans[i].length>1 &&
                data[spans[i].length-2]!=0) return FALSE;
        }
    }
    if (!spans[BROKER_VDM_COMMAND].present) return FALSE;
#define DECODE(i,p,n,t) message->p=spans[i].present? \
    (PCHAR)payload+spans[i].offset:NULL; \
    message->n=(t)spans[i].length;
    CHECK_FIELDS(DECODE)
#undef DECODE
    return TRUE;
}
BOOL OpenNtBaseApplyGetPayload(const void *payload, uint32_t bytes,
    PBASE_GET_NEXT_VDM_COMMAND_MSG message)
{
    broker_vdm_payload_span spans[BROKER_VDM_PAYLOAD_FIELDS];
    if (!message || !broker_vdm_payload_validate(payload,bytes)) return FALSE;
    memcpy(spans,payload,sizeof(spans));
#define CHECK_REPLY(i,p,n,t) if (spans[i].present!=(uint32_t)(message->p!=NULL) || \
    spans[i].data_bytes>message->n || (i<4 && spans[i].length>0xffffu)) return FALSE;
    CHECK_FIELDS(CHECK_REPLY)
#undef CHECK_REPLY
#define APPLY_REPLY(i,p,n,t) if (spans[i].data_bytes) \
    memcpy(message->p,(const unsigned char *)payload+spans[i].offset,spans[i].data_bytes); \
    message->n=(t)spans[i].length;
    CHECK_FIELDS(APPLY_REPLY)
#undef APPLY_REPLY
    return TRUE;
}
void OpenNtBaseEncodeGetRequest(const BASE_GET_NEXT_VDM_COMMAND_MSG *message,void *output)
{
    broker_vdm_payload_span spans[BROKER_VDM_PAYLOAD_FIELDS]={0};
#define GET_REQUEST(i,p,n,t) spans[i].present=message->p!=NULL; spans[i].length=message->n;
    CHECK_FIELDS(GET_REQUEST)
#undef GET_REQUEST
    memcpy(output,spans,sizeof(spans));
}

DWORD OpenNtBasePrepareGetPayload(const void *payload,
    PBASE_GET_NEXT_VDM_COMMAND_MSG message, uint32_t prefix_bytes, void **reply, uint32_t *reply_bytes)
{
    broker_vdm_payload_span spans[BROKER_VDM_PAYLOAD_FIELDS];
    uint32_t i,total=sizeof(spans);
    unsigned char *storage;
    /* The command checked the exact request size. No data follows these spans. */
    memcpy(spans,payload,sizeof(spans));
    for (i=0;i<BROKER_VDM_PAYLOAD_FIELDS;++i) {
        if (spans[i].present>1 || spans[i].data_bytes || spans[i].offset ||
            (i<4 && spans[i].length>0xffffu)) return ERROR_INVALID_PARAMETER;
        if (!spans[i].present || !spans[i].length) continue;
        if (spans[i].length>UINT32_MAX-total) return ERROR_ARITHMETIC_OVERFLOW;
        spans[i].offset=total;
        spans[i].data_bytes=spans[i].length;
        total+=spans[i].length;
    }
    if (prefix_bytes>UINT32_MAX-total) return ERROR_ARITHMETIC_OVERFLOW;
    storage=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,prefix_bytes+total);
    if (!storage) return ERROR_NOT_ENOUGH_MEMORY;
    *reply=storage;
    *reply_bytes=prefix_bytes+total;
    storage+=prefix_bytes;
    memcpy(storage,spans,sizeof(spans));
#define GET_BUFFER(i,p,n,t) message->p=spans[i].present? \
    (PCHAR)storage+(spans[i].data_bytes?spans[i].offset:sizeof(spans)):NULL; message->n=(t)spans[i].length;
    CHECK_FIELDS(GET_BUFFER)
#undef GET_BUFFER
    return ERROR_SUCCESS;
}

void OpenNtBaseFinishGetPayload(const BASE_GET_NEXT_VDM_COMMAND_MSG *message,
    broker_vdm_payload_span *spans)
{
#define GET_RESULT(i,p,n,t) spans[i].length=message->n;
    CHECK_FIELDS(GET_RESULT)
#undef GET_RESULT
}
#undef CHECK_FIELDS
