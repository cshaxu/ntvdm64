#pragma once
#include <windows.h>
#include <winternl.h>
#include "../vm/mvdm_vm_capture_interface.h"
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING,PCOEM_STRING,BOOLEAN);
DWORD compat_command_prepare_text(PCSTR,PCSTR,PANSI_STRING,PANSI_STRING);
