#pragma once
#include <windows.h>
/* x86 DLC contract, XP a2f6d7c93aa4 sdk/inc/dlcapi.h. Only VDM-facing ABI fields. */
#define LLC_DIR_INTERRUPT 0x00
#define LLC_DIR_OPEN_ADAPTER 0x03
#define LLC_DIR_CLOSE_ADAPTER 0x04
#define LLC_DIR_SET_GROUP_ADDRESS 0x06
#define LLC_DIR_SET_FUNCTIONAL_ADDRESS 0x07
#define LLC_DIR_READ_LOG 0x08
#define LLC_TRANSMIT_DIR_FRAME 0x0A
#define LLC_TRANSMIT_I_FRAME 0x0B
#define LLC_TRANSMIT_UI_FRAME 0x0D
#define LLC_TRANSMIT_XID_CMD 0x0E
#define LLC_TRANSMIT_XID_RESP_FINAL 0x0F
#define LLC_TRANSMIT_XID_RESP_NOT_FINAL 0x10
#define LLC_TRANSMIT_TEST_CMD 0x11
#define LLC_DLC_RESET 0x14
#define LLC_DLC_OPEN_SAP 0x15
#define LLC_DLC_CLOSE_SAP 0x16
#define LLC_DLC_REALLOCATE_STATIONS 0x17
#define LLC_DLC_OPEN_STATION 0x19
#define LLC_DLC_CLOSE_STATION 0x1A
#define LLC_DLC_CONNECT_STATION 0x1B
#define LLC_DLC_MODIFY 0x1C
#define LLC_DLC_FLOW_CONTROL 0x1D
#define LLC_DLC_STATISTICS 0x1E
#define LLC_DIR_INITIALIZE 0x20
#define LLC_DIR_STATUS 0x21
#define LLC_DIR_TIMER_SET 0x22
#define LLC_DIR_TIMER_CANCEL 0x23
#define LLC_BUFFER_GET 0x26
#define LLC_BUFFER_FREE 0x27
#define LLC_RECEIVE 0x28
#define LLC_RECEIVE_CANCEL 0x29
#define LLC_RECEIVE_MODIFY 0x2A
#define LLC_DIR_TIMER_CANCEL_GROUP 0x2C
#define LLC_DIR_SET_EXCEPTION_FLAGS 0x2D
#define LLC_BUFFER_CREATE 0x30
#define LLC_READ 0x31
#define LLC_DIR_CLOSE_DIRECT 0x34
#define LLC_DIR_OPEN_DIRECT 0x35
#define LLC_RESET_LOCAL_BUSY_USER 0x80
#define LLC_RESET_LOCAL_BUSY_BUFFER 0xC0
#define LLC_SET_LOCAL_BUSY_USER 0
#define LLC_OPTION_READ_ALL 2
#define LLC_EVENT_STATUS_CHANGE 0x0008
#define LLC_EVENT_RECEIVE_DATA 0x0004
#define LLC_EVENT_TRANSMIT_COMPLETION 0x0002
#define LLC_EVENT_COMMAND_COMPLETION 0x0001
#define LLC_READ_ALL_EVENTS 0x007F
#define LLC_INDICATE_LOCAL_STATION_BUSY 0x0001
#define LLC_CONTIGUOUS_MAC 0x80
#define LLC_CONTIGUOUS_DATA 0x40
#define LLC_CHAIN_XMIT_COMMANDS_ON_SAP 2
#define LLC_FIRST_DATA_SEGMENT 0x01
#define LLC_NEXT_DATA_SEGMENT 0x02
typedef int ACSLAN_STATUS;
typedef enum {
    LLC_DIRECT_TRANSMIT=0x0000,
    LLC_I_FRAME=0x0004,
    LLC_UI_FRAME=0x0006,
    LLC_XID_COMMAND_POLL=0x0008,
    LLC_XID_RESPONSE_FINAL=0x000C,
    LLC_XID_RESPONSE_NOT_FINAL=0x000E,
    LLC_TEST_COMMAND_POLL=0x0016,
    LLC_STATUS_SUCCESS=0x00,
    LLC_STATUS_INVALID_COMMAND=0x01,
    LLC_STATUS_DUPLICATE_COMMAND=0x02,
    LLC_STATUS_ADAPTER_OPEN=0x03,
    LLC_STATUS_PARAMETER_MISSING=0x05,
    LLC_STATUS_INVALID_OPTION=0x06,
    LLC_STATUS_COMMAND_CANCELLED_FAILURE=0x07,
    LLC_STATUS_ADAPTER_NOT_INITIALIZED=0x09,
    LLC_STATUS_NO_MEMORY=0x12,
    LLC_STATUS_BUFFER_SIZE_EXCEEDED=0x16,
    LLC_STATUS_INVALID_BUFFER_LENGTH=0x18,
    LLC_STATUS_INVALID_PARAMETER_TABLE=0x1B,
    LLC_STATUS_INVALID_ADAPTER=0x1D,
    LLC_STATUS_LOST_DATA_NO_BUFFERS=0x20,
    LLC_STATUS_LOST_DATA_INADEQUATE_SPACE=0x21,
    LLC_STATUS_TRANSMIT_ERROR=0x23,
    LLC_STATUS_INVALID_STATION_ID=0x40,
    LLC_STATUS_PENDING=0xFF,
} LLC_STATUS;

