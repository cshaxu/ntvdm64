#include "nt.h"
#include "vdm.h"
#include "compat/include/monitor_context.h"

ULONG mvdm_monitor_ntvdm_state;
static VDM_TIB *monitor;

/* The CCPU owns execution. No host kernel VDM exists. DEM uses its own
   directory enumeration when the kernel reports this status. */
NTSTATUS __cdecl NtVdmControl(VDMSERVICECLASS service,PVOID argument)
{
    (void)service;(void)argument;
    return STATUS_NOT_IMPLEMENTED;
}
BOOL mvdm_monitor_bind_tib(VDM_TIB *tib)
{
    if(!tib || (monitor && monitor!=tib)){
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    if(!monitor){
        memset(tib->PrinterInfo.prt_Mode,PRT_MODE_NO_SIMULATION,sizeof tib->PrinterInfo.prt_Mode);
        monitor=tib;
    }
    return TRUE;
}
int mvdm_monitor_bind_current_thread(void)
{
    if(!monitor){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    guest_current_teb()->Vdm=monitor;
    return TRUE;
}
BOOLEAN MonitorInitializePrinterInfo(WORD count,PWORD ports,PUCHAR state,PUCHAR control,PUCHAR status,PUCHAR host)
{
    if(!monitor || count!=ARRAYSIZE(monitor->PrinterInfo.prt_PortAddr))return FALSE;
    VDM_PRINTER_INFO *p=&monitor->PrinterInfo;
    if(p->prt_State)return FALSE;
    p->prt_State=state;p->prt_Control=control;p->prt_Status=status;p->prt_HostState=host;
    memcpy(p->prt_PortAddr,ports,sizeof p->prt_PortAddr);
    memset(p->prt_BytesInBuffer,0,sizeof p->prt_BytesInBuffer);
    memset(p->prt_Mode,PRT_MODE_SIMULATE_STATUS_PORT,sizeof p->prt_Mode);
    return TRUE;
}
BOOLEAN MonitorEnablePrinterDirectAccess(WORD index,HANDLE handle,BOOLEAN enable)
{
    if(!monitor || !handle || index>=ARRAYSIZE(monitor->PrinterInfo.prt_Mode))return FALSE;
    VDM_PRINTER_INFO *p=&monitor->PrinterInfo;
    if(p->prt_Mode[index]!=(enable?PRT_MODE_SIMULATE_STATUS_PORT:PRT_MODE_DIRECT_IO))return FALSE;
    if(!enable && handle!=p->prt_Handle[index])return FALSE;
    p->prt_Handle[index]=enable?handle:NULL;
    p->prt_Mode[index]=enable?PRT_MODE_DIRECT_IO:PRT_MODE_SIMULATE_STATUS_PORT;
    p->prt_BytesInBuffer[index]=0;
    return TRUE;
}
BOOLEAN MonitorPrinterWriteData(WORD index,BYTE value)
{
    if(!monitor || index>=ARRAYSIZE(monitor->PrinterInfo.prt_Mode))return FALSE;
    VDM_PRINTER_INFO *p=&monitor->PrinterInfo;
    if(p->prt_Mode[index]!=PRT_MODE_DIRECT_IO || p->prt_BytesInBuffer[index]>=PRT_DATA_BUFFER_SIZE)
        return FALSE;
    p->prt_Buffer[index][p->prt_BytesInBuffer[index]++]=value;
    return TRUE;
}
