#include "common/base_srv/scope.h"
#include "intercept.h"
#include "common/native-hook/installer.h"
#include "lib-win32/process-hook/helper_interface.h"
nthook_context nthook_process_context={0};
void CALLBACK NthookFinishHelper(HWND window,HINSTANCE instance,LPSTR command,INT show)
{
    (void)window;(void)instance;(void)command;(void)show;
    ExitProcess(lib_win32_process_hook_run_helper(nthook_helper_apply,NULL));
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
    BOOL found=FALSE;
    (void)reserved;
    if(reason!=DLL_PROCESS_ATTACH)return TRUE;
    DisableThreadLibraryCalls(instance);
    if(nthook_context_read(&nthook_process_context,&found))return FALSE;
    if(!found)return lib_win32_process_hook_helper_arguments(instance)!=NULL;
    broker_run16_id=nthook_process_context.run16_id;
    return nthook_process_context.mode==NATIVE_HOOK_INTERCEPT && nthook_attach()==NO_ERROR;
}
