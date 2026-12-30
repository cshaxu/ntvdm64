#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ntvdm-exe/command/command_launch.h"
#include "compat/include/guest_location.h"
#include "compat/include/guest_fs.h"
#include "compat/command/mvdm_command_launch_interface.h"
#include "compat/vm/mvdm_vm_capture_interface.h"
#include "compat/vm/mvdm_vm_text_interface.h"
#include "ntvdm-exe/session/session.h"
#include "../../support/session_guest_memory_fixture.h"

/* Capture tests must never dispatch a native child. */
DWORD compat_console_handle_kind(HANDLE stream)
{
    (void)stream;
    fputs("unexpected native stream lookup in capture test\n", stderr);
    exit(90);
}
DWORD compat_command_launch_prepare(unsigned int service, const char *command,
    const char *environment, size_t bytes, const char *directory,
    const HANDLE streams[3], compat_command_launch **out)
{
    (void)service; (void)command; (void)environment; (void)bytes;
    (void)directory; (void)streams; (void)out;
    fputs("unexpected native launch in capture test\n", stderr);
    exit(90);
}

const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    static compat_guest_memory_cpu_access provider;
    provider.copy_memory_from = mvdm_softpc_guest_memory_copy_from;
    return &provider;
}

static BYTE ntvdm_exe_test_memory[65536];
static BYTE ntvdm_exe_test_vm_memory[65536];
static unsigned ntvdm_exe_test_checks;
static int ntvdm_exe_test_fail_acquire,ntvdm_exe_test_fail_release;
static ntvdm_exe_session ntvdm_exe_test_owner;
#define NTVDM_EXE_TEST_CHECK(x) do {++ntvdm_exe_test_checks;if(!(x)){fprintf(stderr,"line %u: %s\n",__LINE__,#x);return 1;}} while(0)
ntvdm_exe_session *__cdecl session_thread_current(void){return &ntvdm_exe_test_owner;}
int ntvdm_exe_session_valid(const ntvdm_exe_session *s){return s==&ntvdm_exe_test_owner;}

static int ntvdm_exe_test_read_memory(void *context, uint32_t address, uint8_t *bytes, uint32_t count)
{
    uint8_t *source = context;
    if (address >= 0x80000000u) {
        address -= 0x80000000u;
        source = ntvdm_exe_test_vm_memory;
    }
    if (ntvdm_exe_test_fail_acquire || address > sizeof(ntvdm_exe_test_memory) || count > sizeof(ntvdm_exe_test_memory) - address)
        return 0;
    memcpy(bytes, source + address, count);
    return 1;
}

static int ntvdm_exe_test_write_memory(void *context, uint32_t address, const uint8_t *bytes, uint32_t count)
{
    uint8_t *destination = context;
    if (address >= 0x80000000u) {
        address -= 0x80000000u;
        destination = ntvdm_exe_test_vm_memory;
    }
    if (ntvdm_exe_test_fail_release || address > sizeof(ntvdm_exe_test_memory) || count > sizeof(ntvdm_exe_test_memory) - address)
        return 0;
    memcpy(destination + address, bytes, count);
    return 1;
}

static int ntvdm_exe_test_no_active_leases(void)
{
    unsigned i;
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        if (ntvdm_exe_test_owner.guest_memory_lease.leases[i].epoch) return 0;
    return 1;
}

#include "compat/include/command_native_child.h"

BOOL cmdXformEnvironment(char *source, struct _STRING *output)
{
    (void)source; (void)output;
    abort(); /* Capture must not convert the environment. */
}

/* Only the search witness is virtual. Other command fixtures explicitly
 * mounted by the caller keep their own inputs. */
