#pragma once
#include <windows.h>
#include <winternl.h>
#include "mvdm_vm_capture.h"
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING,PCOEM_STRING,BOOLEAN);
DWORD ntvdm_command_prepare_text(PCSTR,PCSTR,PANSI_STRING,PANSI_STRING);
