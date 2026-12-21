#include "wow_callback_frame_lease.h"
#include "compat/include/wow_user_failure.h"
#include "compat/include/wow_worker_state.h"

uint16_t __cdecl getCS(void),__cdecl getIP(void);
int32_t __cdecl c_getPE(void),__cdecl c_getVM(void),__cdecl c_getCPL(void);
void __cdecl c_setPE(int32_t),__cdecl c_setVM(int32_t),__cdecl c_setCPL(int32_t);
int32_t __cdecl c_setCS(uint16_t),__cdecl c_setSS(uint16_t);
void __cdecl setIP(uint16_t),__cdecl setSP(uint16_t);

void WINAPI wow_callback_control_capture(wow_callback_control *saved)
{
    saved->cs=getCS();saved->ip=getIP();
    saved->pe=c_getPE();saved->vm=c_getVM();saved->cpl=c_getCPL();
}
BOOL WINAPI wow_callback_control_restore(const wow_callback_control *saved,uint32_t stack)
{
    DWORD last=GetLastError();
    BOOL active=wow_user_worker_active();
    if(active){
        c_setPE(saved->pe);c_setVM(saved->vm);c_setCPL(saved->cpl);
        if(c_setCS(saved->cs)||c_setSS(HIWORD(stack)))
            wow_user_native_call_failed("callback control",ERROR_INVALID_ADDRESS);
        setSP(LOWORD(stack));setIP(saved->ip);
    }
    SetLastError(last);
    return active;
}
