#include "compat/include/monitor_context.h"
#include "compat/private/vdm.h"
#include "compat/include/opennt_support_thread.h"
#include <stdio.h>

extern BOOLEAN MonitorInitializePrinterInfo(WORD, PWORD, PUCHAR, PUCHAR, PUCHAR, PUCHAR);
extern BOOLEAN MonitorEnablePrinterDirectAccess(WORD, HANDLE, BOOLEAN);
extern BOOLEAN MonitorPrinterWriteData(WORD, BYTE);

enum { no_simulation = 1, simulated, direct, vdd, port_count = 3 };
static VDM_TIB tib, other;
static VDM_PRINTER_INFO *const p = &tib.PrinterInfo;

static DWORD WINAPI verify_thread_binding(void *parent)
{
    POPENNT_SUPPORT_TEB teb = opennt_support_current_teb();
    return !teb || teb == parent || teb->Vdm || !mvdm_monitor_bind_current_thread() ||
        teb->Vdm != &tib || p->prt_Mode[2] != vdd;
}

#define CHECK(expr) do { if (!(expr)) { printf("FAIL line=%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    WORD inputs[port_count] = {0x378, 0x278, 0x3bc};
    BYTE state_data[port_count] = {0}, control_data[port_count] = {0};
    BYTE status_data[port_count] = {0}, host_data[port_count] = {0};
    HANDLE handle = (HANDLE)(ULONG_PTR)0x1234, thread;
    DWORD result = 1;
    BOOL thread_done;
    POPENNT_SUPPORT_TEB teb = opennt_support_current_teb();

    CHECK(teb && !teb->Vdm);
    CHECK(!mvdm_monitor_bind_current_thread() && GetLastError() == ERROR_INVALID_STATE);
    CHECK(!mvdm_monitor_bind_tib(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(mvdm_monitor_bind_tib(&tib));
    CHECK(!mvdm_monitor_bind_tib(&other) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(mvdm_monitor_bind_current_thread() && teb->Vdm == &tib);
    CHECK(p->prt_Mode[0] == no_simulation && p->prt_Mode[1] == no_simulation && p->prt_Mode[2] == no_simulation);

    CHECK(MonitorInitializePrinterInfo(port_count, inputs, state_data, control_data, status_data, host_data));
    CHECK(!MonitorInitializePrinterInfo(port_count, inputs, state_data, control_data, status_data, host_data));
    CHECK(p->prt_Status == status_data && p->prt_State == state_data && p->prt_Control == control_data && p->prt_HostState == host_data);
    CHECK(p->prt_PortAddr[0] == inputs[0] && p->prt_PortAddr[1] == inputs[1] && p->prt_PortAddr[2] == inputs[2]);
    CHECK(p->prt_Mode[0] == simulated && p->prt_Mode[1] == simulated && p->prt_Mode[2] == simulated);
    p->prt_Mode[2] = vdd;
    CHECK(!MonitorEnablePrinterDirectAccess(2, handle, TRUE));
    CHECK(MonitorEnablePrinterDirectAccess(1, handle, TRUE));
    CHECK(p->prt_Mode[1] == direct && p->prt_Handle[1] == handle);
    CHECK(MonitorPrinterWriteData(1, 0x5a) && p->prt_Buffer[1][0] == 0x5a && p->prt_BytesInBuffer[1] == 1);
    SetLastError(0x44aa);
    CHECK(!MonitorEnablePrinterDirectAccess(1, NULL, FALSE));
    CHECK(GetLastError() == 0x44aa && p->prt_Handle[1] == handle && p->prt_Mode[1] == direct && p->prt_BytesInBuffer[1] == 1);
    CHECK(MonitorEnablePrinterDirectAccess(1, handle, FALSE));
    CHECK(GetLastError() == 0x44aa && !p->prt_Handle[1] && !p->prt_BytesInBuffer[1] && p->prt_Mode[1] == simulated);
    CHECK(p->prt_Buffer[1][0] == 0x5a);

    CHECK(MonitorEnablePrinterDirectAccess(1, handle, TRUE));
    for (unsigned i = 0; i < PRT_DATA_BUFFER_SIZE; ++i) CHECK(MonitorPrinterWriteData(1, (BYTE)i));
    CHECK(!MonitorPrinterWriteData(1, 0xff) && p->prt_Buffer[2][0] == 0);
    CHECK(MonitorEnablePrinterDirectAccess(1, handle, FALSE));

    thread = CreateThread(NULL, 0, verify_thread_binding, teb, 0, NULL);
    CHECK(thread);
    thread_done = WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0 &&
        GetExitCodeThread(thread, &result);
    CloseHandle(thread);
    CHECK(thread_done && result == 0 && teb->Vdm == &tib);
    CHECK(mvdm_monitor_bind_tib(&tib));
    puts("COMPAT_MONITOR_PRINTER_PASS");
    return 0;
}
