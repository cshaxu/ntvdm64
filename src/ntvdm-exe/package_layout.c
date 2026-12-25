#include "package_layout.h"
#include "compat/include/system_root.h"
#include <windows.h>
#include <string.h>

int ntvdm_exe_app_package_layout_validate_command_configuration_root(const ntvdm_exe_session *s)
{
    const char *root=ntvdm_exe_session_mvdm_system_root(s);
    if(!root)return 0;
    char dos[64];
    DWORD n=GetShortPathNameA(root,dos,sizeof dos);
    /* NTDOS stores the short root twice in its 64-byte SHELL record. */
    if(!n || n>=sizeof dos || n*2+sizeof("\\system32\\command.com /p \\system32")>64)return 0;
    size_t bytes=strlen(root);
    return bytes+!strchr("\\/",root[bytes-1])+sizeof("system32\\autoexec.nt")<=MAX_PATH+12;
}
int ntvdm_exe_app_package_layout_set_process_media_roots(ntvdm_exe_session *s)
{
    char path[COMPAT_WORKER_SYSTEM_ROOT_BYTES];
    return compat_guest_fs_system_root_a(path,sizeof path)==0 && ntvdm_exe_session_set_mvdm_system_root(s,path);
}
