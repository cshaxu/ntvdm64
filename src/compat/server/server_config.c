#include "../xp-abi/basesrv.h"
#include "../base/base_config_interface.h"
#include <string.h>
static BOOL compat_server_valid_name(PCSTR s){return s && s[0] && !strpbrk(s,"\n\r\"");}
BOOL BaseGetVdmConfigInfo(PCSTR program,PCSTR kernel,ULONG id,ULONG kind,PUNICODE_STRING result,PULONG memory)
{
    BOOL separate=kind==BINARY_TYPE_SEPWOW,me=separate && id && *memory==1;
    ZeroMemory(result,sizeof *result);*memory=0;
    char line[MAX_VDM_CFG_LINE],full[MAX_PATH],shortName[MAX_PATH];
    if(!compat_server_valid_name(program))goto invalid;
    int used=id?snprintf(line,sizeof line,"\"%s\" -f -i%lx",program,id):snprintf(line,sizeof line,"\"%s\" -f",program);
    if(used<0 || used>=sizeof line)goto invalid;
    if(kind!=BINARY_TYPE_DOS){
        if((!separate && kind!=BINARY_TYPE_WIN16) || !compat_server_valid_name(kernel))goto invalid;
        int chars=snprintf(full,sizeof full,"%s.exe",kernel);
        if(chars<0 || chars>=sizeof full)goto invalid;
        if(me && chars>=11)memcpy(full+chars-11,"mekr386",7);
        DWORD n=GetShortPathNameA(full,shortName,MAX_PATH);
        int tail=snprintf(line+used,sizeof line-used," -w%s -a %s",me?"sm":separate?"s":"",n && n<MAX_PATH?shortName:full);
        if(tail<0 || used+tail>=sizeof line)goto invalid;
    }
    ANSI_STRING text;
    RtlInitString(&text,line);
    NTSTATUS status=RtlAnsiStringToUnicodeString(result,&text,TRUE);
    if(!NT_SUCCESS(status)){SetLastError(RtlNtStatusToDosError(status));return FALSE;}
    *memory=0x2000000;return TRUE;
invalid:
    SetLastError(ERROR_BAD_PATHNAME);return FALSE;
}
