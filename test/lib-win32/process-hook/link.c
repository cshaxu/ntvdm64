#include "lib-win32/process-hook/staging_interface.h"
#include "lib-win32/process-hook/helper_interface.h"
#include "lib-win32/process-hook/startup_hooks_interface.h"
#include "../../support/process-hook/late_patch.h"
#include <stdio.h>
int main(void)
{
    if(lib_win32_process_hook_stage_process(NULL,NULL,NULL,0)!=ERROR_INVALID_PARAMETER)return 1;
    if(lib_win32_process_hook_stage_read(NULL,NULL,NULL)!=ERROR_INVALID_PARAMETER)return 2;
    if(lib_win32_process_hook_install_helper(NULL,NULL,NULL,0,NULL)!=ERROR_INVALID_PARAMETER)return 3;
    if(lib_win32_process_hook_run_helper(NULL,NULL)!=ERROR_INVALID_PARAMETER)return 4;
    if(process_hook_late_patch_discard(NULL)!=ERROR_INVALID_STATE)return 5;
    if(lib_win32_process_hook_startup_begin()!=ERROR_SUCCESS)return 6;
    lib_win32_process_hook_startup_abort();
    puts("PROCESS_HOOK_LINK_PASS");return 0;
}
