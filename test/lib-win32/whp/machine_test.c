#include "lib-win32/whp/machine_interface.h"
#include <assert.h>

int main(void)
{
    lib_win32_whp_machine m = {0};
    for (int pass=0; pass<2; ++pass) {
        assert(SUCCEEDED(lib_win32_whp_open(&m, 67)));
        HRESULT hr;
        assert(lib_win32_whp_interrupt_ready(&m, &hr));
        assert(SUCCEEDED(lib_win32_whp_interrupt(&m, 6, TRUE)));
        assert(!lib_win32_whp_interrupt_ready(&m, &hr) && SUCCEEDED(hr));
        FILETIME due = {0xffffffff, 0xffffffff};
        lib_win32_whp_deadline(&m, &due);
        lib_win32_whp_close(&m);
        assert(!m.partition && !m.alarm);
    }
}
