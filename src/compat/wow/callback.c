#include "../xp-abi/wow_callback_frame_lease.h"
#include "compat/include/wow_worker_state.h"
#include "compat/wow/wow_user_failure_interface.h"

uint16_t __cdecl getIP(void), __cdecl getCS(void);
void __cdecl setSP(uint16_t), __cdecl setIP(uint16_t);
int32_t __cdecl c_getCPL(void), __cdecl c_getPE(void), __cdecl c_getVM(void);
void __cdecl c_setCPL(int32_t), __cdecl c_setVM(int32_t), __cdecl c_setPE(int32_t);
int32_t __cdecl c_setSS(uint16_t), __cdecl c_setCS(uint16_t);

void WINAPI wow_callback_control_capture(wow_callback_control *out) {
    *out = (wow_callback_control){getCS(),getIP(),c_getPE(),c_getVM(),c_getCPL()};
}
BOOL WINAPI wow_callback_control_restore(const wow_callback_control *state,uint32_t ss_sp) {
    DWORD error = GetLastError();
    BOOL live = wow_user_worker_active();
    if (live) {
        c_setPE(state->pe);
        c_setVM(state->vm);
        c_setCPL(state->cpl);
        if (c_setCS(state->cs) != 0 || c_setSS(HIWORD(ss_sp)) != 0)
            compat_wow_user_native_call_failed("callback control",ERROR_INVALID_ADDRESS);
        setSP(LOWORD(ss_sp));
        setIP(state->ip);
    }
    SetLastError(error);
    return live;
}
