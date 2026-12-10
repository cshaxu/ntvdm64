/* VDD wide-result binding to the original DEM search owner. No private table
 * or copied filtering algorithm; all calls occur synchronously in the worker. */
#include "dem.h"
#include "demlfn.h"

extern PLFN_SEARCH_HANDLE_ENTRY dempLFNGetHandleEntry(USHORT);
extern BOOL dempLFNMatchFile(PWIN32_FIND_DATAW, USHORT, USHORT);
extern DWORD dempLFNFindNextFile(HANDLE, PWIN32_FIND_DATAW, USHORT, USHORT);
extern VOID dempLFNFreeHandleEntry(PLFN_SEARCH_HANDLE_ENTRY);
extern BOOL demWOWLFNCloseSearchHandle(USHORT);

/* Label searches own an ordinary DEM entry, but no native directory cursor. */
BOOL __cdecl ntvdm_lfn_search_close(USHORT handle)
{
    PLFN_SEARCH_HANDLE_ENTRY entry=dempLFNGetHandleEntry(handle);
    if(!entry)return FALSE;
    if(entry->hFindHandle==INVALID_HANDLE_VALUE &&
       entry->wMustMatchAttributes==8 && entry->wSearchAttributes==8) {
        dempLFNFreeHandleEntry(entry);
        return TRUE;
    }
    return demWOWLFNCloseSearchHandle(handle);
}

DWORD __cdecl ntvdm_lfn_search_result(USHORT handle, USHORT attributes,
                                     BOOL first, PWIN32_FIND_DATAW data)
{
    PLFN_SEARCH_HANDLE_ENTRY entry = dempLFNGetHandleEntry(handle);
    DWORD status;
    if (!entry) return NT_STATUS_FROM_WIN32(ERROR_INVALID_HANDLE);
    if (first) {
        entry->wMustMatchAttributes = attributes >> 8;
        entry->wSearchAttributes = attributes & 0xff;
        if(attributes==0x0808 && entry->hFindHandle==INVALID_HANDLE_VALUE)
            return STATUS_SUCCESS;
        if (dempLFNMatchFile(data, entry->wMustMatchAttributes,
                           entry->wSearchAttributes)) return STATUS_SUCCESS;
    }
    if(entry->wMustMatchAttributes==8 && entry->wSearchAttributes==8 &&
       entry->hFindHandle==INVALID_HANDLE_VALUE)
        return NT_STATUS_FROM_WIN32(ERROR_NO_MORE_FILES);
    status = dempLFNFindNextFile(entry->hFindHandle, data,
        entry->wMustMatchAttributes, entry->wSearchAttributes);
    /* FindFirst reports no match as file-not-found, FindNext as end-of-search. */
    if (first && status == NT_STATUS_FROM_WIN32(ERROR_NO_MORE_FILES))
        status = NT_STATUS_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    return status;
}

extern NTSTATUS dempGetFullPathName(PUNICODE_STRING,PUNICODE_STRING,BOOL);
extern NTSTATUS dempGetShortPathName(PUNICODE_STRING,PUNICODE_STRING,BOOL);
extern NTSTATUS dempGetLongPathName(PUNICODE_STRING,PUNICODE_STRING,BOOL);

DWORD __cdecl ntvdm_lfn_path(LPCWSTR source,LPWSTR destination,USHORT capacity,USHORT mode)
{
    UNICODE_STRING input,output;
    BOOL expand=!(mode&0x8000);
    if(!source || !destination || !capacity || capacity>32767 || (mode&~0x8003))
        return NT_STATUS_FROM_WIN32(ERROR_INVALID_PARAMETER);
    RtlInitUnicodeString(&input,source);
    output.Buffer=destination;output.Length=0;output.MaximumLength=(USHORT)(capacity*sizeof(WCHAR));
    switch(mode&0xff) {
    case 0:return dempGetFullPathName(&input,&output,expand);
    case 1:return dempGetShortPathName(&input,&output,expand);
    case 2:return dempGetLongPathName(&input,&output,expand);
    default:return NT_STATUS_FROM_WIN32(ERROR_INVALID_PARAMETER);
    }
}

