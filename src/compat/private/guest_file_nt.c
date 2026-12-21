#include <nt.h>
#include "compat/include/dem_restart_hint.h"
void DemCaptureRestartHint(DEM_RESTART_HINT *hint,PFILE_BOTH_DIR_INFORMATION file)
{
    hint->Length=0;
    if(!file||file->FileNameLength>sizeof(hint->Name))return;
    hint->Length=file->FileNameLength;hint->Index=file->FileIndex;
    memcpy(hint->Name,file->FileName,hint->Length);
}
NTSTATUS DemFindRestartHint(DEM_RESTART_HINT *hint,HANDLE h,PVOID buffer,ULONG bytes,PVOID *next)
{
    *next=NULL;
    IO_STATUS_BLOCK ios;
    for(BOOLEAN first=TRUE;;first=FALSE){
        NTSTATUS status=NtQueryDirectoryFile(h,NULL,NULL,NULL,&ios,buffer,bytes,FileBothDirectoryInformation,FALSE,NULL,first);
        if(!NT_SUCCESS(status))return status;
        PFILE_BOTH_DIR_INFORMATION e=buffer;
        for(;;){
            if(e->FileNameLength==hint->Length && !memcmp(e->FileName,hint->Name,e->FileNameLength)){
                *next=e;return STATUS_SUCCESS;
            }
            if(!e->NextEntryOffset)break;
            e=(PFILE_BOTH_DIR_INFORMATION)((BYTE *)e+e->NextEntryOffset);
        }
    }
}
