/* Exercise original cmdkeyb.c's configured, absent and malformed branches
 * without changing the host keyboard layout or Registry.  The production PIF
 * test verifies startup independently; this fixture supplies only its Console
 * layout input so each original reader outcome can be deterministic. */
#define WINNT 1
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

BOOL bPifFastPaste;
static CHAR mvdm_host_command_test_layout_name[KL_NAMELENGTH];
static USHORT mvdm_host_command_test_result_dx;
static CHAR mvdm_host_command_test_guest_bytes[512];
static BOOL mvdm_host_command_test_layout_unavailable;
static unsigned mvdm_host_command_test_console_initializations;
static unsigned mvdm_host_command_test_environment_queries;
static BOOL mvdm_host_command_test_package_directory;
unsigned int __cdecl keyboard_fixture_system_directory(char *,unsigned int);
BOOL LocateKDF(CHAR *,WORD,WORD,LPSTR,DWORD *);

/* The initial layout cases keep historical native directory inputs.
 * The default KDF case selects the real package-directory implementation.
 * Neither input may be queried when the layout is unavailable. */
UINT WINAPI MvdmGetConsoleCP(VOID)
{
    ++mvdm_host_command_test_environment_queries;
    return GetConsoleCP();
}
unsigned int __cdecl NtvdmGetSystemDirectoryA(char *path,unsigned int capacity)
{
    ++mvdm_host_command_test_environment_queries;
    return mvdm_host_command_test_package_directory ? keyboard_fixture_system_directory(path,capacity) :
        GetSystemDirectoryA(path,capacity);
}

/* Any original allocation-failure exit is a fixture failure, not success. */
int RcMessageBox(USHORT id, CHAR *a, CHAR *b, ULONG flags)
{ (void)id;(void)a;(void)b;(void)flags;abort(); }
VOID TerminateVDM(VOID) { abort(); }

VOID cmdGetKbdLayout(VOID);
BOOL compat_wow_shadow_registry_initialize(VOID);
VOID compat_wow_shadow_registry_shutdown(VOID);

USHORT getDX(VOID) { return 0; }
USHORT getDS(VOID) { return 0; }
USHORT getSI(VOID) { return 0; }
USHORT getCX(VOID) { return 0; }
VOID setDX(USHORT value) { mvdm_host_command_test_result_dx=value; }
PVOID GetVDMAddr(USHORT segment, USHORT offset)
{
    (void)segment;
    (void)offset;
    return mvdm_host_command_test_guest_bytes;
}
UCHAR *__cdecl Sim32pGetVDMPointer(ULONG address, UCHAR protected_mode)
{
    (void)address;
    (void)protected_mode;
    return (UCHAR *)mvdm_host_command_test_guest_bytes;
}
VOID cmdInitConsole(VOID) { ++mvdm_host_command_test_console_initializations; }
BOOL WINAPI GetConsoleKeyboardLayoutNameA(LPSTR name)
{
    if (mvdm_host_command_test_layout_unavailable) { SetLastError(ERROR_INVALID_HANDLE);return FALSE; }
    return strcpy_s(name,KL_NAMELENGTH,mvdm_host_command_test_layout_name)==0;
}

static BOOL mvdm_host_command_test_write_file(LPCSTR path, LPCSTR text)
{
    HANDLE file;
    DWORD bytes,written;

    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return FALSE;
    bytes=(DWORD)lstrlenA(text);
    if (!WriteFile(file,text,bytes,&written,NULL) || written!=bytes) {
        CloseHandle(file);
        return FALSE;
    }
    CloseHandle(file);
    return TRUE;
}

static int mvdm_host_command_test_run_case(LPCSTR module, LPCSTR name, LPCSTR file_text, USHORT expected)
{
    CHAR path[MAX_PATH],*slash;

    if (!GetModuleFileNameA(NULL,path,sizeof(path))) return 1;
    slash=strrchr(path,'\\');
    if (!slash) return 1;
    lstrcpyA(slash+1,"NTVDM.REG");
    if (!mvdm_host_command_test_write_file(path,file_text)) return 1;
    lstrcpyA(mvdm_host_command_test_layout_name,name);
    mvdm_host_command_test_result_dx=0xffffu;
    bPifFastPaste=FALSE;
    if (!compat_wow_shadow_registry_initialize()) {
        DeleteFileA(path);
        return 1;
    }
    cmdGetKbdLayout();
    compat_wow_shadow_registry_shutdown();
    DeleteFileA(path);
    if (mvdm_host_command_test_result_dx!=expected) return 1;
    printf("S45_CMDKEYB_%s_OK\n",module);
    return 0;
}

