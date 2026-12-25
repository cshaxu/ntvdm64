#include <nt.h>
#include <ntrtl.h>
#include <nturtl.h>
#include <windows.h>
#include <oemuni.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat/include/guest_fs.h"
#include "compat/include/guest_oem_bindings.h"

static int mvdm_host_dem_test_scenario, mvdm_host_dem_test_creates, mvdm_host_dem_test_removes, mvdm_host_dem_test_posts, mvdm_host_dem_test_errors, mvdm_host_dem_test_closed, mvdm_host_dem_test_bad;
static USHORT mvdm_host_dem_test_ax, mvdm_host_dem_test_bp, mvdm_host_dem_test_bx, mvdm_host_dem_test_cx, mvdm_host_dem_test_carry;
static CHAR mvdm_host_dem_test_guest_name[64];
static WCHAR mvdm_host_dem_test_removed[2][64];
static HANDLE WINAPI mvdm_host_dem_test_create_provider(LPCWSTR name, DWORD access, DWORD share,
    LPSECURITY_ATTRIBUTES sa, DWORD disposition, DWORD attributes, HANDLE template_file)
{
    (void)attributes; (void)template_file;
    ++mvdm_host_dem_test_creates;
    if (name[3] != 0xe9 || access != (GENERIC_READ|GENERIC_WRITE) ||
        share != (FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE) ||
        !sa->bInheritHandle || disposition != CREATE_ALWAYS) mvdm_host_dem_test_bad = 1;
    if (mvdm_host_dem_test_creates == 1 || mvdm_host_dem_test_scenario == 3 || mvdm_host_dem_test_scenario == 4 || mvdm_host_dem_test_scenario == 5) {
        SetLastError(ERROR_SHARING_VIOLATION); return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)0x1234;
}
static BOOL WINAPI mvdm_host_dem_test_remove_provider(LPCWSTR name)
{
    if (mvdm_host_dem_test_removes >= 2) { mvdm_host_dem_test_bad = 1; return FALSE; }
    wcscpy(mvdm_host_dem_test_removed[mvdm_host_dem_test_removes++], name);
    return mvdm_host_dem_test_scenario == 1 || mvdm_host_dem_test_scenario == 3 || (mvdm_host_dem_test_scenario == 2 && mvdm_host_dem_test_removes == 2);
}
static BOOL WINAPI mvdm_host_dem_test_post_provider(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (window != HWND_BROADCAST || message != WM_FONTCHANGE || w || l) mvdm_host_dem_test_bad = 1;
    ++mvdm_host_dem_test_posts; return TRUE;
}
static DWORD WINAPI mvdm_host_dem_test_size_provider(HANDLE handle, LPDWORD high)
{ if (handle != (HANDLE)0x1234) mvdm_host_dem_test_bad = 1; *high = 0; return 0; }
static BOOL WINAPI mvdm_host_dem_test_close_provider(HANDLE handle)
{ (void)handle; ++mvdm_host_dem_test_closed; return TRUE; }
#define CreateFileW mvdm_host_dem_test_create_provider
#define RemoveFontResourceW mvdm_host_dem_test_remove_provider
#include "mvdm-host/oemuni/file.c"

