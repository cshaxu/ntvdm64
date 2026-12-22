#pragma once
#include <windows.h>
DWORD worker_base_io_open(HANDLE *pipe,HANDLE *peer,HANDLE *ready,DWORD *generation);
DWORD worker_base_io_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready);
