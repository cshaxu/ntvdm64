#pragma once
#include <windows.h>
#include <winioctl.h>
/* x86 DLC contract, XP a2f6d7c93aa4 sdk/inc/dlcapi.h. Only VDM-facing ABI fields. */
typedef int ACSLAN_STATUS;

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
typedef LLC_CCB NT_DLC_CCB;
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
typedef struct { WORD usStationId,usUserLength; DWORD ulReceiveFlag; PLLC_BUFFER pFirstBuffer; BYTE uchOptions,auchReserved1[3],uchRcvReadOption; } LLC_RECEIVE_PARMS;
#define LLC_ETHERNET_TYPE_DEFAULT 0