typedef union _LLC_PARMS LLC_PARMS,*PLLC_PARMS;
typedef union _LLC_BUFFER LLC_BUFFER,*PLLC_BUFFER;
typedef struct txbuf {
    struct txbuf *pNext;
    WORD usReserved1,cbBuffer,usReserved2,cbUserData;
    BYTE auchData[];
} *PLLC_XMIT_BUFFER;
typedef struct _LLC_CCB {
    BYTE uchAdapterNumber,uchDlcCommand,uchDlcStatus,uchReserved1;
    struct _LLC_CCB *pNext;
    DWORD ulCompletionFlag;
    union {
        PLLC_PARMS pParameterTable;
        struct { WORD usStationId,usParameter; } dlc;
        struct { WORD usParameter0,usParameter1; } dir;
        DWORD ulParameter;
        BYTE auchBuffer[4];
    } u;
    HANDLE hCompletionEvent;
    BYTE uchReserved2,uchReadFlag;
    WORD usReserved3;
} LLC_CCB,*PLLC_CCB;
union _LLC_BUFFER {
    PLLC_BUFFER pNext;
    struct { PLLC_BUFFER pNextBuffer; WORD cbFrame,cbBuffer,offUserData,cbUserData; } Next;
    struct {
        PLLC_BUFFER pNextBuffer;
        WORD cbFrame,cbBuffer,offUserData,cbUserData,usStationId;
        BYTE uchOptions,uchMsgType;
        WORD cBuffersLeft;
        BYTE uchRcvFS,uchAdapterNumber;
        PLLC_BUFFER pNextFrame;
        BYTE cbLanHeader,cbDlcHeader,auchLanHeader[32],auchDlcHeader[4];
        WORD usPadding;
    } NotContiguous;
    struct {
        PLLC_BUFFER pNextBuffer;
        WORD cbFrame,cbBuffer,offUserData,cbUserData,usStationId;
        BYTE uchOptions,uchMsgType;
        WORD cBuffersLeft;
        BYTE uchRcvFS,uchAdapterNumber;
        PLLC_BUFFER pNextFrame;
    } Contiguous;
};