/* Keep DOS LCDS/CDS/TDB as the only cwd owner. Convert long names before
 * entering its OEM metadata boundary, not after losing their characters. */
extern NTSTATUS dempLFNSetCurrentDirectory(PUNICODE_STRING,PUINT);
extern NTSTATUS demGetCurrentDirectoryLong(UCHAR,LPSTR,DWORD);
extern DOSWOWDATA DosWowData;
extern BOOL gfInitCDSPtr;
extern VOID demInitCDSPtr(VOID);
DWORD __cdecl ntvdm_lfn_directory(USHORT drive,LPCWSTR source,LPWSTR result,USHORT capacity)
{
    WCHAR wide[MAX_PATH];
    CHAR short_name[MAX_PATH];
    UNICODE_STRING input,output;
    OEM_STRING oem;
    NTSTATUS status;
    if(!gfInitCDSPtr)demInitCDSPtr();
    if(source) {
        RtlInitUnicodeString(&input,source);
        output.Buffer=wide;output.Length=0;output.MaximumLength=sizeof(wide);
        status=dempGetShortPathName(&input,&output,FALSE);
        if(!NT_SUCCESS(status))return status;
        return dempLFNSetCurrentDirectory(&output,NULL);
    }
    if(drive>26 || !result || !capacity || capacity>32767)
        return NT_STATUS_FROM_WIN32(ERROR_INVALID_PARAMETER);
    if(!drive)drive=(USHORT)(*(PUCHAR)DosWowData.lpCurDrv+1);
    status=demGetCurrentDirectoryLong((UCHAR)(drive-1),short_name,1 /* original CD_SHORTDIRNAME */);
    if(!NT_SUCCESS(status))return status;
    RtlInitOemString(&oem,short_name);
    input.Buffer=wide;input.Length=0;input.MaximumLength=sizeof(wide);
    status=RtlOemStringToUnicodeString(&input,&oem,FALSE);
    if(!NT_SUCCESS(status))return status;
    output.Buffer=result;output.Length=0;output.MaximumLength=(USHORT)(capacity*sizeof(WCHAR));
    return dempGetLongPathName(&input,&output,FALSE);
}

extern DWORD dempLFNCreateSubst(UINT,PUNICODE_STRING);
extern DWORD dempLFNRemoveSubst(UINT);
extern DWORD dempLFNQuerySubst(UINT,PUNICODE_STRING);
DWORD __cdecl ntvdm_lfn_subst(USHORT mode,USHORT drive,LPWSTR path,USHORT capacity)
{
    UNICODE_STRING text;
    if(!drive || drive>26)return NT_STATUS_FROM_WIN32(ERROR_INVALID_DRIVE);
    if(!gfInitCDSPtr)demInitCDSPtr();
    if(mode==1)return dempLFNRemoveSubst(drive);
    if(!path || !capacity || capacity>32767)return NT_STATUS_FROM_WIN32(ERROR_INVALID_PARAMETER);
    if(!mode) {RtlInitUnicodeString(&text,path);return dempLFNCreateSubst(drive,&text);}
    if(mode!=2)return NT_STATUS_FROM_WIN32(ERROR_INVALID_FUNCTION);
    text.Buffer=path;text.Length=0;text.MaximumLength=(USHORT)(capacity*sizeof(WCHAR));
    return dempLFNQuerySubst(drive,&text);
}

extern NTSTATUS demLFNGenerateShortFileName(LPSTR,LPSTR,USHORT,USHORT);
DWORD __cdecl ntvdm_lfn_short_name(LPWSTR output,LPCWSTR input,USHORT format)
{
    UNICODE_STRING saved=*GET_STATIC_UNICODE_STRING_PTR();
    DWORD status=NT_STATUS_FROM_WIN32(ERROR_INVALID_FUNCTION);
    /* The original Unicode entry temporarily repoints the TEB scratch string. */
    __try {status=demLFNGenerateShortFileName((LPSTR)output,(LPSTR)input,format,0x22);}
    __finally {*GET_STATIC_UNICODE_STRING_PTR()=saved;}
    return status;
}
