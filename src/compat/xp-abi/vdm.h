#pragma once
#include <windows.h>
typedef enum { VdmStartExecution=0, VdmQueryDir=6, VdmAdlibEmulation=12, VdmPMCliControl=13 } VDMSERVICECLASS;
NTSTATUS __cdecl NtVdmControl(VDMSERVICECLASS,PVOID);
typedef struct _VdmVirtualIca {
    LONG ica_count[8], ica_int_line, ica_cpu_int;
    USHORT ica_base, ica_hipri, ica_mode;
    UCHAR ica_master, ica_irr, ica_isr, ica_imr, ica_ssr;
} VDMVIRTUALICA, *PVDMVIRTUALICA;
C_ASSERT(sizeof(VDMVIRTUALICA)==52);
typedef struct _Vdm_Tib VDM_TIB;

#pragma pack(push,1)
typedef struct { USHORT CsSelector, Flags; ULONG Eip; } VDM_INTERRUPTHANDLER;
#pragma pack(pop)
typedef struct { USHORT CsSelector, SsSelector; ULONG Eip, Esp, Flags; } VDM_FAULTHANDLER, *PVDM_FAULTHANDLER;
C_ASSERT(sizeof(VDM_INTERRUPTHANDLER)==8);
C_ASSERT(sizeof(VDM_FAULTHANDLER)==16);
typedef VDM_INTERRUPTHANDLER *PVDM_INTERRUPTHANDLER;
enum { VDM_INT_16=0, VDM_INT_32=2, VDM_INT_HOOKED=4 };
enum { EFLAGS_TF_MASK=0x100, EFLAGS_IF_MASK=0x200, EFLAGS_VM_MASK=0x20000 };

#define VDM_BREAK_DEBUGGER 0x10u
#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))
typedef VDM_TIB *PVDM_TIB;
#ifdef _M_IX86
#define FIXED_NTVDMSTATE_LINEAR 0x714u
#endif
#define VDM_INT_HOOK_IN_PM 0x0004u
#define VDM_WOWBLOCKED 0x00100000u
extern RTL_CRITICAL_SECTION IcaLock;
typedef struct { ULONG Control; } VDM_PM_CLI_DATA;
typedef struct { USHORT VirtualPortStart,VirtualPortEnd,PhysicalPortStart,PhysicalPortEnd,Action; } VDM_ADLIB_DATA;
enum { ADLIB_USER_EMULATION=0,ADLIB_DIRECT_IO=1,ADLIB_KERNEL_EMULATION=2,
       PM_CLI_CONTROL_DISABLE=0,PM_CLI_CONTROL_ENABLE=1 };

typedef struct { void *lock,*master,*slave,*delay,*undelay,*iret,*hook,*table,*idle; } VDMICAUSERDATA;
enum { VDM_VIRTUAL_INTERRUPTS=0x200, EFLAGS_NT_MASK=0x4000, EFLAGS_RF_MASK=0x10000,
       VDM_BREAK_EXCEPTIONS=8, VDM_TRACE_HISTORY=128, INITIAL_VDM_TIB_FLAGS=0x4010,
       VDMTI_TIMER_TICK=1, VDMTI_TIMER_MODE=3, VDMTI_TIMER_PENTIUM=3 };
#endif
#pragma pack(push,1)
typedef struct {
    USHORT Type,wData;
    ULONG lData,Time,eax,ebx,ecx,edx,esi,edi,ebp,esp,eip,eflags;
    USHORT cs,ds,es,fs,gs,ss;
} VDM_TRACEENTRY,*PVDM_TRACEENTRY;
typedef struct {
    PVDM_TRACEENTRY pTraceTable;
    BYTE Flags,NumPages;
    USHORT CurrentEntry;
    LARGE_INTEGER TimeStamp;
} VDM_TRACEINFO,*PVDM_TRACEINFO;
#pragma pack(pop)
enum { PRT_DATA_BUFFER_SIZE=16, PRT_MODE_NO_SIMULATION=1,
    PRT_MODE_SIMULATE_STATUS_PORT=2, PRT_MODE_DIRECT_IO=3, PRT_MODE_VDD_CONNECTED=4,
    VDM_INT_INT_GATE=1, VDM_INT_TRAP_GATE=0 };
