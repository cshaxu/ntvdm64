#include <windows.h>
#include <stdint.h>
#include <stdio.h>

/* The current WU32LoadBitmap body is extracted at test time.  This observes
 * original resource pointer and output-slot order without copying its logic. */
typedef WORD HAND16;
typedef struct { DWORD f4, f3, f2; HAND16 f1; } LOADBITMAP16, *PLOADBITMAP16;
typedef LOADBITMAP16 *PVDMFRAME;
static BYTE mvdm_host_wow32_test_fixture_bytes[12];
static int mvdm_host_wow32_test_errors, mvdm_host_wow32_test_output_calls, mvdm_host_wow32_test_has_data;
#define FASTCALL
#define GETARGPTR(f,s,a) do {(void)(s);(a)=(f);}while(0)
#define GETPSZIDPTR(v,p) do {(void)(v);(p)="BITMAP";}while(0)
#define GETMISCPTR(v,p) do {(void)(v);(p)=mvdm_host_wow32_test_has_data ? mvdm_host_wow32_test_fixture_bytes : NULL;}while(0)
#define FETCHDWORD(v) ((DWORD)(v))
#define HINSTRES32(v) ((HANDLE)(ULONG_PTR)(v))
#define GETHBITMAP16(v) ((ULONG)(ULONG_PTR)(v))
#define FREEMISCPTR(p) ((void)(p))
#define FREEPSZIDPTR(p) ((void)(p))
#define FREEARGPTR(p) ((void)(p))
#define RETURN(v) return (v)
static HBITMAP WINAPI mvdm_host_wow32_test_output(HINSTANCE module, LPCSTR name, LPBYTE bytes, DWORD count)
{
    ++mvdm_host_wow32_test_output_calls;
    if (module != (HINSTANCE)(ULONG_PTR)7 || !name || count != sizeof(mvdm_host_wow32_test_fixture_bytes) ||
        bytes != (mvdm_host_wow32_test_has_data ? mvdm_host_wow32_test_fixture_bytes : NULL)) ++mvdm_host_wow32_test_errors;
    return (HBITMAP)(ULONG_PTR)0x77;
}
static struct { HBITMAP (WINAPI *pfnWOWLoadBitmapA)(HINSTANCE, LPCSTR, LPBYTE, DWORD); } pfnOut = { mvdm_host_wow32_test_output };
#include "bitmap-call.inc"
static void mvdm_host_wow32_test_run(int data)
{
    LOADBITMAP16 frame = {sizeof(mvdm_host_wow32_test_fixture_bytes), 0x12340000u, 0, 7};
    ULONG result;
    mvdm_host_wow32_test_has_data = data;
    result = WU32LoadBitmap(&frame);
    if (result != 0x77) ++mvdm_host_wow32_test_errors;
}
int main(void)
{
    mvdm_host_wow32_test_run(1); mvdm_host_wow32_test_run(0);
    if (mvdm_host_wow32_test_output_calls != 2) ++mvdm_host_wow32_test_errors;
    printf("WOW_BITMAP_CALL_ORDER errors=%d output=%d\n", mvdm_host_wow32_test_errors, mvdm_host_wow32_test_output_calls);
    return mvdm_host_wow32_test_errors ? 3 : 0;
}
