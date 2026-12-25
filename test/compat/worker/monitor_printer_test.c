#include "compat/worker/monitor_context_interface.h"
#include "compat/xp-abi/vdm.h"
#include "compat/runtime/opennt_support_thread_interface.h"
#include <stdio.h>

extern BOOLEAN MonitorInitializePrinterInfo(WORD, PWORD, PUCHAR, PUCHAR, PUCHAR, PUCHAR);
extern BOOLEAN MonitorEnablePrinterDirectAccess(WORD, HANDLE, BOOLEAN);
extern BOOLEAN MonitorPrinterWriteData(WORD, BYTE);

enum { COMPAT_WORKER_TEST_NO_SIMULATION = 1, COMPAT_WORKER_TEST_SIMULATED, COMPAT_WORKER_TEST_DIRECT, COMPAT_WORKER_TEST_VDD, COMPAT_WORKER_TEST_PORT_COUNT = 3 };
static VDM_TIB compat_worker_test_tib, compat_worker_test_other;
static VDM_PRINTER_INFO *const compat_worker_test_p = &compat_worker_test_tib.PrinterInfo;

static DWORD WINAPI compat_worker_test_verify_thread_binding(void *parent)
{
    compat_runtime_popennt_support_teb teb = opennt_support_current_teb();
    return !teb || teb == parent || teb->Vdm || !compat_worker_monitor_bind_current_thread() ||
        teb->Vdm != &compat_worker_test_tib || compat_worker_test_p->prt_Mode[2] != COMPAT_WORKER_TEST_VDD;
}

#define COMPAT_WORKER_TEST_CHECK(expr) do { if (!(expr)) { printf("FAIL line=%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    WORD inputs[COMPAT_WORKER_TEST_PORT_COUNT] = {0x378, 0x278, 0x3bc};
    BYTE state_data[COMPAT_WORKER_TEST_PORT_COUNT] = {0}, control_data[COMPAT_WORKER_TEST_PORT_COUNT] = {0};
    BYTE status_data[COMPAT_WORKER_TEST_PORT_COUNT] = {0}, host_data[COMPAT_WORKER_TEST_PORT_COUNT] = {0};
    HANDLE handle = (HANDLE)(ULONG_PTR)0x1234, thread;
    DWORD result = 1;
    BOOL thread_done;
    compat_runtime_popennt_support_teb teb = opennt_support_current_teb();

    COMPAT_WORKER_TEST_CHECK(teb && !teb->Vdm);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_monitor_bind_current_thread() && GetLastError() == ERROR_INVALID_STATE);
    COMPAT_WORKER_TEST_CHECK(!compat_worker_monitor_bind_tib(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_monitor_bind_tib(&compat_worker_test_tib));
    COMPAT_WORKER_TEST_CHECK(!compat_worker_monitor_bind_tib(&compat_worker_test_other) && GetLastError() == ERROR_INVALID_PARAMETER);
    COMPAT_WORKER_TEST_CHECK(compat_worker_monitor_bind_current_thread() && teb->Vdm == &compat_worker_test_tib);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_Mode[0] == COMPAT_WORKER_TEST_NO_SIMULATION && compat_worker_test_p->prt_Mode[1] == COMPAT_WORKER_TEST_NO_SIMULATION && compat_worker_test_p->prt_Mode[2] == COMPAT_WORKER_TEST_NO_SIMULATION);

    COMPAT_WORKER_TEST_CHECK(MonitorInitializePrinterInfo(COMPAT_WORKER_TEST_PORT_COUNT, inputs, state_data, control_data, status_data, host_data));
    COMPAT_WORKER_TEST_CHECK(!MonitorInitializePrinterInfo(COMPAT_WORKER_TEST_PORT_COUNT, inputs, state_data, control_data, status_data, host_data));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_Status == status_data && compat_worker_test_p->prt_State == state_data && compat_worker_test_p->prt_Control == control_data && compat_worker_test_p->prt_HostState == host_data);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_PortAddr[0] == inputs[0] && compat_worker_test_p->prt_PortAddr[1] == inputs[1] && compat_worker_test_p->prt_PortAddr[2] == inputs[2]);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_Mode[0] == COMPAT_WORKER_TEST_SIMULATED && compat_worker_test_p->prt_Mode[1] == COMPAT_WORKER_TEST_SIMULATED && compat_worker_test_p->prt_Mode[2] == COMPAT_WORKER_TEST_SIMULATED);
    compat_worker_test_p->prt_Mode[2] = COMPAT_WORKER_TEST_VDD;
    COMPAT_WORKER_TEST_CHECK(!MonitorEnablePrinterDirectAccess(2, handle, TRUE));
    COMPAT_WORKER_TEST_CHECK(MonitorEnablePrinterDirectAccess(1, handle, TRUE));
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_Mode[1] == COMPAT_WORKER_TEST_DIRECT && compat_worker_test_p->prt_Handle[1] == handle);
    COMPAT_WORKER_TEST_CHECK(MonitorPrinterWriteData(1, 0x5a) && compat_worker_test_p->prt_Buffer[1][0] == 0x5a && compat_worker_test_p->prt_BytesInBuffer[1] == 1);
    SetLastError(0x44aa);
    COMPAT_WORKER_TEST_CHECK(!MonitorEnablePrinterDirectAccess(1, NULL, FALSE));
    COMPAT_WORKER_TEST_CHECK(GetLastError() == 0x44aa && compat_worker_test_p->prt_Handle[1] == handle && compat_worker_test_p->prt_Mode[1] == COMPAT_WORKER_TEST_DIRECT && compat_worker_test_p->prt_BytesInBuffer[1] == 1);
    COMPAT_WORKER_TEST_CHECK(MonitorEnablePrinterDirectAccess(1, handle, FALSE));
    COMPAT_WORKER_TEST_CHECK(GetLastError() == 0x44aa && !compat_worker_test_p->prt_Handle[1] && !compat_worker_test_p->prt_BytesInBuffer[1] && compat_worker_test_p->prt_Mode[1] == COMPAT_WORKER_TEST_SIMULATED);
    COMPAT_WORKER_TEST_CHECK(compat_worker_test_p->prt_Buffer[1][0] == 0x5a);

    COMPAT_WORKER_TEST_CHECK(MonitorEnablePrinterDirectAccess(1, handle, TRUE));
    for (unsigned i = 0; i < PRT_DATA_BUFFER_SIZE; ++i) COMPAT_WORKER_TEST_CHECK(MonitorPrinterWriteData(1, (BYTE)i));
    COMPAT_WORKER_TEST_CHECK(!MonitorPrinterWriteData(1, 0xff) && compat_worker_test_p->prt_Buffer[2][0] == 0);
    COMPAT_WORKER_TEST_CHECK(MonitorEnablePrinterDirectAccess(1, handle, FALSE));

    thread = CreateThread(NULL, 0, compat_worker_test_verify_thread_binding, teb, 0, NULL);
    COMPAT_WORKER_TEST_CHECK(thread);
    thread_done = WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0 &&
        GetExitCodeThread(thread, &result);
    CloseHandle(thread);
    COMPAT_WORKER_TEST_CHECK(thread_done && result == 0 && teb->Vdm == &compat_worker_test_tib);
    COMPAT_WORKER_TEST_CHECK(compat_worker_monitor_bind_tib(&compat_worker_test_tib));
    puts("COMPAT_MONITOR_PRINTER_PASS");
    return 0;
}