typedef struct {
    PUCHAR prt_State,prt_Control,prt_Status,prt_HostState;
    USHORT prt_PortAddr[3];
    HANDLE prt_Handle[3];
    UCHAR prt_Mode[3];
    USHORT prt_BytesInBuffer[3];
    UCHAR prt_Buffer[3][PRT_DATA_BUFFER_SIZE];
    ULONG prt_Scratch;
} VDM_PRINTER_INFO;
#if defined(_M_X64) && defined(MONITOR)
typedef struct {
    USHORT LockCount,Flags,SsSelector,SaveSsSelector;
    ULONG SaveEsp,SaveEip,DosxIntIret,DosxIntIretD,DosxFaultIret,DosxFaultIretD,DosxRmReflector;
} VDM_DPMIINFO;
C_ASSERT(sizeof(VDM_DPMIINFO)==36);
typedef struct { ULONG Selector,Offset; BOOLEAN Gate32; } VDMSET_INT21_HANDLER_DATA;
#define VDM_32BIT_APP 0x100
#define V86_VIRTUAL_INT_EXTENSIONS 1
#define PM_VIRTUAL_INT_EXTENSIONS 2
extern ULONG VdmFeatureBits;
extern volatile LONG *whp_vdm_state;
typedef enum { VdmIO,VdmStringIO,VdmMemAccess,VdmIntAck,VdmBop,VdmError,VdmIrq13,VdmMaxEvent } VDMEVENTCLASS;
typedef struct { USHORT PortNumber,Size; BOOLEAN Read; } VDMIOINFO;
typedef struct { USHORT PortNumber,Size; BOOLEAN Rep,Read; ULONG Count,Address; } VDMSTRINGIOINFO,*PVDMSTRINGIOINFO;
typedef struct {
    ULONG Size;
    VDMEVENTCLASS Event;
    ULONG InstructionSize;
    union {
        VDMIOINFO IoInfo;
        VDMSTRINGIOINFO StringIoInfo;
        struct {ULONG FaultAddr,RWMode;} FaultInfo;
        ULONG BopNumber,IntAckInfo;
        NTSTATUS ErrorStatus;
    };
} VDMEVENTINFO;
C_ASSERT(sizeof(VDMEVENTINFO)==28);
#define VDMINTACK_RAEOIMASK 0xffff
#define VDMINTACK_SLAVE 0x10000
#endif
struct _Vdm_Tib {
    ULONG Size; PVDM_INTERRUPTHANDLER VdmInterruptTable; PVDM_FAULTHANDLER VdmFaultTable;
    CONTEXT MonitorContext;
#if defined(_M_X64) && defined(MONITOR)
    WOW64_CONTEXT VdmContext;
#else
    CONTEXT VdmContext;
#endif
#if defined(_M_X64) && defined(MONITOR)
    VDMEVENTINFO EventInfo;
#else
    BYTE EventInfo[28];
#endif
    VDM_PRINTER_INFO PrinterInfo;
    ULONG TempArea1[2],TempArea2[2];
#if defined(_M_X64) && defined(MONITOR)
    VDM_DPMIINFO DpmiInfo;
#else
    BYTE DpmiInfo[36];
#endif
    VDM_TRACEINFO TraceInfo;
    ULONG IntelMSW; LONG NumTasks; BOOLEAN ContinueExecution;
};
#ifdef _M_IX86
C_ASSERT(sizeof(VDM_TRACEINFO)==16);
C_ASSERT(sizeof(VDM_PRINTER_INFO)==100);
C_ASSERT(FIELD_OFFSET(VDM_TIB,PrinterInfo)==1472);
C_ASSERT(FIELD_OFFSET(VDM_TIB,TraceInfo)==1624);
C_ASSERT(sizeof(VDM_TIB)==1652);
#endif
#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))

typedef struct {
    HANDLE FileHandle;
    PVOID FileInformation;
    ULONG Length;
    struct _UNICODE_STRING *FileName;
    ULONG FileIndex;
} VDMQUERYDIRINFO;
#endif