static WCHAR ntvdm_exe_test_image[MAX_PATH];
static BOOL ntvdm_exe_test_present;
DWORD WINAPI ntvdm_exe_test_attributes(PCWSTR path)
{
    if(!*ntvdm_exe_test_image)return GetFileAttributesW(path);
    if(ntvdm_exe_test_present && !_wcsicmp(path,ntvdm_exe_test_image))return FILE_ATTRIBUTE_NORMAL;
    SetLastError(ERROR_FILE_NOT_FOUND);
    return INVALID_FILE_ATTRIBUTES;
}
BOOL WINAPI ntvdm_exe_test_binary_type(PCWSTR path,DWORD *type)
{
    if(!*ntvdm_exe_test_image)return GetBinaryTypeW(path,type);
    if(ntvdm_exe_test_attributes(path)==INVALID_FILE_ATTRIBUTES)return FALSE;
    *type=SCS_DOS_BINARY;
    return TRUE;
}

static int ntvdm_exe_test_check_read_only_dos_admission(void)
{
    char directory[MAX_PATH], image[MAX_PATH], tail[124], host_system[MAX_PATH];
    DWORD length;
    int formatted;
    BOOL dos;

    length = GetCurrentDirectoryA(ARRAYSIZE(directory), directory);
    NTVDM_EXE_TEST_CHECK(length && length < ARRAYSIZE(directory));
    formatted = sprintf_s(image, ARRAYSIZE(image), "%s\\R%lx.COM", directory,
        (unsigned long)GetCurrentProcessId());
    NTVDM_EXE_TEST_CHECK(formatted > 0);
    formatted = sprintf_s(tail, ARRAYSIZE(tail), " \t\"%s\" /x\r", image);
    NTVDM_EXE_TEST_CHECK(formatted > 0);

    NTVDM_EXE_TEST_CHECK(MultiByteToWideChar(CP_OEMCP, 0, image, -1, ntvdm_exe_test_image, MAX_PATH));
    ntvdm_exe_test_present = TRUE;
    memcpy(ntvdm_exe_test_memory + 100, tail, (size_t)formatted);
    SetLastError(ERROR_ALREADY_EXISTS);
    dos = compat_command_native_child_is_dos(0, 100, 25);
    length = GetLastError();
    NTVDM_EXE_TEST_CHECK(dos && length == ERROR_ALREADY_EXISTS);
    NTVDM_EXE_TEST_CHECK(!memcmp(ntvdm_exe_test_memory + 100, tail, (size_t)formatted));
    NTVDM_EXE_TEST_CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1);
    NTVDM_EXE_TEST_CHECK(compat_command_native_child_is_dos(0, 100, 25));
    NTVDM_EXE_TEST_CHECK(sprintf_s(tail, ARRAYSIZE(tail), ".\\R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1);
    NTVDM_EXE_TEST_CHECK(compat_command_native_child_is_dos(0, 100, 25));
    NTVDM_EXE_TEST_CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1);
    length = GetSystemDirectoryA(host_system, ARRAYSIZE(host_system));
    NTVDM_EXE_TEST_CHECK(length && length < ARRAYSIZE(host_system) && SetCurrentDirectoryA(host_system));
    NTVDM_EXE_TEST_CHECK(sprintf_s((char *)ntvdm_exe_test_memory + 400, MAX_PATH + 6, "PATH=%s", directory) > 0);
    ntvdm_exe_test_memory[400 + 6 + strlen(directory)] = 0;
    dos = compat_command_native_child_is_dos(0, 100, 25);
    NTVDM_EXE_TEST_CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1);
    SetLastError(ERROR_ALREADY_EXISTS);
    BOOL implicit = compat_command_native_child_is_dos(0, 100, 25);
    DWORD saved = GetLastError();

    /* Same image on host PATH alone must not affect the nested DOS decision. */
    ZeroMemory(ntvdm_exe_test_memory + 400, MAX_PATH + 6);
    WCHAR host_path[32768];
    length = GetEnvironmentVariableW(L"PATH", host_path, ARRAYSIZE(host_path));
    NTVDM_EXE_TEST_CHECK(length < ARRAYSIZE(host_path) && SetEnvironmentVariableA("PATH", directory));
    BOOL host_only = compat_command_native_child_is_dos(0, 100, 25);
    NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableW(L"PATH", length ? host_path : NULL));
    NTVDM_EXE_TEST_CHECK(SetCurrentDirectoryA(directory));
    ntvdm_exe_test_present = FALSE;
    NTVDM_EXE_TEST_CHECK(dos && implicit && saved == ERROR_ALREADY_EXISTS);
    NTVDM_EXE_TEST_CHECK(!host_only && !memcmp(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1));
    NTVDM_EXE_TEST_CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(ntvdm_exe_test_memory + 100, tail, strlen(tail) + 1);
    NTVDM_EXE_TEST_CHECK(!compat_command_native_child_is_dos(0, 100, 25)); /* Missing after removal. */

    memcpy(ntvdm_exe_test_memory + 100, "relative.COM\r", sizeof("relative.COM\r"));
    NTVDM_EXE_TEST_CHECK(!compat_command_native_child_is_dos(0, 100, 25));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_memory[112] == '\r');
    *ntvdm_exe_test_image = 0;
    return 0;
}

