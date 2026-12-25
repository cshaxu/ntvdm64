#ifndef TEST_WORKER_PERFORMANCE_H
#define TEST_WORKER_PERFORMANCE_H
#include <windows.h>
#include "compat/include/mvdm_softpc_mouse_bridge.h"
/* Test-link only. No file I/O on measured paths; flush after ownership release.
 * One imported machine per worker, matching the selected product profile. */
BOOL worker_performance_enabled(void);
LONGLONG worker_performance_clock(void);
void worker_performance_record(const char *,LONGLONG,DWORD,DWORD);
/* Sum of disjoint API-call durations, not a continuous phase interval. */
void worker_performance_record_total(const char *,LONGLONG,DWORD,DWORD);
/* Fixed aggregate counters avoid turning a high-frequency graphics damage
 * measurement into an 8192-record trace or a producer-side file workload. */
void worker_performance_graphics_invalidate(LONGLONG,DWORD,DWORD);
void worker_performance_graphics_signal(LONGLONG,DWORD);
void worker_performance_graphics_copy(LONGLONG,DWORD,DWORD);
void worker_performance_push(compat_console_mouse_queue *,DWORD,int,LONGLONG);
void worker_performance_take(compat_console_mouse_queue *,DWORD,DWORD,int,LONGLONG);
void worker_performance_flush(void);
#endif
