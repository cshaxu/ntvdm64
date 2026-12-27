#include "../xp-abi/nt.h"
#include "compat/include/dem_restart_hint.h"

void DemCaptureRestartHint(DEM_RESTART_HINT *key,PFILE_BOTH_DIR_INFORMATION row)
{
    key->Length=row && row->FileNameLength<=sizeof key->Name?row->FileNameLength:0;
    if(key->Length){key->Index=row->FileIndex;memcpy(key->Name,row->FileName,key->Length);}
}
NTSTATUS DemFindRestartHint(DEM_RESTART_HINT *key,HANDLE dir,PVOID buf,ULONG capacity,PVOID *match)
{
    IO_STATUS_BLOCK io;
    BOOLEAN restart=TRUE;
    *match=NULL;
    do{
        NTSTATUS rc=NtQueryDirectoryFile(dir,NULL,NULL,NULL,&io,buf,capacity,FileBothDirectoryInformation,FALSE,NULL,restart);
        if(!NT_SUCCESS(rc))return rc;
        restart=FALSE;
        for(ULONG pos=0;pos<io.Information;){
            PFILE_BOTH_DIR_INFORMATION row=(void *)((BYTE *)buf+pos);
            if(key->Index==row->FileIndex && key->Length==row->FileNameLength &&
               !memcmp(key->Name,row->FileName,key->Length)){
                *match=row;return STATUS_SUCCESS;
            }
            if(!row->NextEntryOffset)break;
            pos+=row->NextEntryOffset;
        }
    }while(TRUE);
}
