#pragma once
#include <windows.h>

/* Borrowed on the caller's thread only while pending. Return zero on completion. */
typedef DWORD (*common_pipe_wait)(void *context,BOOL write);
DWORD common_pipe_transfer(HANDLE pipe,HANDLE peer,HANDLE stop,HANDLE event,
    BOOL write,void *buffer,DWORD bytes,common_pipe_wait wait,void *context);
