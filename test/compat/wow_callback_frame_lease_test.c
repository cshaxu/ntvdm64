/* Compile the complete production callback control unit with both native
 * defaults and WOW32's x86 /Gz. CPU calls remain explicitly cdecl. */
#include "wow_callback_frame_lease.h"
#include "compat/include/wow_user_failure.h"
#include "compat/include/wow_worker_state.h"
#include <stdio.h>
#include <stdlib.h>

static wow_callback_control cpu = { 0x1237, 0x4567, 1, 0, 3 };
static uint16_t ss, sp;
static BOOL active;
static unsigned writes;

uint16_t __cdecl getCS(void) { return cpu.cs; }
uint16_t __cdecl getIP(void) { return cpu.ip; }
int32_t __cdecl c_getPE(void) { return cpu.pe; }
int32_t __cdecl c_getVM(void) { return cpu.vm; }
int32_t __cdecl c_getCPL(void) { return cpu.cpl; }
void __cdecl c_setPE(int32_t v) { ++writes; cpu.pe = v; }
void __cdecl c_setVM(int32_t v) { ++writes; cpu.vm = v; }
void __cdecl c_setCPL(int32_t v) { ++writes; cpu.cpl = v; }
int32_t __cdecl c_setCS(uint16_t v) { ++writes; cpu.cs = v; return 0; }
int32_t __cdecl c_setSS(uint16_t v) { ++writes; ss = v; return 0; }
void __cdecl setSP(uint16_t v) { ++writes; sp = v; }
void __cdecl setIP(uint16_t v) { ++writes; cpu.ip = v; }
BOOL WINAPI wow_user_worker_active(void) { SetLastError(99); return active; }
void WINAPI wow_user_native_call_failed(const char *where, DWORD error)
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
    ZeroMemory(&cpu, sizeof(cpu));
    cpu.vm = 1;
    SetLastError(42);
    if (wow_callback_control_restore(&saved, stack) || writes || GetLastError() != 42) return 1;
    active = TRUE;
    if (!wow_callback_control_restore(&saved, stack) || writes != 7 || GetLastError() != 42 ||
        cpu.cs != 0x1237 || cpu.ip != 0x4567 || cpu.pe != 1 || cpu.vm != 0 || cpu.cpl != 3 ||
        ss != 0x5677 || sp != 0x8001) return 2;
#ifdef CHECK_WOW_STACK
    __asm mov after, esp
    if (before != after) return 3;
    puts("WOW_CALLBACK_CONTROL_ABI stack_delta=0");
#endif
    puts("WOW_CALLBACK_CONTROL inactive=0 active=7");
    return 0;
}
