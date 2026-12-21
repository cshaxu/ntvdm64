#include <basesrv.h>
#include <base_config.h>
#include <string.h>
BOOL BaseGetVdmConfigInfo(PCSTR image,PCSTR kernel,ULONG task,ULONG type,PUNICODE_STRING line,PULONG reserve)
{
    char args[MAX_VDM_CFG_LINE],path[MAX_PATH],alias[MAX_PATH],id[16]="";
    const char *mode="",*exe="";
    BOOL wow=type==BINARY_TYPE_WIN16||type==BINARY_TYPE_SEPWOW;
    BOOL me=type==BINARY_TYPE_SEPWOW && task!=0 && *reserve==1;
    *reserve=0;
    *line=(UNICODE_STRING){0};
    if(!image || !*image || strpbrk(image,"\"\r\n") || (!wow && type!=BINARY_TYPE_DOS))goto bad;
    if(task)sprintf(id," -i%lx",task);
    if(wow) {
        if(!kernel || !*kernel || strpbrk(kernel,"\"\r\n") || strlen(kernel)+5>sizeof(path))goto bad;
        sprintf(path,"%s.exe",kernel);
        if(me && strlen(path)>=11)memcpy(path+strlen(path)-11,"mekr386",7);
        DWORD n=GetShortPathNameA(path,alias,sizeof(alias));
        exe=n && n<sizeof(alias)?alias:path;
        mode=me?" -wsm -a ":type==BINARY_TYPE_SEPWOW?" -ws -a ":" -w -a ";
    }
    int n=snprintf(args,sizeof(args),"\"%s\" -f%s%s%s",image,id,mode,exe);
    if(n<0 || n>=sizeof(args))goto bad;
    ANSI_STRING a={(USHORT)n,(USHORT)(n+1),args};
    NTSTATUS rc=RtlAnsiStringToUnicodeString(line,&a,TRUE);
    if(!NT_SUCCESS(rc)){SetLastError(RtlNtStatusToDosError(rc));return FALSE;}
    *reserve=32u*1024*1024;return TRUE;
bad:
    SetLastError(ERROR_BAD_PATHNAME);return FALSE;
}
