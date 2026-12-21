#pragma once
#include <windows.h>

/* Borrow the process. Never publish an unsupported architecture. */
DWORD win32_process_image_machine(HANDLE process,WORD *machine);
