#include "common/base_srv/scope.h"
#include "intercept.h"
#include "common/native-hook/installer.h"
#include "lib-win32/process-hook/helper.h"
nthook_context nthook_process_context={0};
void WINAPI NthookAnchor(void) {}
void CALLBACK NthookFinishHelper(HWND window,HINSTANCE instance,LPSTR command,INT show)
{
    (void)window;(void)instance;(void)command;(void)show;
    ExitProcess(process_hook_run_helper(nthook_helper_apply,NULL));
}
DWORD WINAPI NthookContextFlags(void)
{return nthook_process_context.mode | (nthook_process_context.frontend ? 0x100u : 0u);}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
    BOOL found=FALSE;
    (void)reserved;
    if(reason!=DLL_PROCESS_ATTACH)return TRUE;
    DisableThreadLibraryCalls(instance);
    if(nthook_context_read(&nthook_process_context,&found))return FALSE;
    if(!found)return process_hook_helper_arguments(instance)!=NULL;
    broker_run16_id=nthook_process_context.run16_id;
    return nthook_process_context.mode==NATIVE_HOOK_INTERCEPT && nthook_attach()==NO_ERROR;
}