typedef struct {
    HANDLE hBufferPool;
    PVOID pBuffer;
    DWORD cbBufferSize,cbMinimumSizeThreshold;
} LLC_BUFFER_CREATE_PARMS;
typedef struct {
    WORD usReserved1,cBuffersLeft;
    DWORD ulReserved;
    PLLC_XMIT_BUFFER pFirstBuffer;
} LLC_BUFFER_FREE_PARMS;
typedef struct {
    WORD usReserved1,cBuffersLeft,cBuffersToGet,cbBufferSize;
    PLLC_XMIT_BUFFER pFirstBuffer;
} LLC_BUFFER_GET_PARMS;
typedef struct {
    WORD usStationId,usReserved;
    PUCHAR pRoutingInfo;
} LLC_DLC_CONNECT_PARMS;
typedef struct {
    WORD usRes,usStationId;
    BYTE uchT1,uchT2,uchTi,uchMaxOut,uchMaxIn,uchMaxOutIncr,uchMaxRetryCnt,uchReserved1;
    WORD usMaxInfoFieldLength;
    BYTE uchAccessPriority,auchReserved3[4],cGroupCount;
    PUCHAR pGroupList;
} LLC_DLC_MODIFY_PARMS;
typedef struct {
    WORD usStationId,usUserStatValue;
    BYTE uchT1,uchT2,uchTi,uchMaxOut,uchMaxIn,uchMaxOutIncr,uchMaxRetryCnt,uchMaxMembers;
    WORD usMaxI_Field;
    BYTE uchSapValue,uchOptionsPriority,uchcStationCount,uchReserved2[2],cGroupCount;
    PUCHAR pGroupList;
    DWORD DlcStatusFlags;
    BYTE uchReserved3[8],cLinkStationsAvail;
} LLC_DLC_OPEN_SAP_PARMS;
typedef struct {
    WORD usSapStationId,usLinkStationId;
    BYTE uchT1,uchT2,uchTi,uchMaxOut,uchMaxIn,uchMaxOutIncr,uchMaxRetryCnt,uchRemoteSap;
    WORD usMaxI_Field;
    BYTE uchAccessPriority;
    PVOID pRemoteNodeAddress;
} LLC_DLC_OPEN_STATION_PARMS;
typedef struct {
    WORD usStationId;
    BYTE uchOption,uchStationCount,uchStationsAvailOnAdapter,uchStationsAvailOnSap,uchTotalStationsOnAdapter,uchTotalStationsOnSap;
} LLC_DLC_REALLOCATE_PARMS;
typedef struct {
    WORD usStationId,cBufferThreshold;
    PVOID AlertEvent;
} LLC_DLC_SET_THRESHOLD_PARMS;
typedef struct {
    PVOID TraceBuffer;
    DWORD TraceBufferSize,TraceFlags;
} LLC_TRACE_INITIALIZE_PARMS;
typedef struct {
    WORD usStationId,cbLogBufSize;
    PVOID pLogBuf;
    WORD usActLogLength;
    BYTE uchOptions;
} LLC_DLC_STATISTICS_PARMS;
typedef struct {
    WORD usBringUps;
    BYTE Reserved[30];
} LLC_DIR_INITIALIZE_PARMS;
typedef struct {
    WORD usOpenErrorCode,usOpenOptions;
    BYTE auchNodeAddress[6],auchGroupAddress[4],auchFunctionalAddress[4];
    WORD usReserved1,usReserved2,usMaxFrameSize,usReserved3[4],usBringUps,InitWarnings,usReserved4[3];
} LLC_ADAPTER_OPEN_PARMS,*PLLC_ADAPTER_OPEN_PARMS;
typedef struct {
    BYTE uchDlcMaxSaps,uchDlcMaxStations,uchDlcMaxGroupSaps,uchDlcMaxGroupMembers,uchT1_TickOne,uchT2_TickOne,uchTi_TickOne,uchT1_TickTwo,uchT2_TickTwo,uchTi_TickTwo;
} LLC_DLC_PARMS,*PLLC_DLC_PARMS;
typedef struct {
    PVOID hBufferPool,pSecurityDescriptor;
    int LlcEthernetType;
} LLC_EXTENDED_ADAPTER_PARMS,*PLLC_EXTENDED_ADAPTER_PARMS;
typedef struct {
    PLLC_ADAPTER_OPEN_PARMS pAdapterParms;
    PLLC_EXTENDED_ADAPTER_PARMS pExtendedParms;
    PLLC_DLC_PARMS pDlcParms;
    PVOID pReserved1;
} LLC_DIR_OPEN_ADAPTER_PARMS;
typedef struct {
    WORD Reserved[4],usOpenOptions,usEthernetType;
    DWORD ulProtocolTypeMask,ulProtocolTypeMatch;
    WORD usProtocolTypeOffset;
} LLC_DIR_OPEN_DIRECT_PARMS;
typedef struct {
    WORD usTypeId,cbLogBuffer;
    PVOID pLogBuffer;
    WORD cbActualLength;
} LLC_DIR_READ_LOG_PARMS;
typedef struct {
    DWORD ulAdapterCheckFlag,ulNetworkStatusFlag,ulPcErrorFlag,ulSystemActionFlag;
} LLC_DIR_SET_EFLAG_PARMS;
typedef struct {
    BYTE auchPermanentAddress[6],auchNodeAddress[6],auchGroupAddress[4],auchFunctAddr[4],uchMaxSap,uchOpenSaps,uchMaxStations,uchOpenStation,uchAvailStations,uchAdapterConfig,auchReserved1[10];
    DWORD ulReserved1,ulReserved2,ulMaxFrameLength;
    WORD usLastNetworkStatus,usAdapterType;
} LLC_DIR_STATUS_PARMS;
typedef struct {
    WORD usStationId;
    BYTE uchOptionIndicator,uchEventSet,uchEvent,uchCriticalSubset;
    DWORD ulNotificationFlag;
    union { struct { WORD usCcbCount;
    PLLC_CCB pCcbCompletionList;
    WORD usBufferCount;
    PLLC_BUFFER pFirstBuffer;
    WORD usReceivedFrameCount;
    PLLC_BUFFER pReceivedFrame;
    WORD usEventErrorCode,usEventErrorData[3];
    } Event;
    struct { WORD usStationId,usDlcStatusCode;
    BYTE uchFrmrData[5],uchAccessPritority,uchRemoteNodeAddress[6],uchRemoteSap,uchReserved;
    WORD usUserStatusValue;
    } Status;
    } Type;
} LLC_READ_PARMS,*PLLC_READ_PARMS;
typedef struct {
    WORD usStationId;
    BYTE uchTransmitFs,uchRemoteSap;
    PLLC_XMIT_BUFFER pXmitQueue1,pXmitQueue2;
    WORD cbBuffer1,cbBuffer2;
    PVOID pBuffer1,pBuffer2;
    BYTE uchXmitReadOption;
} LLC_TRANSMIT_PARMS;
typedef struct {
    BYTE eSegmentType,boolFreeBuffer;
    WORD cbBuffer;
    PVOID pBuffer;
} LLC_TRANSMIT_DESCRIPTOR,*PLLC_TRANSMIT_DESCRIPTOR;
typedef struct {
    LLC_CCB Ccb;
    WORD usStationId,usFrameType;
    BYTE uchRemoteSap,uchXmitReadOption,Reserved2[2];
    DWORD cXmitBufferCount;
    LLC_TRANSMIT_DESCRIPTOR aXmitBuffer[1];
} LLC_TRANSMIT2_COMMAND;
union _LLC_PARMS {
    struct { WORD usStationId,usUserLength; DWORD ulReceiveFlag; PLLC_BUFFER pFirstBuffer; BYTE uchOptions,auchReserved1[3],uchRcvReadOption; } Receive;
    LLC_BUFFER_FREE_PARMS BufferFree;
    LLC_BUFFER_GET_PARMS BufferGet;
    LLC_DLC_CONNECT_PARMS DlcConnectStation;
    LLC_DLC_MODIFY_PARMS DlcModify;
    LLC_DLC_OPEN_SAP_PARMS DlcOpenSap;
    LLC_DLC_OPEN_STATION_PARMS DlcOpenStation;
    LLC_DLC_REALLOCATE_PARMS DlcReallocate;
    LLC_DLC_SET_THRESHOLD_PARMS DlcSetThreshold;
    LLC_DLC_STATISTICS_PARMS DlcStatistics;
    LLC_DIR_INITIALIZE_PARMS DirInitialize;
    LLC_DIR_OPEN_ADAPTER_PARMS DirOpenAdapter;
    LLC_DIR_OPEN_DIRECT_PARMS DirOpenDirect;
    LLC_DIR_READ_LOG_PARMS DirReadLog;
    LLC_DIR_STATUS_PARMS DirStatus;
    LLC_READ_PARMS Read;
    LLC_TRANSMIT_PARMS Transmit;
    LLC_TRANSMIT2_COMMAND Transmit2;
    LLC_TRACE_INITIALIZE_PARMS TraceInitialize;
};
#define LLC_ETHERNET_TYPE_DEFAULT 0
