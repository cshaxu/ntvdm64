#include "compat/command/mvdm_command_native_child_interface.h"
#include "compat/include/host_context.h"
#include <string.h>
#undef NDEBUG
#include <assert.h>

static compat_host_context compat_command_test_host;
static BYTE compat_command_test_streams[6];
static unsigned compat_command_test_applied, compat_command_test_starts;

static HANDLE compat_command_test_std(DWORD id)
{
    assert(STD_INPUT_HANDLE - id < 3);
    return &compat_command_test_streams[STD_INPUT_HANDLE - id];
}
#define GetStdHandle compat_command_test_std
#include "compat/command/command.c"

compat_host_context *compat_host_context_current(void) { return &compat_command_test_host; }
DWORD compat_console_handle_kind(HANDLE handle)
{
    for (DWORD i=0;i<6;++i) if(handle==&compat_command_test_streams[i])return i+1;
    return 0;
}
LPSTARTUPINFOA __cdecl compat_command_child_startup(LPSTARTUPINFOA source,LPSTARTUPINFOA adjusted)
{
    if(!source)return NULL;
    *adjusted=*source;
    adjusted->dwFlags=STARTF_USESTDHANDLES;
    return adjusted;
}
void compat_command_native_child_apply(compat_command_child_request *child)
{
    assert(child->command && !strcmp(child->command,"edit"));
    ++compat_command_test_applied;
}

static void compat_command_test_start(void *owner,compat_command_child_request *child)
{
    assert(owner==&compat_command_test_host && child->host==owner);
    assert(!child->created && !child->error);
    DWORD first=child->startup ? 3 : 0;
    for(DWORD i=0;i<3;++i){
        assert(child->streams[i]==&compat_command_test_streams[first+i]);
        assert(child->stream_kinds[i]==first+i+1);
    }
    ++compat_command_test_starts;
    if(child->application)child->created=TRUE;
    else if(child->command && *child->command)child->error=ERROR_ACCESS_DENIED;
}

static BOOL compat_command_test_transform(char *text,struct _STRING *out)
{ (void)text; (void)out; return FALSE; }
static int compat_command_test_acquire(const mvdm_guest_location *location,uint32_t a,uint32_t b,
    uint32_t c,mvdm_guest_location_lease *lease)
{ (void)location; (void)a; (void)b; (void)c; (void)lease; return 0; }
static int compat_command_test_release(mvdm_guest_location_lease *lease,int value)
{ (void)lease; return value; }

static void compat_command_test_install(void)
{
    static const compat_command_services ops={
        compat_command_test_transform,compat_command_test_acquire,compat_command_test_release};
    compat_command_services other=ops;
    assert(!compat_command_install(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    other.release_location=NULL;
    assert(!compat_command_install(&other) && GetLastError()==ERROR_INVALID_PARAMETER);
    assert(!compat_command_current_services());
    assert(compat_command_install(&ops) && compat_command_install(&ops));
    other=ops;
    assert(!compat_command_install(&other) && GetLastError()==ERROR_ALREADY_INITIALIZED);
    assert(compat_command_current_services()==&ops);
}

int main(void)
{
    STARTUPINFOA si={0};
    si.hStdInput=&compat_command_test_streams[3];
    si.hStdOutput=&compat_command_test_streams[4];
    si.hStdError=&compat_command_test_streams[5];
    compat_command_test_install();
    assert(compat_command_start_child(NULL)==ERROR_INVALID_PARAMETER);
    compat_command_bind_start(compat_command_test_start,&compat_command_test_host);
    assert(compat_command_create_process_a("app","edit",NULL,NULL,FALSE,0,NULL,NULL,&si,NULL));
    assert(!si.dwFlags && !compat_command_test_applied);
    assert(!compat_command_create_process_a(NULL,"edit",NULL,NULL,FALSE,0,NULL,NULL,NULL,NULL));
    assert(GetLastError()==ERROR_ACCESS_DENIED && compat_command_test_applied==1);
    assert(!compat_command_create_process_a(NULL,"",NULL,NULL,FALSE,0,NULL,NULL,NULL,NULL));
    assert(GetLastError()==ERROR_GEN_FAILURE && compat_command_test_applied==1);
    compat_command_child_request reused={.host=&compat_command_test_host,.created=TRUE,.error=ERROR_BUSY};
    for(unsigned i=0;i<3;++i){
        reused.streams[i]=&compat_command_test_streams[i];
        reused.stream_kinds[i]=i+1;
    }
    assert(compat_command_start_child(&reused)==ERROR_GEN_FAILURE && compat_command_test_starts==4);
    compat_command_bind_start(NULL,NULL);
    assert(compat_command_start_child(&reused)==ERROR_INVALID_STATE && compat_command_test_starts==4);
    return 0;
}
