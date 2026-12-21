#pragma once
/* Process-local views. Only D's copied wire format is exchanged. */
typedef struct _BASE_CHECKVDM_MSG {
    HANDLE ConsoleHandle,StdIn,StdOut,StdErr,WaitObjectForParent;
    LPSTARTUPINFOA StartupInfo;
    PCHAR CmdLine,AppName,PifFile,CurDirectory,Env,Desktop,Title,Reserved;
    ULONG EnvLen,DesktopLen,TitleLen,ReservedLen,iTask,CodePage,dwCreationFlags,BinaryType;
    USHORT CmdLen,AppLen,PifLen,CurDirectoryLen,CurDrive,VDMState;
} BASE_CHECKVDM_MSG,*PBASE_CHECKVDM_MSG;
typedef struct _BASE_GET_NEXT_VDM_COMMAND_MSG {
    HANDLE ConsoleHandle,StdIn,StdOut,StdErr,WaitObjectForVDM;
    LPSTARTUPINFOA StartupInfo;
    PCHAR CmdLine,AppName,PifFile,CurDirectory,Env,Desktop,Title,Reserved;
    ULONG EnvLen,DesktopLen,TitleLen,ReservedLen,iTask,CodePage,dwCreationFlags,ExitCode;
    USHORT CmdLen,AppLen,PifLen,CurDirectoryLen,CurrentDrive,VDMState;
    BOOLEAN fComingFromBat;
} BASE_GET_NEXT_VDM_COMMAND_MSG,*PBASE_GET_NEXT_VDM_COMMAND_MSG;
typedef struct _BASE_UPDATE_VDM_ENTRY_MSG {
    ULONG iTask,BinaryType;
    WORD EntryIndex,VDMCreationState; HANDLE WaitObjectForParent,ConsoleHandle,VDMProcessHandle;
} BASE_UPDATE_VDM_ENTRY_MSG,*PBASE_UPDATE_VDM_ENTRY_MSG;
typedef struct {HANDLE ConsoleHandle; ULONG cchCurDirs; PCHAR lpszzCurDirs;} BASE_GET_SET_VDM_CUR_DIRS_MSG;
typedef struct {HANDLE ConsoleHandle; BOOL fBeginEnd;} BASE_BAT_NOTIFICATION_MSG;
typedef struct { HANDLE ConsoleHandle,WaitObjectForVDM; ULONG iWowTask; } BASE_EXIT_VDM_MSG;
typedef struct { HANDLE ConsoleHandle,hParent; ULONG ExitCode; } BASE_GET_VDM_EXIT_CODE_MSG;
typedef struct { HANDLE ConsoleHandle; ULONG fIncDec; } BASE_SET_REENTER_COUNT_MSG;
typedef struct { HWND hwndWowExec; HANDLE ConsoleHandle; } BASE_REGISTER_WOWEXEC_MSG;
typedef struct { ULONG FirstVDM; } BASE_IS_FIRST_VDM_MSG;
typedef struct _BASE_API_MSG {
    NTSTATUS ReturnValue;
    union {
        BASE_CHECKVDM_MSG CheckVDM;
        BASE_GET_NEXT_VDM_COMMAND_MSG GetNextVDMCommand;
        BASE_UPDATE_VDM_ENTRY_MSG UpdateVDMEntry;
        BASE_EXIT_VDM_MSG ExitVDM;
        BASE_GET_VDM_EXIT_CODE_MSG GetVDMExitCode;
        BASE_SET_REENTER_COUNT_MSG SetReenterCount;
        BASE_REGISTER_WOWEXEC_MSG RegisterWowExec;
        BASE_IS_FIRST_VDM_MSG IsFirstVDM;
        BASE_GET_SET_VDM_CUR_DIRS_MSG GetSetVDMCurDirs;
        BASE_BAT_NOTIFICATION_MSG BatNotification;
    } u;
    struct { CLIENT_ID ClientId; } h;
} BASE_API_MSG,*PBASE_API_MSG;
enum { BasepCheckVDM=5,BasepUpdateVDMEntry,BasepGetNextVDMCommand,
       BasepExitVDM,BasepIsFirstVDM,BasepGetVDMExitCode,BasepSetReenterCount,
       BasepSetVDMCurDirs=17,BasepGetVDMCurDirs,BasepBatNotification,BasepRegisterWowExec };
