#pragma once
#include <windows.h>

/* Borrowed on the caller's thread only while pending. Return zero on completion. */
typedef DWORD (*lib_win32_pipe_wait)(void *context,BOOL write);
DWORD lib_win32_pipe_transfer(HANDLE pipe,HANDLE peer,HANDLE stop,HANDLE event,
    BOOL write,void *buffer,DWORD bytes,lib_win32_pipe_wait wait,void *context);
