#pragma once
#include <windows.h>
DWORD worker_base_channel_open(HANDLE *out_pipe,HANDLE *out_peer,HANDLE *out_ready,DWORD *out_generation);
DWORD worker_base_channel_close(HANDLE *pipe,HANDLE *peer,HANDLE *ready);