static int mvdm_host_command_test_default_kdf_case(void)
{
    CHAR ini[MAX_PATH],expected[MAX_PATH+40],actual[MAX_PATH+40],native[MAX_PATH],*slash;
    DWORD size;
    BOOL found;
    int result=1;
    if (!GetModuleFileNameA(NULL,ini,sizeof(ini)) || !(slash=strrchr(ini,'\\'))) return 1;
    lstrcpyA(slash+1,"NTVDM.REG");
    if (!mvdm_host_command_test_write_file(ini,"Windows Registry Editor Version 5.00\r\n\r\n"
            "[HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\WOW]\r\n")) return 1;
    if (!compat_wow_shadow_registry_initialize()) { DeleteFileA(ini);return 1; }
    mvdm_host_command_test_package_directory=TRUE;
    if (!keyboard_fixture_system_directory(expected,MAX_PATH) ||
            !GetSystemDirectoryA(native,sizeof(native)) || !_stricmp(expected,native)) goto done;
    lstrcatA(expected,"\\KEYBOARD.SYS");
    size=sizeof(actual);
    actual[0]=0;found=LocateKDF("US",0,437,actual,&size);
    printf("KDF_DEFAULT found=%u actual=%s expected=%s\n",found,actual,expected);
    if (!found || strcmp(actual,expected) ||
            size!=strlen(expected)) goto done;
    actual[0]='X';size=1;SetLastError(ERROR_SUCCESS);
    if (LocateKDF("US",0,437,actual,&size) || GetLastError()!=ERROR_INSUFFICIENT_BUFFER ||
            size!=strlen(expected) || actual[0]!='X') goto done;
    puts("S45_CMDKEYB_DEFAULT_KDF_PACKAGE_AND_CAPACITY_OK");
    result=0;
done:
    mvdm_host_command_test_package_directory=FALSE;
    compat_wow_shadow_registry_shutdown();DeleteFileA(ini);
    return result;
}

int main(VOID)
{
    static const CHAR configured[]=
        "Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_LOCAL_MACHINE\\System\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybCodes]\r\n"
        "\"00000409\"=\"US\"\r\n";
    static const CHAR malformed[]=
        "Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_LOCAL_MACHINE\\System\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybCodes]\r\n"
        "\"00000409\"=hex:zz\r\n";
    static const CHAR absent[]=
        "Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_LOCAL_MACHINE\\System\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybCodes]\r\n"
        "\"00000409\"=\"US\"\r\n";

    mvdm_host_command_test_layout_unavailable=TRUE;
    mvdm_host_command_test_result_dx=0xffffu;
    memset(mvdm_host_command_test_guest_bytes,0x55,sizeof(mvdm_host_command_test_guest_bytes));
    cmdGetKbdLayout();
    if (mvdm_host_command_test_result_dx!=0 || mvdm_host_command_test_console_initializations!=1 || mvdm_host_command_test_environment_queries!=0) return 4;
    {
        size_t index;
        for (index=0;index<sizeof(mvdm_host_command_test_guest_bytes);++index)
            if (mvdm_host_command_test_guest_bytes[index]!=0x55) return 5;
    }
    puts("S45_CMDKEYB_UNAVAILABLE_NO_INSTALL_OK");
    mvdm_host_command_test_layout_unavailable=FALSE;
    if (mvdm_host_command_test_run_case("CONFIGURED","00000409",configured,0)) return 1;
    if (mvdm_host_command_test_run_case("MALFORMED","00000409",malformed,0)) return 2;
    if (mvdm_host_command_test_run_case("ABSENT","0000F00D",absent,0)) return 3;
    if (mvdm_host_command_test_default_kdf_case()) return 6;
    return 0;
}
