#include "lib-win32/whp/machine_interface.h"
#include <assert.h>

static HRESULT CALLBACK lib_win32_whp_test_port(void *c, WHV_EMULATOR_IO_ACCESS_INFO *a) {return E_NOTIMPL;}
static HRESULT CALLBACK lib_win32_whp_test_memory(void *c, WHV_EMULATOR_MEMORY_ACCESS_INFO *a) {return E_NOTIMPL;}
static HRESULT CALLBACK lib_win32_whp_test_translate(void *c, UINT64 a, WHV_TRANSLATE_GVA_FLAGS f, WHV_TRANSLATE_GVA_RESULT_CODE *r, UINT64 *p) {return E_NOTIMPL;}

int main(void)
{
    lib_win32_whp_machine m = {0};
    WHV_EMULATOR_CALLBACKS bus = {sizeof(bus), 0, lib_win32_whp_test_port, lib_win32_whp_test_memory, NULL, NULL, lib_win32_whp_test_translate};
    for (int pass=0; pass<2; ++pass) {
        assert(SUCCEEDED(lib_win32_whp_open(&m, 67, &bus)));
        HRESULT hr;
        assert(lib_win32_whp_interrupt_ready(&m, &hr));
        assert(SUCCEEDED(lib_win32_whp_interrupt(&m, 6, TRUE)));
        assert(!lib_win32_whp_interrupt_ready(&m, &hr) && SUCCEEDED(hr));
        FILETIME due = {0xffffffff, 0xffffffff};
        lib_win32_whp_deadline(&m, &due);
        lib_win32_whp_close(&m);
        assert(!m.partition && !m.emulator && !m.alarm);
    }
}