static DWORD ntvdm_exe_test_capture_frame(uint32_t frame, uint32_t base, uint32_t directory,
    compat_command_capture **capture)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } screen = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    uint32_t descriptor[5] = {frame, base, directory, 2000, sizeof(screen)};
    compat_vm_text *text;
    DWORD error;
    memcpy(ntvdm_exe_test_memory + 1600, descriptor, sizeof(descriptor));
    memcpy(ntvdm_exe_test_memory + 2000, &screen, sizeof(screen));
    error = compat_vm_command_snapshot(1600, sizeof(descriptor), capture, &text);
    compat_vm_text_destroy(text);
    return error;
}

static compat_guest_fs_drive_environment ntvdm_exe_test_dirs;
static compat_guest_fs_drive_environment *ntvdm_exe_test_current_dirs(void) { return &ntvdm_exe_test_dirs; }

static compat_command_child_request ntvdm_exe_test_captured(void)
{
    compat_command_child_request r={0};
    compat_command_native_child_apply(&r);
    return r;
}

int main(int argc, char **argv)
{
    compat_command_capture_input input={0};
    compat_command_capture *a=NULL,*b=NULL,*failed=NULL;
    compat_command_capture_view av,bv;
    uint32_t frame[18]={0};
    char comspec[MAX_PATH];
    DWORD comspec_length;
    ULONG handles[3]={10,20,30};
    const char *ordinary_command,*ordinary_environment;
    NTVDM_EXE_TEST_CHECK(!compat_command_install(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_command_initialize() && ntvdm_exe_command_initialize());
    NTVDM_EXE_TEST_CHECK(compat_command_current_services()->transform_environment == cmdXformEnvironment);
    NTVDM_EXE_TEST_CHECK(compat_command_current_services()->acquire_vm == mvdm_guest_location_acquire_vm);
    NTVDM_EXE_TEST_CHECK(compat_command_current_services()->release_location == mvdm_guest_location_release);
    {
        const compat_command_services *bound = compat_command_current_services();
        compat_command_services replacement = *bound;
        NTVDM_EXE_TEST_CHECK(!compat_command_install(&replacement) && GetLastError() == ERROR_ALREADY_INITIALIZED);
        NTVDM_EXE_TEST_CHECK(compat_command_current_services() == bound);
    }
    ntvdm_exe_test_owner.host_context.state=NTVDM_EXE_SESSION_STATE_ACTIVE;ntvdm_exe_test_owner.host_context.epoch=1;
    ntvdm_exe_test_owner.host_context.guest_memory = &ntvdm_exe_test_owner.guest_memory_lease;
    NTVDM_EXE_TEST_CHECK(fixture_lease_memory_begin(&ntvdm_exe_test_owner.guest_memory_lease, ntvdm_exe_test_memory, ntvdm_exe_test_read_memory, ntvdm_exe_test_write_memory));
    NTVDM_EXE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&ntvdm_exe_test_owner.host_context));
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_check_read_only_dos_admission());
    memcpy(ntvdm_exe_test_memory+100,"ordinary\r",9);memcpy(ntvdm_exe_test_memory+400,"A=ordinary\0",12);
    memcpy(ntvdm_exe_test_memory+800,handles,sizeof(handles));
    compat_guest_fs_drive_provider(ntvdm_exe_test_current_dirs);
    ntvdm_exe_test_dirs.value[14]="O:\\VA";
    ntvdm_exe_test_dirs.value[2]="C:\\OTHER";
    NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,14));
    ntvdm_exe_test_dirs.value[14]="O:\\VB";
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().directory &&
        !strcmp(ntvdm_exe_test_captured().directory,"O:\\VA"));
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !ntvdm_exe_test_captured().service_tail);
    {
        const ULONG *interactive = mvdm_command_native_child_prepare_launch();
        NTVDM_EXE_TEST_CHECK(interactive && !memcmp(interactive, handles, sizeof(handles)));
    }
    mvdm_command_native_child_finish();
    NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,14));
    compat_guest_fs_drive_provider(NULL);
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().directory &&
        !strcmp(ntvdm_exe_test_captured().directory,"O:\\VB"));
    {
        const ULONG *captured_handles=mvdm_command_native_child_prepare_launch();
        NTVDM_EXE_TEST_CHECK(captured_handles != NULL);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_captured().command);
        NTVDM_EXE_TEST_CHECK(!memcmp(captured_handles,handles,sizeof(handles)));
        memset(ntvdm_exe_test_memory+800,0xcc,sizeof(handles));
        NTVDM_EXE_TEST_CHECK(!memcmp(captured_handles,handles,sizeof(handles)));
        memcpy(ntvdm_exe_test_memory+800,handles,sizeof(handles));
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().service==COMPAT_COMMAND_SERVICE_NONE && !ntvdm_exe_test_captured().service_tail);
    }
    input.command_offset=100;input.environment_offset=400;input.standard_offset=800;
    input.default_drive=2;input.service=COMPAT_COMMAND_SERVICE_EXECUTE;
    memcpy(ntvdm_exe_test_memory+100,"first\r",6);memcpy(ntvdm_exe_test_memory+400,"A=first\0",9);
    NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&input,&a));NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_memory[105]);NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_no_active_leases());
    input.host_command="second";input.default_drive=3;input.service=COMPAT_COMMAND_SERVICE_INTERACTIVE;
    memcpy(ntvdm_exe_test_memory+400,"A=other\0",9);handles[1]=99;memcpy(ntvdm_exe_test_memory+800,handles,sizeof(handles));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&input,&b));NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_no_active_leases());
    memset(ntvdm_exe_test_memory,0xcc,sizeof(ntvdm_exe_test_memory));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(a,&av));NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(!strcmp(av.command,"first") && !strcmp(bv.command,"second"));
    NTVDM_EXE_TEST_CHECK(!strcmp(av.environment,"A=first") && !strcmp(bv.environment,"A=other"));
    NTVDM_EXE_TEST_CHECK(av.environment_bytes==9 && bv.environment_bytes==9);
    NTVDM_EXE_TEST_CHECK(av.standard_handles[1]==20 && bv.standard_handles[1]==99);
    NTVDM_EXE_TEST_CHECK(av.default_drive==2 && bv.default_drive==3);
    NTVDM_EXE_TEST_CHECK(av.service==COMPAT_COMMAND_SERVICE_EXECUTE && bv.service==COMPAT_COMMAND_SERVICE_INTERACTIVE);
    ordinary_command=mvdm_command_native_child_command();
    ordinary_environment=mvdm_command_native_child_environment();
    NTVDM_EXE_TEST_CHECK(ordinary_command && ordinary_environment);
    NTVDM_EXE_TEST_CHECK(!strcmp(ordinary_command,"ordinary") && !strcmp(ordinary_environment,"A=ordinary"));
    compat_command_capture_destroy(b);
    NTVDM_EXE_TEST_CHECK(!strcmp(av.command,"first"));
    input.host_command=NULL;input.vm_linear_base=0x80000000u;
    memcpy(ntvdm_exe_test_vm_memory+100,"alias\r",6);memcpy(ntvdm_exe_test_vm_memory+400,"VM=alias\0",10);
    memcpy(ntvdm_exe_test_vm_memory+800,handles,sizeof(handles));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&input,&b));NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_no_active_leases());
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_vm_memory[105] && ntvdm_exe_test_memory[105]==0xcc);
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(!strcmp(bv.command,"alias") && !strcmp(bv.environment,"VM=alias"));
    NTVDM_EXE_TEST_CHECK(bv.standard_handles[1]==99);
    compat_command_capture_destroy(b);
    input.vm_linear_base=UINT32_MAX-50;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    input.vm_linear_base=0;
    input.host_command=NULL;input.command_offset=65535;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    input.command_offset=100;memcpy(ntvdm_exe_test_memory+100,"x\r",2);
    input.environment_offset=65535;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_memory[101]='\r';
    input.environment_offset=400;memcpy(ntvdm_exe_test_memory+400,"\0",2);
    input.standard_offset=65530;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    input.standard_offset=800;ntvdm_exe_test_fail_acquire=1;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_fail_acquire=0;ntvdm_exe_test_fail_release=1;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_fail_release=0;input.default_drive=26;
    NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&input,&failed));NTVDM_EXE_TEST_CHECK(!failed);
    /* Actual VMM layout and original 54:08 AH / 54:0A routing. Deliberately
     * keep CS and DS distinct: command input belongs to DS:SI, not code. */
    frame[1]=100;frame[2]=800;frame[7]=2;frame[10]=32;frame[9]=1;ntvdm_exe_test_memory[512]=9;
    memset(ntvdm_exe_test_memory+1400,0,64);memcpy(ntvdm_exe_test_memory+1400,"VM\\A",5);
    memcpy(ntvdm_exe_test_vm_memory+100,"vmcmd\r",6);memcpy(ntvdm_exe_test_vm_memory+400,"VM=frame\0",10);
    memcpy(ntvdm_exe_test_vm_memory+800,handles,sizeof(handles));frame[14]=25;
    memcpy(ntvdm_exe_test_memory+1200,frame,sizeof(frame));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(!strcmp(bv.command,"vmcmd") && !strcmp(bv.environment,"VM=frame"));
    NTVDM_EXE_TEST_CHECK(bv.service==COMPAT_COMMAND_SERVICE_NONE && bv.default_drive==2);
    NTVDM_EXE_TEST_CHECK(!strcmp(bv.directory,"C:\\VM\\A"));
    compat_command_capture_destroy(b);
    /* The saved-VM caller must preserve syntax failure, not relabel it as
     * an invalid address. The live caller observes the same capture error. */
    memset(ntvdm_exe_test_vm_memory + 100, 'x', 128);
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_FORMAT);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    memcpy(ntvdm_exe_test_vm_memory + 100, "vmcmd\r", 6);
    frame[7]=0x102;memcpy(ntvdm_exe_test_memory+1200,frame,sizeof(frame));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(bv.service==COMPAT_COMMAND_SERVICE_EXECUTE && !strcmp(bv.command,"vmcmd"));
    compat_command_capture_destroy(b);
    comspec_length=GetEnvironmentVariableA("COMSPEC",comspec,sizeof(comspec));
    NTVDM_EXE_TEST_CHECK(comspec_length && comspec_length<sizeof(comspec));
    {
        char shell[MAX_PATH+1];
        memset(shell,'x',MAX_PATH);
        shell[MAX_PATH-1]=0;
        ntvdm_exe_test_vm_memory[512]=10;
        NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",shell));
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
        NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv)&&!strcmp(bv.command,shell));
        compat_command_capture_destroy(b);
        shell[MAX_PATH-1]='x';shell[MAX_PATH]=0;
        NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",shell));
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
        NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
        NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    }
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 10;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(bv.service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !strcmp(bv.command,comspec));
    compat_command_capture_destroy(b);
    NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",NULL));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 10;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",NULL));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    frame[7]=2;memcpy(ntvdm_exe_test_memory+1200,frame,sizeof(frame));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
    compat_command_capture_destroy(b);
    NTVDM_EXE_TEST_CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 9;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_INVALID_FUNCTION);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(65530,0x80000000u,1400,&failed)==ERROR_INVALID_ADDRESS);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,65530,&failed)==ERROR_INVALID_ADDRESS);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    memset(ntvdm_exe_test_memory+1400,'X',64);
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_PATHNAME);
    NTVDM_EXE_TEST_CHECK(!failed && ntvdm_exe_test_no_active_leases());
    ntvdm_exe_test_memory[1400]=0;
    ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    ntvdm_exe_test_vm_memory[512] = 8;
    NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_capture_frame(1200,0x80000000u,1400,&b));
    NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b,&bv));
    NTVDM_EXE_TEST_CHECK(!strcmp(bv.directory,"C:\\"));
    ntvdm_exe_test_memory[1400]='X';
    NTVDM_EXE_TEST_CHECK(!strcmp(bv.directory,"C:\\"));
    compat_command_capture_destroy(b);

    {
        struct { compat_vm_text_header h; BYTE cells[4]; } screen = {
            {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
        uint32_t descriptor[5] = {1200, 0x80000000u, 1400, 2000, sizeof(screen)};
        compat_vm_text *text = NULL;
        compat_console_io_request read = {0}; compat_console_io_reply reply = {0};
        compat_console_io_cell cell;
        unsigned scenario;
        ntvdm_exe_test_memory[1400] = 0;
        memcpy(ntvdm_exe_test_memory + 1600, descriptor, sizeof(descriptor));
        memcpy(ntvdm_exe_test_memory + 2000, &screen, sizeof(screen));
        /* IP zero wraps to FFFF in the VM's instruction mapping. */
        frame[9]=frame[10]=0;
        memcpy(ntvdm_exe_test_memory+1200,frame,sizeof(frame));
        ntvdm_exe_test_vm_memory[65535] = 9;
        NTVDM_EXE_TEST_CHECK(compat_vm_command_snapshot(1600,20,&b,&text)==ERROR_INVALID_FUNCTION);
        NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
        ntvdm_exe_test_vm_memory[65535] = 8;
        ntvdm_exe_test_vm_memory[105] = '\r';
        /* Snapshot must borrow the active inner context, never an F session. */
        NTVDM_EXE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&ntvdm_exe_test_owner.host_context));
        NTVDM_EXE_TEST_CHECK(compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text) == ERROR_INVALID_ADDRESS);
        NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
        NTVDM_EXE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&ntvdm_exe_test_owner.host_context));
        ntvdm_exe_test_fail_acquire = 1;
        NTVDM_EXE_TEST_CHECK(compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text) == ERROR_INVALID_ADDRESS);
        NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
        ntvdm_exe_test_fail_acquire = 0;
        NTVDM_EXE_TEST_CHECK(!compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text));
        NTVDM_EXE_TEST_CHECK(b && text && ntvdm_exe_test_no_active_leases());
        memset(ntvdm_exe_test_memory + 2000, 0xff, sizeof(screen));
        read.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
        read.state.width = read.state.height = 1; reply.data = (BYTE *)&cell;
        NTVDM_EXE_TEST_CHECK(!compat_vm_text_dispatch(text, &read, &reply));
        NTVDM_EXE_TEST_CHECK(cell.character == 'A' && cell.attribute == 7);
        compat_command_capture_destroy(b); compat_vm_text_destroy(text);
        for (scenario = 0; scenario < 6; ++scenario) {
            DWORD error;
            memcpy(ntvdm_exe_test_memory + 2000, &screen, sizeof(screen));
            descriptor[0] = 1200; descriptor[2] = 1400;
            descriptor[3] = 2000; descriptor[4] = sizeof(screen);
            if (scenario == 0) descriptor[4] = 1;
            if (scenario == 1) descriptor[4]++;
            if (scenario == 2) descriptor[3] = 65530;
            if (scenario == 3) descriptor[0] = 65530;
            if (scenario == 4) descriptor[2] = 65530;
            memcpy(ntvdm_exe_test_memory + 1600, descriptor, sizeof(descriptor));
            ntvdm_exe_test_vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
            error = compat_vm_command_snapshot(1600,
                scenario == 5 ? 19 : sizeof(descriptor), &b, &text);
            NTVDM_EXE_TEST_CHECK(error == (DWORD)(scenario >= 2 && scenario <= 4 ?
                ERROR_INVALID_ADDRESS : ERROR_INVALID_DATA));
            NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
        }
        ntvdm_exe_test_vm_memory[65535] = 9;
        NTVDM_EXE_TEST_CHECK(compat_vm_command_snapshot(1600, 20, &b, &text) == ERROR_INVALID_FUNCTION);
        NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
        NTVDM_EXE_TEST_CHECK(compat_vm_command_snapshot(65530, 20, &b, &text) == ERROR_INVALID_ADDRESS);
        NTVDM_EXE_TEST_CHECK(!b && !text && ntvdm_exe_test_no_active_leases());
    }
    compat_command_capture_destroy(a);mvdm_command_native_child_finish();
    NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_prepare_launch() && GetLastError()==ERROR_INVALID_STATE);

    {
        static const unsigned endings[] = {0, 123, 124, 126};
        static const unsigned lengths[] = {134, MAX_PATH - 1, MAX_PATH};
        unsigned i, length;
        char command[MAX_PATH + 1];
        compat_command_capture_input boundary = {0};
        boundary.command_offset = 100;
        boundary.environment_offset = 400;
        boundary.standard_offset = 800;
        memset(ntvdm_exe_test_memory + 400, 0, 2);
        memcpy(ntvdm_exe_test_memory + 800, handles, sizeof(handles));
        for (i = 0; i < sizeof(endings)/sizeof(endings[0]); ++i) {
            memset(ntvdm_exe_test_memory + 100, 'x', 128);
            ntvdm_exe_test_memory[100 + endings[i]] = '\r';
            if (endings[i] < 124) {
                NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&boundary, &b));
                NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_memory[100 + endings[i]] && ntvdm_exe_test_no_active_leases());
                compat_command_capture_destroy(b);
            } else {
                NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&boundary, &failed));
                NTVDM_EXE_TEST_CHECK(GetLastError() == ERROR_BAD_FORMAT && !failed && ntvdm_exe_test_no_active_leases());
                NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_memory[100 + endings[i]] == '\r');
            }
        }
        memset(ntvdm_exe_test_memory + 100, 0, 128);
        NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&boundary, &failed));
        NTVDM_EXE_TEST_CHECK(GetLastError() == ERROR_BAD_FORMAT && !failed && ntvdm_exe_test_no_active_leases());
        ntvdm_exe_test_memory[110] = '\r'; /* Original scans past embedded NUL to find CR. */
        NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&boundary, &b));
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_memory[110] && ntvdm_exe_test_no_active_leases());
        compat_command_capture_destroy(b);
        ntvdm_exe_test_fail_acquire = 1;
        NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&boundary, &failed));
        NTVDM_EXE_TEST_CHECK(GetLastError() == ERROR_INVALID_ADDRESS && !failed && ntvdm_exe_test_no_active_leases());
        ntvdm_exe_test_fail_acquire = 0;
        boundary.host_command = command;
        for (i = 0; i < sizeof(lengths)/sizeof(lengths[0]); ++i) {
            length = lengths[i];
            memset(command, 'x', length); command[length] = 0;
            if (length < MAX_PATH) {
                NTVDM_EXE_TEST_CHECK(compat_command_capture_create(&boundary, &b));
                NTVDM_EXE_TEST_CHECK(compat_command_capture_read(b, &bv) && strlen(bv.command) == length);
                compat_command_capture_destroy(b);
                NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_host_command(command,0,400,0,800,2));
                mvdm_command_native_child_finish();
                memset(ntvdm_exe_test_memory+100,'x',123);ntvdm_exe_test_memory[223]='\r';
                NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
                const char *before=mvdm_command_native_child_command();
                NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_execute(command));
                NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().service==COMPAT_COMMAND_SERVICE_EXECUTE && strlen(ntvdm_exe_test_captured().service_tail)==123);
                NTVDM_EXE_TEST_CHECK(before==mvdm_command_native_child_command() && !strcmp(before,command));
                NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_execute("again") && GetLastError()==ERROR_BAD_FORMAT);
                NTVDM_EXE_TEST_CHECK(strlen(ntvdm_exe_test_captured().service_tail)==123);
                NTVDM_EXE_TEST_CHECK(strlen(mvdm_command_native_child_command()) == length);
                mvdm_command_native_child_finish();
            } else {
                NTVDM_EXE_TEST_CHECK(!compat_command_capture_create(&boundary, &failed) && !failed);
                NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_capture_host_command(command,0,400,0,800,2));
                NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,2));
                NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_execute(command));
                NTVDM_EXE_TEST_CHECK(!strcmp(mvdm_command_native_child_command(), "seed"));
                mvdm_command_native_child_finish();
            }
        }
    }

    if (argc == 2) {
        WCHAR ini[MAX_PATH];
        compat_guest_fs_drives *context = NULL;
        char saved[32768],saved_command[32768];
        DWORD attributes;
        NTVDM_EXE_TEST_CHECK(MultiByteToWideChar(CP_ACP, 0, argv[1], -1, ini, MAX_PATH));
        NTVDM_EXE_TEST_CHECK(!compat_guest_fs_drives_open(ini, &context));
        compat_guest_fs_bind(context);
        NTVDM_EXE_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\WORK"));
        NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,2));
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !ntvdm_exe_test_captured().service_tail);
        NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_prepare_launch() && !ntvdm_exe_test_captured().command);
        mvdm_command_native_child_finish();
        strcpy_s((char *)ntvdm_exe_test_memory+100,124,"C:\\MISSING.EXE\r");
        NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
        NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_prepare_launch() && GetLastError()==ERROR_FILE_NOT_FOUND);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_captured().command);
        mvdm_command_native_child_finish();
        strcpy_s((char *)ntvdm_exe_test_memory+100,124,"C:\\APP.EXE /literal\r");
        NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
        NTVDM_EXE_TEST_CHECK(mvdm_command_native_child_prepare_launch());
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().command);
        NTVDM_EXE_TEST_CHECK(strstr(ntvdm_exe_test_captured().command, "\" /literal"));
        strcpy_s(saved_command,sizeof(saved_command),ntvdm_exe_test_captured().command);
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().directory);
        attributes = GetFileAttributesA(ntvdm_exe_test_captured().directory);
        NTVDM_EXE_TEST_CHECK(attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY));
        strcpy_s(saved, sizeof(saved), ntvdm_exe_test_captured().directory);
        NTVDM_EXE_TEST_CHECK(compat_guest_fs_set_current_directory_w(L"C:\\"));
        compat_guest_fs_bind(NULL);
        compat_guest_fs_drives_close(context);
        NTVDM_EXE_TEST_CHECK(!strcmp(saved, ntvdm_exe_test_captured().directory));
        NTVDM_EXE_TEST_CHECK(ntvdm_exe_test_captured().guest_directory &&
              !strcmp("C:\\WORK",ntvdm_exe_test_captured().guest_directory));
        NTVDM_EXE_TEST_CHECK(!strcmp(saved_command,ntvdm_exe_test_captured().command));
        mvdm_command_native_child_finish();
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_captured().directory);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_captured().guest_directory);
        NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_captured().command);
    }
    NTVDM_EXE_TEST_CHECK(!mvdm_command_native_child_command());
    compat_guest_memory_lease_end(&ntvdm_exe_test_owner.guest_memory_lease);
    NTVDM_EXE_TEST_CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&ntvdm_exe_test_owner.host_context));
    compat_worker_host_context_dispose(&ntvdm_exe_test_owner.host_context);NTVDM_EXE_TEST_CHECK(!ntvdm_exe_test_owner.host_context.mvdm_command_native_child);
    printf("PASS %u independent command capture assertions\n",ntvdm_exe_test_checks);return 0;
}
