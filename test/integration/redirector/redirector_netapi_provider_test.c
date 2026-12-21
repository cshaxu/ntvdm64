#include "../../support/session_guest_memory_fixture.h"
#include <windows.h>
#include <lm.h>
#include <winternl.h>
#include "mvdm_redirector_guest_copy.h"
#include "ntvdm-exe/session/session.h"
#include "compat/include/guest_location.h"
#include "mvdm-host/inc/vrnmpipe.h"
#include "mvdm-host/vdmredir/vrputil.h"
#include <stdio.h>
#include <string.h>
#undef WideCharToMultiByte

void VrGetUserName(void);
void VrGetCDNames(void);
void VrGetComputerName(void);
void VrGetDomainName(void);
void VrGetLogonServer(void);
void VrNetGetDCName(void);
void VrNetWkstaSetInfo(void);
void VrReturnAssignMode(void);
void VrSetAssignMode(void);
static uint8_t memory[2048];
static USHORT ax, bx, cx, di;
static ULONG carry;
static unsigned freed, assertions, failures;
static NET_API_STATUS api_error;
static WKSTA_USER_INFO_0 user0;
static WKSTA_USER_INFO_1 user1;
static WKSTA_INFO_100 wksta;
USHORT __cdecl getAX(void) { return ax; }
USHORT __cdecl getBX(void) { return bx; }
USHORT __cdecl getCX(void) { return cx; }
USHORT __cdecl getES(void) { return 0; }
USHORT __cdecl getDI(void) { return di; }
void __cdecl setAX(USHORT value) { ax = value; }
void __cdecl setCF(ULONG value) { carry = value; }
BOOL WINAPI fixture_computer_name(LPSTR buffer, LPDWORD size)
{
    if (*size < sizeof("HOST")) return FALSE;
    memcpy(buffer, "HOST", sizeof("HOST"));
    *size = sizeof("HOST") - 1;
    return TRUE;
}
NET_API_STATUS WINAPI fixture_user_info(LPCWSTR server, DWORD level, LPBYTE *p)
{
    (void)server;
    if (api_error) return api_error;
    *p = level == 0 ? (LPBYTE)&user0 : (LPBYTE)&user1;
    return 0;
}
NET_API_STATUS WINAPI fixture_wksta_info(LPCWSTR server, DWORD level, LPBYTE *p)
{
    (void)server; (void)level;
    if (api_error) return api_error;
    *p = (LPBYTE)&wksta; return 0;
}
NET_API_STATUS WINAPI fixture_net_free(LPVOID p)
{
    if (p == &user0 || p == &user1 || p == &wksta) ++freed;
    else ++failures;
    return 0;
}
int WINAPI fixture_oem_conversion(UINT cp, DWORD flags, LPCWCH text, int chars,
    LPSTR bytes, int capacity, LPCCH replacement, LPBOOL replaced)
{
    return WideCharToMultiByte(cp == CP_OEMCP ? 932 : cp, flags, text, chars,
        bytes, capacity, replacement, replaced);
}
/* Use the Windows encoder for a supported DBCS ANSI locale in this fixture.
 * No process-global locale or product configuration is changed. */
LONG NTAPI fixture_ansi_conversion(PANSI_STRING destination,
    PUNICODE_STRING source, BOOLEAN allocate)
{
    int count;
    if (allocate) return (LONG)0xc000000d;
    count = WideCharToMultiByte(932, 0, source->Buffer,
        source->Length / sizeof(WCHAR), destination->Buffer,
        destination->MaximumLength - 1, NULL, NULL);
    if (!count && source->Length) return (LONG)0xc0000023;
    destination->Length = (USHORT)count;
    destination->Buffer[count] = 0;
    return 0;
}
static int read_memory(void *context, uint32_t address, uint8_t *bytes, uint32_t n)
{
    (void)context;
    if (address > sizeof(memory) || n > sizeof(memory) - address) return 0;
    memcpy(bytes, memory + address, n); return 1;
}
static int write_memory(void *context, uint32_t address, uint8_t const *bytes,
    uint32_t n)
{
    (void)context;
    if (address > sizeof(memory) || n > sizeof(memory) - address) return 0;
    memcpy(memory + address, bytes, n); return 1;
}
int __cdecl mvdm_softpc_effective_address(uint16_t segment, uint32_t offset,
    uint32_t *address_out)
{
    if (address_out == NULL) return 0;
    *address_out = ((uint32_t)segment << 4) + offset;
    return 1;
}
int __cdecl mvdm_softpc_guest_memory_acquire(uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease, uint8_t **bytes)
{
    return session_guest_memory_acquire(session_thread_current(), address, count,
        access, lease, bytes);
}
int __cdecl mvdm_softpc_guest_memory_release(guest_memory_lease *lease, int commit)
{
    return session_guest_memory_release(session_thread_current(), lease, commit);
}
static void check(int ok, char const *name)
{
    ++assertions; if (!ok) ++failures;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}
