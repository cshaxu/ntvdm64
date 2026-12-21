#pragma once
#include "dlc_abi.h"
#define LLC_DOS_DLC_FLOW_CONTROL 0x1f
#define MAX_TRANSMIT_SEGMENTS 128
typedef LLC_CCB NT_DLC_CCB;
typedef struct { BYTE status[4]; void *pCcbAddress; } NT_DLC_CCB_OUTPUT;
typedef struct {
    WORD StationId,FrameType;
    BYTE RemoteSap,XmitReadOption,FrameStatus,Reserved;
    DWORD XmitBufferCount;
    LLC_TRANSMIT_DESCRIPTOR XmitBuffer[1];
} NT_DLC_TRANSMIT_PARMS;
typedef struct {
    struct {
        NT_DLC_CCB Ccb;
        struct {
            struct {
                WORD StationId,FrameType;
                BYTE RemoteSap,XmitReadOption,FrameStatus,Reserved;
                DWORD XmitBufferCount;
                LLC_TRANSMIT_DESCRIPTOR XmitBuffer[MAX_TRANSMIT_SEGMENTS];
            } Transmit;
        } Parms;
    } Async;
} NT_DLC_PARMS;
