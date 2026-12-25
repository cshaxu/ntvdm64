#include <windows.h>
#include <stdio.h>

/* Compile the extracted current WU32LoadCursor body, not a copied algorithm.
 * Its resource access and 16-bit alias manager are observed at their actual
 * call boundary; the native output callback is deliberately a finite stub. */
typedef WORD HAND16;
typedef ULONG HAND32;
typedef char *PSZ;
typedef struct {
    WORD f1;
    DWORD f2;
    DWORD f3;
    DWORD f4;
    WORD f5;
    DWORD f6;
    LPTSTR f7;
} LOADCURSOR16, *PLOADCURSOR16;
typedef LOADCURSOR16 *PVDMFRAME;

static unsigned mvdm_host_wow32_test_errors, mvdm_host_wow32_test_output_errors, mvdm_host_wow32_test_alias_errors, mvdm_host_wow32_test_return_errors;
static unsigned mvdm_host_wow32_test_step, mvdm_host_wow32_test_calls, mvdm_host_wow32_test_aliases, mvdm_host_wow32_test_has_data;
static BYTE mvdm_host_wow32_test_resource[8];
static PSZ mvdm_host_wow32_test_resource_name = (PSZ)MAKEINTRESOURCEA(42);
static LPTSTR mvdm_host_wow32_test_expected_type;
static WORD mvdm_host_wow32_test_expected_kind;

#define FASTCALL
#define GETARGPTR(frame,size,arg) do { (void)(size); ++mvdm_host_wow32_test_step; (arg)=(frame); } while (0)
#define GETPSZIDPTR(vp,p) do { (void)(vp); ++mvdm_host_wow32_test_step; (p)=mvdm_host_wow32_test_resource_name; } while (0)
#define GETMISCPTR(vp,p) do { (void)(vp); ++mvdm_host_wow32_test_step; (p)=mvdm_host_wow32_test_has_data ? mvdm_host_wow32_test_resource : NULL; } while (0)
#define FETCHWORD(value) ((WORD)(value))
#define HINSTRES32(value) ((HANDLE)(ULONG_PTR)(value))
#define FREEMISCPTR(p) do { (void)(p); ++mvdm_host_wow32_test_step; } while (0)
#define FREEPSZIDPTR(p) do { (void)(p); ++mvdm_host_wow32_test_step; } while (0)
#define FREEARGPTR(p) do { (void)(p); ++mvdm_host_wow32_test_step; } while (0)
#define RETURN(value) return (value)
#define HANDLE_TYPE_CURSOR 0x01
#define HANDLE_TYPE_ICON 0x02

static BOOL MBToWCS(PSZ source, int source_count, LPWSTR *destination,
    int destination_count, BOOL allocate)
{
    (void)source; (void)source_count; (void)destination;
    (void)destination_count; (void)allocate;
    return FALSE;
}

static HANDLE WINAPI mvdm_host_wow32_test_output(HANDLE module, LPTSTR module_name,
    DWORD version, LPCTSTR name, DWORD size, PVOID bytes, LPTSTR type,
    BOOL client_side)
{
    ++mvdm_host_wow32_test_calls;
    /* XP wucursor.c:369-376 passes NULL for the unused module-name field. */
    if (module != (HANDLE)(ULONG_PTR)7 || module_name != NULL ||
        version != 0x30a || name != (LPCTSTR)mvdm_host_wow32_test_resource_name ||
        size != 8 || bytes != (mvdm_host_wow32_test_has_data ? mvdm_host_wow32_test_resource : NULL) ||
        type != mvdm_host_wow32_test_expected_type || client_side) { ++mvdm_host_wow32_test_errors; ++mvdm_host_wow32_test_output_errors; }
    return (HANDLE)(ULONG_PTR)0x4567;
}

static ULONG SetupResCursorIconAlias(HAND16 instance, HAND32 handle,
    PSZ name, HAND16 resource_handle, WORD kind)
{
    ++mvdm_host_wow32_test_aliases;
    if (instance != 7 || handle != 0x4567 || name != mvdm_host_wow32_test_resource_name ||
        resource_handle != 9 || kind != mvdm_host_wow32_test_expected_kind) { ++mvdm_host_wow32_test_errors; ++mvdm_host_wow32_test_alias_errors; }
    return handle;
}
static struct {
    HANDLE (WINAPI *pfnServerLoadCreateCursorIcon)(HANDLE, LPTSTR, DWORD,
        LPCTSTR, DWORD, PVOID, LPTSTR, BOOL);
} pfnOut = { mvdm_host_wow32_test_output };

#pragma warning(disable: 4305 4306)
#include "cursor-call.inc"

static void mvdm_host_wow32_test_run(ULONG_PTR type, BOOL bytes)
{
    LOADCURSOR16 frame = {7, 0, 0, 8, 9, 0x30a, (LPTSTR)type};
    ULONG result;
    mvdm_host_wow32_test_has_data = bytes;
    mvdm_host_wow32_test_expected_type = (LPTSTR)type;
    mvdm_host_wow32_test_expected_kind = (WORD)type == (WORD)(ULONG_PTR)RT_CURSOR ?
        HANDLE_TYPE_CURSOR : HANDLE_TYPE_ICON;
    mvdm_host_wow32_test_step = 0;
    result = WU32LoadCursor(&frame);
    if (result != 0x4567 || mvdm_host_wow32_test_step != 6) { ++mvdm_host_wow32_test_errors; ++mvdm_host_wow32_test_return_errors; }
}

int __cdecl main(void)
{
    mvdm_host_wow32_test_run((ULONG_PTR)RT_CURSOR, TRUE);
    mvdm_host_wow32_test_run((ULONG_PTR)RT_ICON, TRUE);
    mvdm_host_wow32_test_run((ULONG_PTR)RT_CURSOR, FALSE);
    if (mvdm_host_wow32_test_calls != 3 || mvdm_host_wow32_test_aliases != 3) ++mvdm_host_wow32_test_errors;
    printf("WOW_CURSOR_CALL_ORDER errors=%u cases=3 output=%u aliases=%u output_errors=%u alias_errors=%u return_errors=%u\n",
        mvdm_host_wow32_test_errors, mvdm_host_wow32_test_calls, mvdm_host_wow32_test_aliases, mvdm_host_wow32_test_output_errors, mvdm_host_wow32_test_alias_errors, mvdm_host_wow32_test_return_errors);
    return mvdm_host_wow32_test_errors ? 3 : 0;
}