static void init(unsigned capacity)
{
    memset(memory, 0xa5, sizeof(memory));
    bx = 1; cx = (USHORT)capacity; di = 0x40;
    ax = 0x1234; carry = 1; freed = 0; api_error = 0;
}
static void put32(unsigned address, uint32_t value)
{
    memory[address] = (uint8_t)value;
    memory[address+1] = (uint8_t)(value >> 8);
    memory[address+2] = (uint8_t)(value >> 16);
    memory[address+3] = (uint8_t)(value >> 24);
}
static int synchronous_pipe_round_trip(void)
{
    extern CRITICAL_SECTION VrNamedPipeCancelCritSec;
    HANDLE server=INVALID_HANDLE_VALUE,client=INVALID_HANDLE_VALUE;
    char host_name[96],dos_name[96],received[2];
    DWORD count=0,error=ERROR_SUCCESS,pid=GetCurrentProcessId();
    BOOL registered=FALSE,passed=FALSE;

    if(sprintf_s(host_name,sizeof(host_name),"\\\\.\\pipe\\ntvdm64-redir-%lu",pid)<0 ||
       sprintf_s(dos_name,sizeof(dos_name),"\\\\localhost\\PIPE\\ntvdm64-redir-%lu",pid)<0)
        return 0;
    /* This fixture bypasses VrInitialize's guest load path. Supply only the
     * synchronous I/O lock it normally initializes. */
    InitializeCriticalSection(&VrNamedPipeCancelCritSec);
    server=CreateNamedPipeA(host_name,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT,1,64,64,0,NULL);
    if(server==INVALID_HANDLE_VALUE)goto done;
    client=CreateFileA(host_name,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED,NULL);
    if(client==INVALID_HANDLE_VALUE ||
       (!ConnectNamedPipe(server,NULL) && GetLastError()!=ERROR_PIPE_CONNECTED))goto done;
    registered=VrAddOpenNamedPipeInfo(client,dos_name);
    if(!registered || !VrIsNamedPipeHandle(client))goto done;
    passed=VrWriteNamedPipe(client,(LPBYTE)"ok",2,&count) && count==2 &&
        ReadFile(server,received,2,&count,NULL) && count==2 && !memcmp(received,"ok",2) &&
        WriteFile(server,"go",2,&count,NULL) && count==2 &&
        VrReadNamedPipe(client,(LPBYTE)received,2,&count,&error) && count==2 &&
        error==ERROR_SUCCESS && !memcmp(received,"go",2);
done:
    if(registered)passed=VrRemoveOpenNamedPipeInfo(client) && passed && !VrIsNamedPipeHandle(client);
    if(client!=INVALID_HANDLE_VALUE)CloseHandle(client);
    if(server!=INVALID_HANDLE_VALUE)CloseHandle(server);
    DeleteCriticalSection(&VrNamedPipeCancelCritSec);
    return passed;
}

static void check_sync_redirector(void)
{
    char dos_path[]="//server/share",native_path[64]={0};
    char *input=dos_path,*output=native_path;
    check(VrpMapDosError(NERR_UseNotFound)==ERROR_PATH_NOT_FOUND,"redirector maps missing use to DOS path not found");
    SetLastError(NERR_UseNotFound);
    check(VrpMapLastError()==ERROR_PATH_NOT_FOUND,"redirector maps current host last error");
    check(VrpTranslateDosNetPath(&input,&output)==0 && !strcmp(native_path,"\\\\SERVER\\SHARE"),
        "redirector translates DOS network path");
    check(VrIsNamedPipeName("\\\\remote\\PIPE\\name") && !VrIsNamedPipeName("\\MAILSLOT\\name"),
        "redirector distinguishes pipe from mailslot");
    check(synchronous_pipe_round_trip(),"actual redirector synchronous two-way pipe and registration lifetime");
}

