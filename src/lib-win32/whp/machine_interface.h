#pragma once
#include <windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>

typedef struct {
    WHV_PARTITION_HANDLE partition;
    WHV_EMULATOR_HANDLE emulator;
    PTP_TIMER alarm;
    SRWLOCK lock;
} lib_win32_whp_machine;

HRESULT lib_win32_whp_open(lib_win32_whp_machine *, UINT64, const WHV_EMULATOR_CALLBACKS *);
void lib_win32_whp_close(lib_win32_whp_machine *);
void lib_win32_whp_cancel(lib_win32_whp_machine *);
void lib_win32_whp_deadline(lib_win32_whp_machine *, const FILETIME *);
HRESULT lib_win32_whp_emulate(lib_win32_whp_machine *, WHV_RUN_VP_EXIT_CONTEXT *);
BOOL lib_win32_whp_interrupt_ready(lib_win32_whp_machine *, HRESULT *);
HRESULT lib_win32_whp_interrupt(lib_win32_whp_machine *, UINT8, BOOL);
HRESULT lib_win32_whp_run(lib_win32_whp_machine *, WHV_RUN_VP_EXIT_CONTEXT *);
