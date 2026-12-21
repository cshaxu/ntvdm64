#include "lib-win32/process-hook/staging.c"
DWORD process_hook_stage_payload(HANDLE child,const void *packet,DWORD bytes)
{return stage_process(child,NULL,packet,bytes);}
