#include <windows.h>
#include <winternl.h>
/* The historical declaration gate is absent from the current SDK headers. */
#ifndef _NTDEF_
#define _NTDEF_
#endif
#include "non-mvdm/public/internal/base/inc/vdm.h"
#include "compat/include/monitor_context.h"
#include <stdio.h>

extern VDM_TIB VdmTib;
extern const mvdm_monitor_provider mvdm_original_monitor_provider;

int verify_monitor_tib_layout(void)
{
    mvdm_monitor_printer_view view;
    mvdm_original_monitor_provider.printer_view(&view);
    if (mvdm_original_monitor_provider.tib != &VdmTib ||
            view.state != &VdmTib.PrinterInfo.prt_State ||
            view.control != &VdmTib.PrinterInfo.prt_Control ||
            view.status != &VdmTib.PrinterInfo.prt_Status ||
            view.host_state != &VdmTib.PrinterInfo.prt_HostState ||
            view.ports != VdmTib.PrinterInfo.prt_PortAddr ||
            view.counts != VdmTib.PrinterInfo.prt_BytesInBuffer ||
            view.handles != VdmTib.PrinterInfo.prt_Handle ||
            view.modes != VdmTib.PrinterInfo.prt_Mode ||
            view.buffers != &VdmTib.PrinterInfo.prt_Buffer[0][0] ||
            view.count != VDM_NUMBER_OF_LPT || view.stride != PRT_DATA_BUFFER_SIZE ||
            view.no_simulation != PRT_MODE_NO_SIMULATION ||
            view.simulate != PRT_MODE_SIMULATE_STATUS_PORT ||
            view.direct != PRT_MODE_DIRECT_IO ||
            view.vdd != PRT_MODE_VDD_CONNECTED)
        return 1;
    puts("DPMI_MONITOR_TIB_LAYOUT_OK");
    return 0;
}
