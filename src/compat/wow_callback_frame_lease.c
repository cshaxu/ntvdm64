#include "wow_callback_frame_lease.h"

#include "compat/include/wow_user_failure.h"
#include "compat/include/wow_worker_state.h"

extern unsigned short __cdecl getCS(void);
extern unsigned short __cdecl getIP(void);
/* ADAPTER-WOW-099: existing original CCPU bodies, selected Win32 ABI. */
extern int32_t __cdecl c_getPE(void);
extern int32_t __cdecl c_getVM(void);
extern int32_t __cdecl c_getCPL(void);
extern void __cdecl c_setPE(int32_t value);
extern void __cdecl c_setVM(int32_t value);
extern void __cdecl c_setCPL(int32_t value);
extern int32_t __cdecl c_setCS(uint16_t value);
extern int32_t __cdecl c_setSS(uint16_t value);
extern void __cdecl setSP(uint16_t value);
extern void __cdecl setIP(uint16_t value);

void __cdecl wow_callback_control_capture(wow_callback_control *control)
{
    control->cs = getCS();
    control->ip = getIP();
    control->pe = c_getPE();
    control->vm = c_getVM();
    control->cpl = c_getCPL();
}

int __cdecl wow_callback_control_restore(const wow_callback_control *control,
    uint32_t caller_stack)
{
    DWORD error = GetLastError();
    if (!wow_user_worker_active()) { SetLastError(error); return 0; }
    /* Reload against current descriptor/memory authorities. In particular
     * no saved CR3, descriptor cache, video or NPX value is reinstated. */
    c_setPE(control->pe);
    c_setVM(control->vm);
    c_setCPL(control->cpl);
    if (c_setCS(control->cs) || c_setSS((uint16_t)(caller_stack >> 16)))
        wow_user_native_call_failed("callback-control-selector", ERROR_INVALID_ADDRESS);
    setSP((uint16_t)caller_stack);
    setIP(control->ip);
    SetLastError(error);
    return 1;
}
