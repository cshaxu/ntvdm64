/* The native classifier has no XP relative-name output. Check the real
 * launcher's OEM paths at the call boundary, with guard bytes on its reply. */
#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include <stdio.h>
#include <string.h>
static const WCHAR *name;
static unsigned failures,calls;
launcher_context *launcher_current(void) { ++failures; return NULL; }
LONG NTAPI NtvdmBaseClientCallServer(PCSR_API_MSG msg,void *capture,ULONG api,ULONG bytes)
{
    const BASE_CHECKVDM_MSG *q=&((BASE_API_MSG *)msg)->u.CheckVDM;
    WCHAR alias[MAX_PATH];
    char expected[MAX_PATH];
    DWORD n=GetShortPathNameW(name,alias,MAX_PATH);
    int length=WideCharToMultiByte(CP_OEMCP,0,n && n<MAX_PATH?alias:name,-1,expected,MAX_PATH,NULL,NULL);
    if(!length || capture || api!=CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepCheckVDM) ||
        bytes!=sizeof(*q) || q->AppLen!=length || memcmp(q->AppName,expected,length))++failures;
    ++calls;
    return STATUS_SUCCESS;
}
int main(void)
{
    const WCHAR *names[]={L"C:\\Windows\\not-required.exe",L"relative.exe",NULL};
    char envbytes[2]={0};
    ANSI_STRING env={2,2,envbytes};
    STARTUPINFOW startup={0};
    for(unsigned i=0;i<_countof(names);i++){
        struct { ULONG before; BASE_API_MSG reply; ULONG after; } guard={0};
        ULONG task=0;
        guard.before=guard.after=0xa5a5a5a5;
        name=names[i];
        BOOL ok=BaseCheckVDM(BINARY_TYPE_DOS,name,L"demo",NULL,&env,&guard.reply,&task,CREATE_NEW_CONSOLE,&startup);
        if(!!ok!=!!name || (!name && GetLastError()!=ERROR_INVALID_PARAMETER) ||
            guard.before!=0xa5a5a5a5 || guard.after!=0xa5a5a5a5)++failures;
    }
    if(calls!=2)++failures;
    printf("CLASSIFIER_PATH failures=%u cases=3\n",failures);
    return failures?1:0;
}
