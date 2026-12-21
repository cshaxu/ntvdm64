#pragma once
#include <windows.h>

/* Only ERROR_IO_PENDING borrows the buffer and event until finish or drain. */
typedef struct {
    OVERLAPPED io;
    HANDLE pipe;
    DWORD requested;
} common_pipe_operation;
DWORD common_pipe_begin(common_pipe_operation *,HANDLE pipe,HANDLE event,
    BOOL write,void *buffer,DWORD bytes,DWORD *done);
DWORD common_pipe_finish(common_pipe_operation *,DWORD *done);
void common_pipe_cancel_drain(common_pipe_operation *);
DWORD common_pipe_transfer(HANDLE pipe,HANDLE peer,HANDLE stop,HANDLE event,
    BOOL write,void *buffer,DWORD bytes);
