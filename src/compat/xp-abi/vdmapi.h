#pragma once
#include <windows.h>
typedef struct _VDMINFO VDMINFO,*PVDMINFO;
BOOL WINAPI GetNextVDMCommand(PVDMINFO);
#include <winternl.h>
typedef ANSI_STRING *PANSI_STRING;
struct _VDMINFO {
    ULONG iTask,dwCreationFlags,ErrorCode,CodePage;
    HANDLE StdIn,StdOut,StdErr;
    PVOID CmdLine,AppName,PifFile,CurDirectory,Enviornment;
    ULONG EnviornmentSize;
    STARTUPINFOA StartupInfo;
    PVOID Desktop; ULONG DesktopLen;
    PVOID Title; ULONG TitleLen;
    PVOID Reserved; ULONG ReservedLen;
    USHORT CmdSize,AppLen,PifLen,CurDirectoryLen,VDMState,CurDrive;
    BOOLEAN fComingFromBat;
};
enum {
    ASKING_FOR_FIRST_COMMAND=1, ASKING_FOR_WOW_BINARY=2, ASKING_FOR_DOS_BINARY=4,
    ASKING_FOR_SECOND_TIME=8, INCREMENT_REENTER_COUNT=16, DECREMENT_REENTER_COUNT=32,
    NO_PARENT_TO_WAKE=64, RETURN_ON_NO_COMMAND=128, ASKING_FOR_PIF=256,
    ASKING_FOR_ENVIRONMENT=1024, ASKING_FOR_SEPWOW_BINARY=2048
};

#include "vdm.h"
enum { MAXIMUM_VDM_COMMAND_LENGTH=128 };
#define MAXIMUM_VDM_CURRENT_DIR 64
BOOL WINAPI SetVDMCurrentDirectories(ULONG,PCHAR);
VOID WINAPI ExitVDM(BOOL,ULONG);
LONG NTAPI RegisterWowExec(HWND);
#define OPENNT_WOW_STARTUP_NOOP_EXIT 2
