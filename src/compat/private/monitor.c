#include "nt.h"
#include "vdm.h"
#include "compat/include/monitor_context.h"

ULONG mvdm_monitor_ntvdm_state;
static VDM_TIB *bound;
NTSTATUS __cdecl NtVdmControl(VDMSERVICECLASS op,PVOID args)
{
    /* Preserve the DEM fallback for software CPUs. */
    (void)op;(void)args;
    return STATUS_NOT_IMPLEMENTED;
}
BOOL mvdm_monitor_bind_tib(VDM_TIB *t)
{
    if(t && t==bound)return TRUE;
    if(!t || bound){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    bound=t;
    memset(t->PrinterInfo.prt_Mode,PRT_MODE_NO_SIMULATION,sizeof t->PrinterInfo.prt_Mode);
    return TRUE;
}
int mvdm_monitor_bind_current_thread(void)
{
    if(bound)guest_current_teb()->Vdm=bound;
    else SetLastError(ERROR_INVALID_STATE);
    return bound!=NULL;
}
BOOLEAN MonitorInitializePrinterInfo(WORD n,PWORD ports,PUCHAR states,PUCHAR controls,PUCHAR status,PUCHAR host)
{
    if(!bound || n!=ARRAYSIZE(bound->PrinterInfo.prt_PortAddr))return FALSE;
    VDM_PRINTER_INFO *info=&bound->PrinterInfo;
    if(info->prt_State)return FALSE;
    info->prt_Control=controls;
    info->prt_Status=status;
    info->prt_HostState=host;
    info->prt_State=states;
    memcpy(info->prt_PortAddr,ports,sizeof info->prt_PortAddr);
    ZeroMemory(info->prt_BytesInBuffer,sizeof info->prt_BytesInBuffer);
    memset(info->prt_Mode,PRT_MODE_SIMULATE_STATUS_PORT,sizeof info->prt_Mode);
    return TRUE;
}
BOOLEAN MonitorEnablePrinterDirectAccess(WORD i,HANDLE port,BOOLEAN direct)
{
    if(!bound || i>=ARRAYSIZE(bound->PrinterInfo.prt_Mode) || !port)return FALSE;
    VDM_PRINTER_INFO *info=&bound->PrinterInfo;
    if(direct){
        if(info->prt_Mode[i]!=PRT_MODE_SIMULATE_STATUS_PORT)return FALSE;
    }else if(info->prt_Mode[i]!=PRT_MODE_DIRECT_IO || info->prt_Handle[i]!=port)return FALSE;
    info->prt_Handle[i]=direct?port:NULL;
    info->prt_Mode[i]=direct?PRT_MODE_DIRECT_IO:PRT_MODE_SIMULATE_STATUS_PORT;
    info->prt_BytesInBuffer[i]=0;
    return TRUE;
}
BOOLEAN MonitorPrinterWriteData(WORD i,BYTE ch)
{
    if(!bound || i>=ARRAYSIZE(bound->PrinterInfo.prt_Mode))return FALSE;
    VDM_PRINTER_INFO *info=&bound->PrinterInfo;
    if(info->prt_Mode[i]!=PRT_MODE_DIRECT_IO || info->prt_BytesInBuffer[i]>=PRT_DATA_BUFFER_SIZE)return FALSE;
    info->prt_Buffer[i][info->prt_BytesInBuffer[i]++]=ch;
    return TRUE;
}
