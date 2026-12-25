#ifndef WOW32_DLL_WOW_TASK_TERMINATION_H
#define WOW32_DLL_WOW_TASK_TERMINATION_H

#include <windows.h>
#include <stdint.h>

/* The client resolves the ticket to the original in-process termination entry. */
DWORD WINAPI W32TerminateTaskTicket(uint64_t ticket);

#endif
