#pragma once
#include <windows.h>
DWORD lib_win32_pipe_pair_create(PCWSTR name,HANDLE *out_server,HANDLE *out_client);
