#include "common/base-srv/scope_interface.h"
#include "intercept.h"
#include "common/native-hook/installer_interface.h"
#include "lib-win32/process-hook/helper_interface.h"
common_native_hook_context nthook_dll_process_context={0};
void CALLBACK NthookFinishHelper(HWND window,HINSTANCE instance,LPSTR command,INT show)
{
    (void)window;(void)instance;(void)command;(void)show;
    ExitProcess(lib_win32_process_hook_run_helper(common_native_hook_helper_apply,NULL));
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
    BOOL found=FALSE;
    (void)reserved;
    if(reason!=DLL_PROCESS_ATTACH)return TRUE;
    DisableThreadLibraryCalls(instance);
    if(common_native_hook_context_read(&nthook_dll_process_context,&found))return FALSE;
    if(!found)return lib_win32_process_hook_helper_arguments(instance)!=NULL;
    common_base_srv_broker_run16_id=nthook_dll_process_context.run16_id;
    return nthook_dll_process_context.mode==COMMON_PROTOCOL_NATIVE_HOOK_INTERCEPT && nthook_dll_attach()==NO_ERROR;
}
