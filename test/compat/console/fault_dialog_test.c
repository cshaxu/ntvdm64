#include <windows.h>
#include "compat/console/console_endpoint_interface.h"
#undef NDEBUG
#include <assert.h>

static compat_host_context compat_console_test_host;
static compat_console_endpoint compat_console_test_endpoint;
static DWORD compat_console_test_enter_status;
static unsigned compat_console_test_events;

compat_host_context *compat_host_context_current(void)
{
    return &compat_console_test_host;
}

DWORD compat_console_window_modal(compat_console_endpoint *ep,BOOL enter,DWORD id)
{
    assert(ep==&compat_console_test_endpoint && id==1);
    compat_console_test_events=10*compat_console_test_events+(enter?1:3);
    return enter?compat_console_test_enter_status:0;
}

static INT_PTR WINAPI compat_console_test_dialog(HINSTANCE module,LPCSTR resource,HWND owner,DLGPROC fn,LPARAM result)
{
    assert(!module && resource==MAKEINTRESOURCEA(9) && !owner && !fn);
    compat_console_test_events=10*compat_console_test_events+2;
    return result;
}

#define DialogBoxParamA compat_console_test_dialog
#include "fault-dialog.inc"

static void compat_console_test_fault(INT_PTR result,unsigned events)
{
    compat_console_test_events=0;
    assert(MvdmDosFaultDialog(IDCANCEL,NULL,MAKEINTRESOURCEA(9),NULL,NULL,result)==result);
    assert(compat_console_test_events==events);
}

int main(void)
{
    /* 1 enter, 2 dialog, 3 leave. Stop and failure never resume the endpoint. */
    compat_console_test_fault(IDOK,2);
    compat_console_test_host.console_endpoint=&compat_console_test_endpoint;
    compat_console_test_fault(IDOK,123);
    compat_console_test_fault(IDCANCEL,12);
    compat_console_test_fault(-1,12);
    compat_console_test_enter_status=ERROR_BUSY;
    compat_console_test_fault(IDOK,12);
    return 0;
}
