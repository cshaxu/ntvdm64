/* Independently authored synchronous BOP58 VDD; no guest memory or callbacks. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

#define VTD_FREQUENCY 1193180u
typedef void (WINAPI *SET32)(ULONG);
typedef void (__cdecl *SETFLAG)(ULONG);
static SET32 put_eax, put_edx;
static SETFLAG put_cf;
static LARGE_INTEGER origin, frequency;
static uint64_t last_value;
static BOOL ready;

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        HMODULE worker = GetModuleHandleW(NULL);
        put_eax = (SET32)GetProcAddress(worker, "setEAX");
        put_edx = (SET32)GetProcAddress(worker, "setEDX");
        put_cf = (SETFLAG)GetProcAddress(worker, "setCF");
        return put_eax && put_edx && put_cf;
    }
    return TRUE;
}

void WINAPI TmrInit(void)
{
    /* Registration is per worker. Do not reset an already published epoch. */
    if (!ready) {
        ready = QueryPerformanceFrequency(&frequency) && frequency.QuadPart > 0 &&
            (uint64_t)frequency.QuadPart <= UINT64_MAX / VTD_FREQUENCY &&
            QueryPerformanceCounter(&origin) && origin.QuadPart >= 0;
    }
    put_cf(!ready);
}

void WINAPI TmrRead(void)
{
    LARGE_INTEGER now = {0};
    BOOL ok = ready && QueryPerformanceCounter(&now) && now.QuadPart >= origin.QuadPart;
    if (ok) {
        uint64_t delta = (uint64_t)now.QuadPart - (uint64_t)origin.QuadPart;
        uint64_t rate = (uint64_t)frequency.QuadPart;
        uint64_t seconds = delta / rate;
        uint64_t fraction = ((delta % rate) * VTD_FREQUENCY) / rate;
        ok = seconds <= (UINT64_MAX - fraction) / VTD_FREQUENCY;
        if (ok) {
            uint64_t value = seconds * VTD_FREQUENCY + fraction;
            ok = value >= last_value;
            if (ok) last_value = value;
        }
    }
    /* A failed source never silently switches to a different clock/epoch. */
    put_eax((ULONG)last_value);
    put_edx((ULONG)(last_value >> 32));
    put_cf(!ok);
}
