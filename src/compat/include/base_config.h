/* Package paths are borrowed for this call. The caller frees the result with RtlFreeUnicodeString. */
#ifndef OPENNT_BASE_CONFIG_H
#define OPENNT_BASE_CONFIG_H
#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>
#define MAX_VDM_CFG_LINE 256
BOOL BaseGetVdmConfigInfo(PCSTR, PCSTR, ULONG, ULONG, PUNICODE_STRING, PULONG);
#endif
