/* The native classifier has no XP relative-name output. Check the real
 * launcher's OEM paths at the call boundary, with guard bytes on its reply. */
#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/base/base_client_interface.h"
#include "compat/base/base_transport_interface.h"
#include <stdio.h>
#include <string.h>
static const WCHAR *compat_base_test_name;
static unsigned compat_base_test_failures,compat_base_test_calls;
static LONG compat_base_test_check(BASE_CHECKVDM_MSG *q)
{
    WCHAR alias[MAX_PATH];
    char expected[MAX_PATH];
    DWORD n=GetShortPathNameW(compat_base_test_name,alias,MAX_PATH);
    int length=WideCharToMultiByte(CP_OEMCP,0,n && n<MAX_PATH?alias:compat_base_test_name,-1,expected,MAX_PATH,NULL,NULL);
    if(!length || q->ConsoleHandle || q->AppLen!=length || memcmp(q->AppName,expected,length))++compat_base_test_failures;
    ++compat_base_test_calls;
    return STATUS_SUCCESS;
}
LONG compat_base_client(const compat_base_transport **t)
{
    static const compat_base_transport transport={.check=compat_base_test_check};
    *t=&transport;return STATUS_SUCCESS;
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
        compat_base_test_name=names[i];
        BOOL ok=BaseCheckVDM(BINARY_TYPE_DOS,compat_base_test_name,L"demo",NULL,&env,&guard.reply,&task,CREATE_NEW_CONSOLE,TRUE,&startup);
        if(!!ok!=!!compat_base_test_name || (!compat_base_test_name && GetLastError()!=ERROR_INVALID_PARAMETER) ||
            guard.before!=0xa5a5a5a5 || guard.after!=0xa5a5a5a5)++compat_base_test_failures;
    }
    if(compat_base_test_calls!=2)++compat_base_test_failures;
    printf("CLASSIFIER_PATH failures=%u cases=3\n",compat_base_test_failures);
    return compat_base_test_failures?1:0;
}
