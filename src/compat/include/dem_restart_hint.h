#pragma once
#include "guest_file_nt.h"
typedef struct {ULONG Index,Length;WCHAR Name[256];} DEM_RESTART_HINT;
void DemCaptureRestartHint(DEM_RESTART_HINT *,PFILE_BOTH_DIR_INFORMATION);
NTSTATUS DemFindRestartHint(DEM_RESTART_HINT *,HANDLE,PVOID,ULONG,PVOID *);
