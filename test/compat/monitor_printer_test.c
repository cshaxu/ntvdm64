#include "compat/include/monitor_context.h"
#include "compat/include/opennt_support_thread.h"
#include <stdio.h>

extern BOOLEAN MonitorInitializePrinterInfo(WORD, PWORD, PUCHAR, PUCHAR, PUCHAR, PUCHAR);
extern BOOLEAN MonitorEnablePrinterDirectAccess(WORD, HANDLE, BOOLEAN);
extern BOOLEAN MonitorPrinterWriteData(WORD, BYTE);

enum { no_simulation = 1, simulated, direct, vdd, port_count = 3, stride = 8 };
static BYTE modes[port_count], buffers[port_count][stride];
static WORD ports[port_count], counts[port_count];
static HANDLE handles[port_count];
static PUCHAR state, control, status, host_state;
static unsigned close_calls;
static WORD closed_adapter;
static int tib_token, other_token;

static void printer_view(mvdm_monitor_printer_view *view)
{
    *view = (mvdm_monitor_printer_view){
        &state, &control, &status, &host_state, ports, counts, handles, modes,
        &buffers[0][0], port_count, stride, no_simulation, simulated, direct, vdd
    };
}

static void close_printer(WORD adapter)
{
    ++close_calls;
    closed_adapter = adapter;
}

static DWORD WINAPI verify_thread_binding(void *parent)
{
    POPENNT_SUPPORT_TEB teb = opennt_support_current_teb();
    return !teb || teb == parent || teb->Vdm || !mvdm_monitor_bind_current_thread() ||
        teb->Vdm != &tib_token || modes[2] != vdd;
}

#define CHECK(expr) do { if (!(expr)) { printf("FAIL line=%d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    static const mvdm_monitor_provider provider = {&tib_token, printer_view, close_printer};
    static const mvdm_monitor_provider other = {&other_token, printer_view, close_printer};
    WORD inputs[port_count] = {0x378, 0x278, 0x3bc};
    BYTE state_data[port_count] = {0}, control_data[port_count] = {0};
    BYTE status_data[port_count] = {0}, host_data[port_count] = {0};
    HANDLE handle = (HANDLE)(ULONG_PTR)0x1234, thread;
    DWORD result = 1;
    BOOL thread_done;
    mvdm_monitor_printer_view view;
    POPENNT_SUPPORT_TEB teb = opennt_support_current_teb();

    CHECK(teb && !teb->Vdm);
    CHECK(!mvdm_monitor_get_printer(&view) && GetLastError() == ERROR_INVALID_STATE);
    CHECK(!mvdm_monitor_bind_provider(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(mvdm_monitor_bind_provider(&provider));
    CHECK(!mvdm_monitor_bind_provider(&other) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(mvdm_monitor_bind_current_thread() && teb->Vdm == &tib_token);
    CHECK(modes[0] == no_simulation && modes[1] == no_simulation && modes[2] == no_simulation);

    CHECK(MonitorInitializePrinterInfo(port_count, inputs, state_data, control_data, status_data, host_data));
    CHECK(!MonitorInitializePrinterInfo(port_count, inputs, state_data, control_data, status_data, host_data));
    CHECK(status == status_data && state == state_data && control == control_data && host_state == host_data);
    CHECK(ports[0] == inputs[0] && ports[1] == inputs[1] && ports[2] == inputs[2]);
    CHECK(modes[0] == simulated && modes[1] == simulated && modes[2] == simulated);
    modes[2] = vdd;
    CHECK(!MonitorEnablePrinterDirectAccess(2, handle, TRUE));
    CHECK(MonitorEnablePrinterDirectAccess(1, handle, TRUE));
    CHECK(modes[1] == direct && handles[1] == handle);
    CHECK(MonitorPrinterWriteData(1, 0x5a) && buffers[1][0] == 0x5a && counts[1] == 1);
    CHECK(!MonitorEnablePrinterDirectAccess(1, NULL, FALSE) && close_calls == 0);
    CHECK(MonitorEnablePrinterDirectAccess(1, handle, FALSE));
    CHECK(close_calls == 1 && closed_adapter == 1 && !handles[1] &&
        !counts[1] && modes[1] == simulated);

    thread = CreateThread(NULL, 0, verify_thread_binding, teb, 0, NULL);
    CHECK(thread);
    thread_done = WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0 &&
        GetExitCodeThread(thread, &result);
    CloseHandle(thread);
    CHECK(thread_done && result == 0 && teb->Vdm == &tib_token);
    CHECK(mvdm_monitor_bind_provider(&provider));
    puts("COMPAT_MONITOR_PRINTER_PASS");
    return 0;
}