int main(void)
{
    session s;
    session_initialize(&s, 1);
    if (!session_activate(&s) || !fixture_session_memory_begin(&s, NULL,
        read_memory, write_memory) || !session_thread_bind(&s)) return 2;
    init(0); VrGetComputerName();
    check(ax == 0 && carry == 0 && !memcmp(memory + di, "HOST", 5) &&
        memory[di + 5] == 0xa5, "actual computer name copied and success flags set");
    init(0); di = sizeof(memory) - 1; VrGetComputerName();
    check(ax == ERROR_INVALID_ADDRESS && carry == 1 && memory[di] == 0xa5,
        "failed computer name copy preserves error and guest destination");
    user0.wkui0_username = L"\x65e5";
    init(2); VrGetUserName();
    check(ax == NERR_BufTooSmall && carry == 1 && memory[0x40] == 0xa5 &&
        freed == 1, "actual VrGetUserName DBCS bound and free-once");
    init(3); VrGetUserName();
    check(ax == 0 && carry == 0 && memory[0x40] == 0x93 &&
        memory[0x41] == 0xfa && memory[0x42] == 0 && memory[0x43] == 0xa5 &&
        freed == 1, "actual VrGetUserName DBCS exact capacity");
    user0.wkui0_username = L"user";
    init(1); VrGetUserName();
    check(ax == NERR_BufTooSmall && memory[0x40] == 0xa5 && freed == 1,
        "actual original character gate retained");
    init(0); VrGetUserName();
    check(ax == NERR_BufTooSmall && carry == 1 && memory[0x40] == 0xa5 &&
        freed == 1, "zero capacity rejects copy and frees exactly once");
    user0.wkui0_username = L"";
    init(0); VrGetUserName();
    check(ax == NERR_BufTooSmall && carry == 1 && memory[0x40] == 0xa5 &&
        freed == 1, "empty username still needs terminating byte");
    init(1); VrGetUserName();
    check(ax == 0 && carry == 0 && memory[0x40] == 0 && memory[0x41] == 0xa5 &&
        freed == 1, "empty username fits one-byte capacity");
    user0.wkui0_username = L"user";
    init(1); bx = 0; VrGetUserName();
    check(ax == 0x1234 && carry == 1 && !memcmp(memory + 0x40, "user", 5) &&
        freed == 1, "actual BX0 unchecked copy and registers retained");
    init(5); di = 2047; VrGetUserName();
    check(ax == ERROR_INVALID_ADDRESS && carry == 1 && freed == 1,
        "actual invalid destination reports failure and frees");
    init(5); api_error = ERROR_ACCESS_DENIED; VrGetUserName();
    check(ax == ERROR_ACCESS_DENIED && carry == 1 && freed == 0,
        "actual NetAPI failure does not free absent allocation");
    init(5); di = 0x100;
    wksta.wki100_computername = L"HOST"; wksta.wki100_langroup = L"DOMAIN";
    user1.wkui1_logon_domain = L"LOGON";
    put32(0x100, 0x200); put32(0x104, 0x220); put32(0x108, 0x240);
    VrGetCDNames();
    check(!strcmp((char *)memory + 0x200, "HOST") &&
        !strcmp((char *)memory + 0x220, "DOMAIN") &&
        !strcmp((char *)memory + 0x240, "LOGON") && ax == 0x1234 &&
        carry == 1 && freed == 2, "actual CDNames copies and unchanged status ABI");
    init(5); di = 0x100;
    put32(0x100, 2047); put32(0x104, 0); put32(0x108, 0);
    VrGetCDNames();
    check(ax == 0x1234 && carry == 1 && freed == 2,
        "actual CDNames lease failure still frees, no invented error ABI");
    init(5); di = 0x100;
    wksta.wki100_computername = L"HOST";
    wksta.wki100_langroup = L"DOMAIN";
    user1.wkui1_logon_domain = L"LOGON";
    put32(0x100, 0x200); put32(0x104, 0); put32(0x108, 0x220);
    VrGetCDNames();
    check(!strcmp((char *)memory + 0x200, "HOST") &&
        !strcmp((char *)memory + 0x220, "LOGON") && freed == 2,
        "actual CD null far target skipped");
    init(5); di = 0x100;
    wksta.wki100_computername = L"ABC"; wksta.wki100_langroup = L"XY";
    put32(0x100, 0x300); put32(0x104, 0x301); put32(0x108, 0);
    VrGetCDNames();
    check(!memcmp(memory + 0x300, "AXY", 4) && freed == 2,
        "actual CD overlapping strings use original order");
    init(5); di = 0x100;
    wksta.wki100_computername = L""; wksta.wki100_langroup = L"DOM";
    put32(0x100, 0x104); put32(0x104, 0x420); put32(0x108, 0);
    VrGetCDNames();
    check(!strcmp((char *)memory + 0x400, "DOM") && freed == 2,
        "actual CD destination alias preserves sequential far-field read");
    init(5); di = 0x100;
    wksta.wki100_computername = L"\x65e5";
    put32(0x100, 0x200); put32(0x104, 0); put32(0x108, 0);
    VrGetCDNames();
    check(memory[0x200] == 0x93 && memory[0x201] == 0xfa &&
        memory[0x202] == 0 && memory[0x203] == 0xa5 && freed == 2,
        "actual CD DBCS output includes terminating byte");
    {
        void (*unsupported[])(void) = {VrGetDomainName, VrGetLogonServer,
            VrNetGetDCName, VrNetWkstaSetInfo};
        unsigned i;
        for (i = 0; i < sizeof(unsupported)/sizeof(unsupported[0]); ++i) {
            ax = 0; carry = 0;
            unsupported[i]();
            check(ax == ERROR_NOT_SUPPORTED && carry == 1,
                "original local unsupported API status");
        }
        ax = 0x2468; carry = 1;
        VrReturnAssignMode();
        check(ax == 0x2468 && carry == 1, "original return assign mode preserves registers");
        VrSetAssignMode();
        check(ax == 0x2468 && carry == 1, "original set assign mode preserves registers");
    }
    session_guest_memory_end(&s);
    check_sync_redirector();
    check(session_thread_unbind(&s) && session_dispose_with_reason(&s,NULL,NULL), "session cleanup");
    printf("assertions=%u failures=%u\n", assertions, failures);
    return failures ? 1 : 0;
}
