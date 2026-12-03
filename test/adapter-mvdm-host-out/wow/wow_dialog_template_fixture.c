#include <windows.h>
#include "wow_control_resource_abi.h"
#include "wow_dialog_flags.h"
#include "wow_user_registered_callbacks.h"
#include <stdio.h>

typedef VOID (APIENTRY *PFNW32ET)(VOID);
#include "non-mvdm/public/internal/windows/inc/wowuserp.h"

/* The selected clres.c template walker forwards to this fixture's manager. */
C_ASSERT(sizeof(DLGTEMPLATE) == 18);
C_ASSERT(sizeof(DLGITEMTEMPLATE) == 18);
C_ASSERT(sizeof(DLGTEMPLATE2) == 26);
C_ASSERT(sizeof(DLGITEMTEMPLATE2) == 24);
DWORD WINAPI GetSizeDialogTemplate(HINSTANCE, LPCDLGTEMPLATE);
int WINAPI wow_original_DialogBoxIndirectParamAorW(HINSTANCE, LPCDLGTEMPLATEW,
    HWND, DLGPROC, LPARAM, UINT);

static __declspec(align(4)) BYTE bytes[128];
static DWORD version;
static PFNWOWHANDLERSIN callbacks;
static unsigned version_calls, manager_calls, failures;
static DWORD manager_bytes;
static UINT manager_flags;
static HWND manager_owner;
static LPARAM manager_parameter;
#define MODULE ((HINSTANCE)(ULONG_PTR)0x12340001)
#define OWNER ((HWND)(ULONG_PTR)0x2345)
#define CHECK(x) do { if (!(x)) { ++failures; \
    printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static DWORD WINAPI dialog_fixture_version(HANDLE module)
{
    CHECK(module == MODULE);
    ++version_calls;
    return version;
}

const struct tagAPFNWOWHANDLERSIN *WINAPI wow_user_registered_callbacks(void)
{
    return &callbacks;
}

INT_PTR WINAPI InternalDialogBox(HANDLE module, LPDLGTEMPLATE resource,
    HWND owner, DLGPROC procedure, LPARAM parameter, UINT flags)
{
    CHECK(module == MODULE && (BYTE *)resource == bytes && procedure == NULL);
    ++manager_calls;
    manager_bytes = GetSizeDialogTemplate(module, resource);
    manager_flags = flags;
    manager_owner = owner;
    manager_parameter = parameter;
    return -29;
}

static void word_at(unsigned offset, WORD value)
{ CopyMemory(bytes + offset, &value, sizeof(value)); }

static void standard(void)
{ ZeroMemory(bytes, sizeof(bytes)); }

static void extended(void)
{
    ZeroMemory(bytes, sizeof(bytes));
    ((LPDLGTEMPLATE2)bytes)->wDlgVer = 1;
    ((LPDLGTEMPLATE2)bytes)->wSignature = 0xffff;
}

int __cdecl main(void)
{
    unsigned calls;
    callbacks.pfnGetExpWinVer = dialog_fixture_version;
    standard();
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 24);
    CHECK(version_calls == 0);
    ((LPDLGTEMPLATE)bytes)->style = 0x4000; /* outside DS_VALID40 */
    version = 0x030a;
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 24);
    version = 0x0400;
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 0);
    calls = manager_calls;
    CHECK(wow_original_DialogBoxIndirectParamAorW(MODULE, (LPCDLGTEMPLATEW)bytes,
        OWNER, NULL, 81, 0xffff) == -1 && manager_calls == calls);

    standard();
    ((LPDLGTEMPLATE)bytes)->style = DS_SETFONT;
    word_at(24, 8); word_at(26, 'Z'); /* font point size and UTF-16 name */
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 32);
    standard();
    ((LPDLGTEMPLATE)bytes)->cdit = 1;
    word_at(42, 0xffff); word_at(44, 0x81); /* EDIT class ordinal */
    word_at(46, 'x');
    word_at(50, 6); /* Original walker advances payload plus this WORD. */
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 60);
    CHECK(wow_original_DialogBoxIndirectParamAorW(MODULE, (LPCDLGTEMPLATEW)bytes,
        OWNER, NULL, 81, 0xffff) == -29);
    CHECK(manager_calls == calls + 1);
    CHECK(manager_bytes == 60 && manager_flags ==
        (SCDLG_CLIENT | SCDLG_ANSI | SCDLG_16BIT));
    CHECK(manager_owner == OWNER && manager_parameter == 81);

    extended();
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 32);
    ((LPDLGTEMPLATE2)bytes)->style = DS_SETFONT;
    word_at(32, 8); word_at(34, 400); bytes[36] = 1;
    bytes[37] = DEFAULT_CHARSET; word_at(38, 'Z');
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 44);
    extended();
    ((LPDLGTEMPLATE2)bytes)->cDlgItems = 1;
    word_at(56, 0xffff); word_at(58, 0x81);
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 64);
    calls = version_calls;
    ((LPDLGTEMPLATE2)bytes)->style = 0x4000;
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 0);
    CHECK(version_calls == calls); /* Extended validation does not query version. */
    extended();
    ((LPDLGTEMPLATE2)bytes)->wDlgVer = 2;
    CHECK(GetSizeDialogTemplate(MODULE, (LPCDLGTEMPLATE)bytes) == 32);
    printf("dialog_template_failures=%u\n", failures);
    return failures != 0;
}
