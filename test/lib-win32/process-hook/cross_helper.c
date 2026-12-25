#include <windows.h>
#include <string.h>
#include "lib-win32/process-hook/helper_interface.h"
#include "fixture_staging.h"
static const BYTE lib_win32_process_hook_test_payload[8]={0x19,0x81,0x03,0x57,0x44,0x35,0x7a,0x21};
static DWORD lib_win32_process_hook_test_apply(HANDLE child,const void *packet,DWORD size,PCWSTR dll,void *unused)
{
    (void)dll;(void)unused;
    if(size!=sizeof(lib_win32_process_hook_test_payload)||memcmp(packet,lib_win32_process_hook_test_payload,sizeof(lib_win32_process_hook_test_payload)))return ERROR_INVALID_DATA;
    return lib_win32_process_hook_test_stage_payload(child,packet,size);
}
void CALLBACK Finish(HWND window,HINSTANCE instance,LPSTR command,INT show)
{(void)window;(void)instance;(void)command;(void)show;ExitProcess(lib_win32_process_hook_run_helper(lib_win32_process_hook_test_apply,NULL));}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{(void)instance;(void)reason;(void)reserved;return TRUE;}
