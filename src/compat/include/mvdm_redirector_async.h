#pragma once
#include <windows.h>
BOOL mvdm_redirector_async_prepare(void **,DWORD *,DWORD *,BOOL *,DWORD *,WORD,WORD,BOOL,BOOL,BYTE **,WORD *);
BOOL mvdm_redirector_async_complete(void *,DWORD,DWORD);
void mvdm_redirector_async_release(void **);
