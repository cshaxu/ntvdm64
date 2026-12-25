#include <windows.h>
#include <stdio.h>
#include "compat/wow/wow_gdi_alias_interface.h"
static int compat_wow_test_exercise(unsigned count)
{
    WORD aliases[4096];
    WORD batch[1000];
    unsigned i, round;
    LARGE_INTEGER frequency, start, middle, end, inserted, retired;
    QueryPerformanceFrequency(&frequency);
    for (i = 0; i < count; ++i) {
        aliases[i] = mvdm_wow_gdi_handle_from_native((HANDLE)(ULONG_PTR)(0x10000 + i));
        if (!aliases[i]) return 1;
    }
    for (round = 0; round < 9; ++round) {
        QueryPerformanceCounter(&start);
        for (i = 0; i < 10000; ++i) {
            unsigned slot = (i * 313u) % count;
            if (mvdm_wow_gdi_handle_from_native((HANDLE)(ULONG_PTR)(0x10000 + slot)) != aliases[slot]) return 2;
        }
        QueryPerformanceCounter(&middle);
        for (i = 0; i < 10000; ++i) {
            WORD temporary = mvdm_wow_gdi_handle_from_native((HANDLE)(ULONG_PTR)1);
            if (!temporary || mvdm_wow_gdi_handle_to_native(temporary) != (HANDLE)(ULONG_PTR)1) return 3;
            mvdm_wow_gdi_handle_retire(temporary);
        }
        QueryPerformanceCounter(&end);
        for (i = 0; i < 1000; ++i) {
            batch[i] = mvdm_wow_gdi_handle_from_native((HANDLE)(ULONG_PTR)(i + 1));
            if (!batch[i]) return 4;
        }
        QueryPerformanceCounter(&inserted);
        for (i = 0; i < 1000; ++i) mvdm_wow_gdi_handle_retire(batch[i]);
        QueryPerformanceCounter(&retired);
        printf("GDI n=%u round=%u operations=10000 lookup_us=%.3f churn_us=%.3f insert1000_us=%.3f retire1000_us=%.3f\n",
            count, round, 1e6 * (double)(middle.QuadPart-start.QuadPart)/(double)frequency.QuadPart,
            1e6 * (double)(end.QuadPart-middle.QuadPart)/(double)frequency.QuadPart,
            1e6 * (double)(inserted.QuadPart-end.QuadPart)/(double)frequency.QuadPart,
            1e6 * (double)(retired.QuadPart-inserted.QuadPart)/(double)frequency.QuadPart);
    }
    for (i = 0; i < count; ++i) mvdm_wow_gdi_handle_retire(aliases[i]);
    return 0;
}
int main(void) { return compat_wow_test_exercise(16) || compat_wow_test_exercise(128) || compat_wow_test_exercise(4096); }
