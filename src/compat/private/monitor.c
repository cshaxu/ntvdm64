#include "nt.h"
#include "vdm.h"
#include "compat/include/monitor_context.h"

ULONG mvdm_monitor_ntvdm_state;
static const mvdm_monitor_provider *monitor;
static mvdm_monitor_printer_view printer;

/* The CCPU owns execution. No host kernel VDM exists. DEM uses its own
   directory enumeration when the kernel reports this status. */
NTSTATUS __cdecl NtVdmControl(VDMSERVICECLASS service,PVOID argument)
{
    (void)service;(void)argument;
    return STATUS_NOT_IMPLEMENTED;
}
BOOL mvdm_monitor_bind_provider(const mvdm_monitor_provider *p)
{
    if(!p || !p->tib || !p->printer_view || (monitor && monitor!=p)){
        SetLastError(ERROR_INVALID_PARAMETER);return FALSE;
    }
    if(!monitor){
        p->printer_view(&printer);
        memset(printer.modes,printer.no_simulation,3);
        monitor=p;
    }
    return TRUE;
}
int mvdm_monitor_bind_current_thread(void)
{
    if(!monitor){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    guest_current_teb()->Vdm=monitor->tib;
    return TRUE;
}
BOOL mvdm_monitor_get_printer(mvdm_monitor_printer_view *out)
{
    if(!monitor || !out){SetLastError(ERROR_INVALID_STATE);return FALSE;}
    *out=printer;
    return TRUE;
}
BOOLEAN MonitorInitializePrinterInfo(WORD count,PWORD ports,PUCHAR state,PUCHAR control,PUCHAR status,PUCHAR host)
{
    if(!monitor || count!=3 || *printer.state)return FALSE;
    *printer.state=state;*printer.control=control;*printer.status=status;*printer.host_state=host;
    memcpy(printer.ports,ports,count*sizeof(WORD));
    memset(printer.counts,0,count*sizeof(WORD));
    memset(printer.modes,printer.simulate,count);
    return TRUE;
}
BOOLEAN MonitorEnablePrinterDirectAccess(WORD index,HANDLE handle,BOOLEAN enable)
{
    if(index>=3 || !monitor || !handle || printer.modes[index]!=(enable?printer.simulate:printer.direct))
        return FALSE;
    if(!enable && handle!=printer.handles[index])return FALSE;
    printer.handles[index]=enable?handle:NULL;
    printer.modes[index]=enable?printer.direct:printer.simulate;
    printer.counts[index]=0;
    return TRUE;
}
BOOLEAN MonitorPrinterWriteData(WORD index,BYTE value)
{
    if(!monitor || index>=3 || printer.modes[index]!=printer.direct || printer.counts[index]>=printer.stride)
        return FALSE;
    printer.buffers[index*printer.stride+printer.counts[index]++]=value;
    return TRUE;
}
