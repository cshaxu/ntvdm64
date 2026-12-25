/* Compile the complete production callback control unit with both native
 * defaults and WOW32's x86 /Gz. CPU calls remain explicitly cdecl. */
#include "../../../src/compat/xp-abi/wow_callback_frame_lease.h"
#include "compat/wow/wow_user_failure_interface.h"
#include "compat/include/wow_worker_state.h"
#include <stdio.h>
#include <stdlib.h>

static wow_callback_control compat_wow_test_cpu = { 0x1237, 0x4567, 1, 0, 3 };
static uint16_t compat_wow_test_ss, compat_wow_test_sp;
static BOOL compat_wow_test_active;
static unsigned compat_wow_test_writes;

uint16_t __cdecl getCS(void) { return compat_wow_test_cpu.cs; }
uint16_t __cdecl getIP(void) { return compat_wow_test_cpu.ip; }
int32_t __cdecl c_getPE(void) { return compat_wow_test_cpu.pe; }
int32_t __cdecl c_getVM(void) { return compat_wow_test_cpu.vm; }
int32_t __cdecl c_getCPL(void) { return compat_wow_test_cpu.cpl; }
void __cdecl c_setPE(int32_t v) { ++compat_wow_test_writes; compat_wow_test_cpu.pe = v; }
void __cdecl c_setVM(int32_t v) { ++compat_wow_test_writes; compat_wow_test_cpu.vm = v; }
void __cdecl c_setCPL(int32_t v) { ++compat_wow_test_writes; compat_wow_test_cpu.cpl = v; }
int32_t __cdecl c_setCS(uint16_t v) { ++compat_wow_test_writes; compat_wow_test_cpu.cs = v; return 0; }
int32_t __cdecl c_setSS(uint16_t v) { ++compat_wow_test_writes; compat_wow_test_ss = v; return 0; }
void __cdecl setSP(uint16_t v) { ++compat_wow_test_writes; compat_wow_test_sp = v; }
void __cdecl setIP(uint16_t v) { ++compat_wow_test_writes; compat_wow_test_cpu.ip = v; }
BOOL WINAPI wow_user_worker_active(void) { SetLastError(99); return compat_wow_test_active; }
void WINAPI compat_wow_user_native_call_failed(const char *where, DWORD error)
{ (void)where; (void)error; abort(); }

int __cdecl main(void)
{
    wow_callback_control saved;
    const uint32_t stack = 0x56778001u;
#ifdef CHECK_WOW_STACK
    unsigned before, after;
    __asm mov before, esp
#endif
    wow_callback_control_capture(&saved);
    ZeroMemory(&compat_wow_test_cpu, sizeof(compat_wow_test_cpu));
    compat_wow_test_cpu.vm = 1;
    SetLastError(42);
    if (wow_callback_control_restore(&saved, stack) || compat_wow_test_writes || GetLastError() != 42) return 1;
    compat_wow_test_active = TRUE;
    if (!wow_callback_control_restore(&saved, stack) || compat_wow_test_writes != 7 || GetLastError() != 42 ||
        compat_wow_test_cpu.cs != 0x1237 || compat_wow_test_cpu.ip != 0x4567 || compat_wow_test_cpu.pe != 1 || compat_wow_test_cpu.vm != 0 || compat_wow_test_cpu.cpl != 3 ||
        compat_wow_test_ss != 0x5677 || compat_wow_test_sp != 0x8001) return 2;
#ifdef CHECK_WOW_STACK
    __asm mov after, esp
    if (before != after) return 3;
    puts("WOW_CALLBACK_CONTROL_ABI stack_delta=0");
#endif
    puts("WOW_CALLBACK_CONTROL inactive=0 active=7");
    return 0;
}
