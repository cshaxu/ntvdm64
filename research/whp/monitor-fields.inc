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
