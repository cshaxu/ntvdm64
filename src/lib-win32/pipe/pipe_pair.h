#pragma once
#include <windows.h>
DWORD win32_pipe_pair_create(PCWSTR name,HANDLE *server,HANDLE *client);
