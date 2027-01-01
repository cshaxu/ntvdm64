#pragma once
#include "ntcsrsrv.h"
#include "basemsg.h"
#include "basevdm.h"
#include "vdmapi.h"
#include "compat/server/base_server_native_interface.h"
enum {VDM_BUSY=1,VDM_READY=2,VDM_TO_TAKE_A_COMMAND=3,VDM_HAS_RETURNED_ERROR_CODE=4,VDM_FULLY_CREATED=2,VDM_PARTIALLY_CREATED=1};
typedef struct _DOSRECORD {struct _DOSRECORD *DOSRecordNext;HANDLE hWaitForParent,hWaitForParentServer; PVDMINFO lpVDMInfo; ULONG VDMState,ErrorCode;} DOSRECORD,*PDOSRECORD;
typedef struct _CONS {struct _CONS *Next; PDOSRECORD DOSRecord; HANDLE hConsole,wait,receipt; ULONG SequenceNumber,task,nReEntrancy,cchCurDirs; PCHAR lpszzCurDirs; BOOL waiting,bat,wake;} CONSOLERECORD,*PCONSOLERECORD;
typedef struct _WOW {struct _WOW *WOWRecordNext;ULONG iTask;BOOL fDispatched;PVDMINFO lpVDMInfo;HANDLE hWaitForParent,hWaitForParentServer;} WOWRECORD,*PWOWRECORD;
typedef struct _SHAREDWOW {struct _SHAREDWOW *next; PWOWRECORD pWOWRecord; ULONG SequenceNumber; HANDLE console; HWND exec; LUID auth; WCHAR desktop[260];} SHAREDWOWRECORD,*PSHAREDWOWRECORD;
#define COMPAT_XP_ABI_HANDLER(name) NTSTATUS BaseSrv##name(PCSR_API_MSG,CSR_REPLY_STATUS *)
COMPAT_XP_ABI_HANDLER(CheckVDM);COMPAT_XP_ABI_HANDLER(UpdateVDMEntry);COMPAT_XP_ABI_HANDLER(GetNextVDMCommand);COMPAT_XP_ABI_HANDLER(ExitVDM);
COMPAT_XP_ABI_HANDLER(IsFirstVDM);COMPAT_XP_ABI_HANDLER(GetVDMExitCode);COMPAT_XP_ABI_HANDLER(SetReenterCount);COMPAT_XP_ABI_HANDLER(SetVDMCurDirs);
COMPAT_XP_ABI_HANDLER(GetVDMCurDirs);COMPAT_XP_ABI_HANDLER(BatNotification);COMPAT_XP_ABI_HANDLER(RegisterWowExec);
#undef COMPAT_XP_ABI_HANDLER
PSHAREDWOWRECORD BaseSrvFindSharedWowBySequence(ULONG);
void BaseSrvVDMInit(void);
void BaseSrvCleanupVDMResources(PCSR_PROCESS);
NTSTATUS BaseSrvUpdateVDMSequenceNumber(ULONG,HANDLE,ULONG,HANDLE);