/* Test-only CPU/guest-memory inputs, not a replacement DEM implementation. */
#define GetVDMAddr(segment, offset) ((void)(segment), (void)(offset), mvdm_host_dem_test_guest_name)
#define getDS() 0
#define getSI() 0
#define getCX() 0
#define setAX(v) (mvdm_host_dem_test_ax=(v))
#define setBP(v) (mvdm_host_dem_test_bp=(v))
#define setBX(v) (mvdm_host_dem_test_bx=(v))
#define setCX(v) (mvdm_host_dem_test_cx=(v))
#define setCF(v) (mvdm_host_dem_test_carry=(v))
#define DEM_CREATE 0
/* Selected demfile.c:327-328 and dosdef.h:27-29 fixture inputs. */
#define DEM_CREATE_NEW 1
#define ATTR_ALL (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY)
#define ATTR_IGNORE (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_ARCHIVE | 0x40)
#define DOS_ATTR_MASK 0x0037
#define ATTR_VOLUME_ID 8
#define DRIVEBYTE 0
#define LABELOFF 3
static USHORT demCreateLabel(CHAR drive, PCHAR label)
{ (void)drive; (void)label; mvdm_host_dem_test_bad=1; return 1; }
static BOOL IsCdRomFile(PSTR path) { (void)path; return FALSE; }
static VOID demClientError(HANDLE h, CHAR drive)
{ (void)h; (void)drive; ++mvdm_host_dem_test_errors; mvdm_host_dem_test_carry=1; mvdm_host_dem_test_ax=(USHORT)GetLastError(); }
#define PostMessage mvdm_host_dem_test_post_provider
#define GetFileSize mvdm_host_dem_test_size_provider
#define CloseHandle mvdm_host_dem_test_close_provider
#include "dem-create-body.inc"

int main(void)
{
    if (GetOEMCP()!=437) return 1;
    compat_guest_fs_open_provider(mvdm_host_dem_test_create_provider);
    for (mvdm_host_dem_test_scenario=1; mvdm_host_dem_test_scenario<=5; ++mvdm_host_dem_test_scenario) {
        mvdm_host_dem_test_creates=mvdm_host_dem_test_removes=mvdm_host_dem_test_posts=mvdm_host_dem_test_errors=mvdm_host_dem_test_closed=mvdm_host_dem_test_bad=0; mvdm_host_dem_test_carry=1;
        strcpy(mvdm_host_dem_test_guest_name, mvdm_host_dem_test_scenario==5 ? "C:\\\x82.DAT" : "C:\\\x82.TTF");
        demCreateCommon(DEM_CREATE);
        if (mvdm_host_dem_test_bad || mvdm_host_dem_test_closed) return 2;
        if (mvdm_host_dem_test_scenario<=2) {
            if (mvdm_host_dem_test_creates!=2 || mvdm_host_dem_test_posts!=1 || mvdm_host_dem_test_errors || mvdm_host_dem_test_carry || mvdm_host_dem_test_bp!=0x1234 || mvdm_host_dem_test_ax || mvdm_host_dem_test_bx || mvdm_host_dem_test_cx) return 3;
        } else if (!mvdm_host_dem_test_carry || mvdm_host_dem_test_errors!=1 || mvdm_host_dem_test_ax!=ERROR_SHARING_VIOLATION) return 4;
        if (mvdm_host_dem_test_scenario==1 && mvdm_host_dem_test_removes!=1) return 5;
        if (mvdm_host_dem_test_scenario==2 && (mvdm_host_dem_test_removes!=2 || wcscmp(mvdm_host_dem_test_removed[1],L"C:\\\x00e9.FOT"))) return 6;
        if (mvdm_host_dem_test_scenario==3 && (mvdm_host_dem_test_creates!=2 || mvdm_host_dem_test_removes!=1 || mvdm_host_dem_test_posts!=1)) return 7;
        if (mvdm_host_dem_test_scenario==4 && (mvdm_host_dem_test_creates!=1 || mvdm_host_dem_test_removes!=2 || mvdm_host_dem_test_posts)) return 8;
        if (mvdm_host_dem_test_scenario==5 && (mvdm_host_dem_test_creates!=1 || mvdm_host_dem_test_removes || mvdm_host_dem_test_posts)) return 9;
        printf("S37_DEM_FONT_RETRY scenario=%d creates=%d removes=%d posts=%d errors=%d PASS\n",
            mvdm_host_dem_test_scenario,mvdm_host_dem_test_creates,mvdm_host_dem_test_removes,mvdm_host_dem_test_posts,mvdm_host_dem_test_errors);
    }
    return 0;
}
