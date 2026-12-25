#include "compat/xp-abi/vdm.h"
#include <stdio.h>

extern VDM_TIB VdmTib;

int mvdm_host_dpmi32_test_verify_monitor_tib_layout(void)
{
    const VDM_PRINTER_INFO *p = &VdmTib.PrinterInfo;
    if ((const BYTE *)p - (const BYTE *)&VdmTib != 1472 ||
            ARRAYSIZE(p->prt_PortAddr) != 3 || sizeof p->prt_Buffer[0] != 16 ||
            p->prt_State || p->prt_Control || p->prt_Status || p->prt_HostState)
        return 1;
    for (unsigned i = 0; i < 3; ++i)
        if (p->prt_Mode[i] || p->prt_Handle[i] || p->prt_BytesInBuffer[i]) return 1;
    puts("DPMI_MONITOR_TIB_LAYOUT_OK");
    return 0;
}
