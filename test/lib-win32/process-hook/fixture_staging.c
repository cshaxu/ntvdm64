#include "lib-win32/process-hook/staging.c"
DWORD lib_win32_process_hook_test_stage_payload(HANDLE child,const void *packet,DWORD bytes)
{return lib_win32_process_hook_stage_impl(child,NULL,packet,bytes);}
