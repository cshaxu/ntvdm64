#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ntvdm-exe/command/include/command_launch.h"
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

static BYTE memory[65536];
static BYTE vm_memory[65536];
static unsigned checks;
static int fail_acquire,fail_release;
static session owner;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"line %u: %s\n",__LINE__,#x);return 1;}} while(0)
session *__cdecl session_thread_current(void){return &owner;}
int session_valid(const session *s){return s==&owner;}

static int read_memory(void *context, uint32_t address, uint8_t *bytes, uint32_t count)
{
    uint8_t *source = context;
    if (address >= 0x80000000u) {
        address -= 0x80000000u;
        source = vm_memory;
    }
    if (fail_acquire || address > sizeof(memory) || count > sizeof(memory) - address)
        return 0;
    memcpy(bytes, source + address, count);
    return 1;
}

static int write_memory(void *context, uint32_t address, const uint8_t *bytes, uint32_t count)
{
    uint8_t *destination = context;
    if (address >= 0x80000000u) {
        address -= 0x80000000u;
        destination = vm_memory;
    }
    if (fail_release || address > sizeof(memory) || count > sizeof(memory) - address)
        return 0;
    memcpy(destination + address, bytes, count);
    return 1;
}

static int no_active_leases(void)
{
    unsigned i;
    for (i = 0; i < COMPAT_GUEST_MEMORY_LEASE_MAXIMUM; ++i)
        if (owner.guest_memory_lease.leases[i].epoch) return 0;
    return 1;
}

#include "compat/include/command_native_child.h"

BOOL cmdXformEnvironment(char *source, struct _STRING *output)
{
    (void)source; (void)output;
    abort(); /* Capture must not convert the environment. */
}

static int check_read_only_dos_admission(void)
{
    static const BYTE dos_image[] = { 0xb8, 0, 0x4c, 0xcd, 0x21 };
    char directory[MAX_PATH], image[MAX_PATH], tail[124], host_system[MAX_PATH];
    DWORD length, written;
    HANDLE file;
    int formatted;
    BOOL dos;

    length = GetCurrentDirectoryA(ARRAYSIZE(directory), directory);
    CHECK(length && length < ARRAYSIZE(directory));
    formatted = sprintf_s(image, ARRAYSIZE(image), "%s\\R%lx.COM", directory,
        (unsigned long)GetCurrentProcessId());
    CHECK(formatted > 0);
    formatted = sprintf_s(tail, ARRAYSIZE(tail), " \t\"%s\" /x\r", image);
    CHECK(formatted > 0);

    file = CreateFileA(image, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file, dos_image, sizeof(dos_image), &written, NULL) &&
        written == sizeof(dos_image) && CloseHandle(file));
    memcpy(memory + 100, tail, (size_t)formatted);
    SetLastError(ERROR_ALREADY_EXISTS);
    dos = compat_command_native_child_is_dos(0, 100, 25);
    length = GetLastError();
    CHECK(dos && length == ERROR_ALREADY_EXISTS);
    CHECK(!memcmp(memory + 100, tail, (size_t)formatted));
    CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(memory + 100, tail, strlen(tail) + 1);
    CHECK(compat_command_native_child_is_dos(0, 100, 25));
    CHECK(sprintf_s(tail, ARRAYSIZE(tail), ".\\R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(memory + 100, tail, strlen(tail) + 1);
    CHECK(compat_command_native_child_is_dos(0, 100, 25));
    CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(memory + 100, tail, strlen(tail) + 1);
    length = GetSystemDirectoryA(host_system, ARRAYSIZE(host_system));
    CHECK(length && length < ARRAYSIZE(host_system) && SetCurrentDirectoryA(host_system));
    CHECK(sprintf_s((char *)memory + 400, MAX_PATH + 6, "PATH=%s", directory) > 0);
    memory[400 + 6 + strlen(directory)] = 0;
    dos = compat_command_native_child_is_dos(0, 100, 25);
    CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(memory + 100, tail, strlen(tail) + 1);
    SetLastError(ERROR_ALREADY_EXISTS);
    BOOL implicit = compat_command_native_child_is_dos(0, 100, 25);
    DWORD saved = GetLastError();

    /* Same image on host PATH alone must not affect the nested DOS decision. */
    ZeroMemory(memory + 400, MAX_PATH + 6);
    WCHAR host_path[32768];
    length = GetEnvironmentVariableW(L"PATH", host_path, ARRAYSIZE(host_path));
    CHECK(length < ARRAYSIZE(host_path) && SetEnvironmentVariableA("PATH", directory));
    BOOL host_only = compat_command_native_child_is_dos(0, 100, 25);
    CHECK(SetEnvironmentVariableW(L"PATH", length ? host_path : NULL));
    CHECK(SetCurrentDirectoryA(directory));
    CHECK(DeleteFileA(image));
    CHECK(dos && implicit && saved == ERROR_ALREADY_EXISTS);
    CHECK(!host_only && !memcmp(memory + 100, tail, strlen(tail) + 1));
    CHECK(sprintf_s(tail, ARRAYSIZE(tail), "R%lx.COM /x\r", (unsigned long)GetCurrentProcessId()) > 0);
    memcpy(memory + 100, tail, strlen(tail) + 1);
    CHECK(!compat_command_native_child_is_dos(0, 100, 25)); /* Missing after removal. */

    memcpy(memory + 100, "relative.COM\r", sizeof("relative.COM\r"));
    CHECK(!compat_command_native_child_is_dos(0, 100, 25));
    CHECK(memory[112] == '\r');
    return 0;
}

static DWORD capture_frame(uint32_t frame, uint32_t base, uint32_t directory,
    compat_command_capture **capture)
{
    struct { compat_vm_text_header h; BYTE cells[4]; } screen = {
        {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
    uint32_t descriptor[5] = {frame, base, directory, 2000, sizeof(screen)};
    compat_vm_text *text;
    DWORD error;
    memcpy(memory + 1600, descriptor, sizeof(descriptor));
    memcpy(memory + 2000, &screen, sizeof(screen));
    error = compat_vm_command_snapshot(1600, sizeof(descriptor), capture, &text);
    compat_vm_text_destroy(text);
    return error;
}

static compat_guest_fs_drive_environment dirs;
static compat_guest_fs_drive_environment *current_dirs(void) { return &dirs; }

static compat_command_child_request captured(void)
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
    CHECK(!compat_command_install(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    CHECK(ntvdm_command_initialize() && ntvdm_command_initialize());
    CHECK(compat_command_current_services()->transform_environment == cmdXformEnvironment);
    CHECK(compat_command_current_services()->acquire_vm == mvdm_guest_location_acquire_vm);
    CHECK(compat_command_current_services()->release_location == mvdm_guest_location_release);
    {
        const compat_command_services *bound = compat_command_current_services();
        compat_command_services replacement = *bound;
        CHECK(!compat_command_install(&replacement) && GetLastError() == ERROR_ALREADY_INITIALIZED);
        CHECK(compat_command_current_services() == bound);
    }
    owner.host_context.state=SESSION_STATE_ACTIVE;owner.host_context.epoch=1;
    owner.host_context.guest_memory = &owner.guest_memory_lease;
    CHECK(fixture_lease_memory_begin(&owner.guest_memory_lease, memory, read_memory, write_memory));
    CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context));
    CHECK(!check_read_only_dos_admission());
    memcpy(memory+100,"ordinary\r",9);memcpy(memory+400,"A=ordinary\0",12);
    memcpy(memory+800,handles,sizeof(handles));
    compat_guest_fs_drive_provider(current_dirs);
    dirs.value[14]="O:\\VA";
    dirs.value[2]="C:\\OTHER";
    CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,14));
    dirs.value[14]="O:\\VB";
    CHECK(captured().directory &&
        !strcmp(captured().directory,"O:\\VA"));
    CHECK(captured().service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !captured().service_tail);
    {
        const ULONG *interactive = mvdm_command_native_child_prepare_launch();
        CHECK(interactive && !memcmp(interactive, handles, sizeof(handles)));
    }
    mvdm_command_native_child_finish();
    CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,14));
    compat_guest_fs_drive_provider(NULL);
    CHECK(captured().directory &&
        !strcmp(captured().directory,"O:\\VB"));
    {
        const ULONG *captured_handles=mvdm_command_native_child_prepare_launch();
        CHECK(captured_handles != NULL);
        CHECK(!captured().command);
        CHECK(!memcmp(captured_handles,handles,sizeof(handles)));
        memset(memory+800,0xcc,sizeof(handles));
        CHECK(!memcmp(captured_handles,handles,sizeof(handles)));
        memcpy(memory+800,handles,sizeof(handles));
        CHECK(captured().service==COMPAT_COMMAND_SERVICE_NONE && !captured().service_tail);
    }
    input.command_offset=100;input.environment_offset=400;input.standard_offset=800;
    input.default_drive=2;input.service=COMPAT_COMMAND_SERVICE_EXECUTE;
    memcpy(memory+100,"first\r",6);memcpy(memory+400,"A=first\0",9);
    CHECK(compat_command_capture_create(&input,&a));CHECK(!memory[105]);CHECK(no_active_leases());
    input.host_command="second";input.default_drive=3;input.service=COMPAT_COMMAND_SERVICE_INTERACTIVE;
    memcpy(memory+400,"A=other\0",9);handles[1]=99;memcpy(memory+800,handles,sizeof(handles));
    CHECK(compat_command_capture_create(&input,&b));CHECK(no_active_leases());
    memset(memory,0xcc,sizeof(memory));
    CHECK(compat_command_capture_read(a,&av));CHECK(compat_command_capture_read(b,&bv));
    CHECK(!strcmp(av.command,"first") && !strcmp(bv.command,"second"));
    CHECK(!strcmp(av.environment,"A=first") && !strcmp(bv.environment,"A=other"));
    CHECK(av.environment_bytes==9 && bv.environment_bytes==9);
    CHECK(av.standard_handles[1]==20 && bv.standard_handles[1]==99);
    CHECK(av.default_drive==2 && bv.default_drive==3);
    CHECK(av.service==COMPAT_COMMAND_SERVICE_EXECUTE && bv.service==COMPAT_COMMAND_SERVICE_INTERACTIVE);
    ordinary_command=mvdm_command_native_child_command();
    ordinary_environment=mvdm_command_native_child_environment();
    CHECK(ordinary_command && ordinary_environment);
    CHECK(!strcmp(ordinary_command,"ordinary") && !strcmp(ordinary_environment,"A=ordinary"));
    compat_command_capture_destroy(b);
    CHECK(!strcmp(av.command,"first"));
    input.host_command=NULL;input.vm_linear_base=0x80000000u;
    memcpy(vm_memory+100,"alias\r",6);memcpy(vm_memory+400,"VM=alias\0",10);
    memcpy(vm_memory+800,handles,sizeof(handles));
    CHECK(compat_command_capture_create(&input,&b));CHECK(no_active_leases());
    CHECK(!vm_memory[105] && memory[105]==0xcc);
    CHECK(compat_command_capture_read(b,&bv));
    CHECK(!strcmp(bv.command,"alias") && !strcmp(bv.environment,"VM=alias"));
    CHECK(bv.standard_handles[1]==99);
    compat_command_capture_destroy(b);
    input.vm_linear_base=UINT32_MAX-50;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    input.vm_linear_base=0;
    input.host_command=NULL;input.command_offset=65535;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    input.command_offset=100;memcpy(memory+100,"x\r",2);
    input.environment_offset=65535;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    memory[101]='\r';
    input.environment_offset=400;memcpy(memory+400,"\0",2);
    input.standard_offset=65530;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    input.standard_offset=800;fail_acquire=1;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    fail_acquire=0;fail_release=1;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed && no_active_leases());
    fail_release=0;input.default_drive=26;
    CHECK(!compat_command_capture_create(&input,&failed));CHECK(!failed);
    /* Actual VMM layout and original 54:08 AH / 54:0A routing. Deliberately
     * keep CS and DS distinct: command input belongs to DS:SI, not code. */
    frame[1]=100;frame[2]=800;frame[7]=2;frame[10]=32;frame[9]=1;memory[512]=9;
    memset(memory+1400,0,64);memcpy(memory+1400,"VM\\A",5);
    memcpy(vm_memory+100,"vmcmd\r",6);memcpy(vm_memory+400,"VM=frame\0",10);
    memcpy(vm_memory+800,handles,sizeof(handles));frame[14]=25;
    memcpy(memory+1200,frame,sizeof(frame));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(!capture_frame(1200,0x80000000u,1400,&b));
    CHECK(compat_command_capture_read(b,&bv));
    CHECK(!strcmp(bv.command,"vmcmd") && !strcmp(bv.environment,"VM=frame"));
    CHECK(bv.service==COMPAT_COMMAND_SERVICE_NONE && bv.default_drive==2);
    CHECK(!strcmp(bv.directory,"C:\\VM\\A"));
    compat_command_capture_destroy(b);
    /* The saved-VM caller must preserve syntax failure, not relabel it as
     * an invalid address. The live caller observes the same capture error. */
    memset(vm_memory + 100, 'x', 128);
    vm_memory[512] = 8;
    CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_FORMAT);
    CHECK(!failed && no_active_leases());
    memcpy(vm_memory + 100, "vmcmd\r", 6);
    frame[7]=0x102;memcpy(memory+1200,frame,sizeof(frame));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(!capture_frame(1200,0x80000000u,1400,&b));
    CHECK(compat_command_capture_read(b,&bv));
    CHECK(bv.service==COMPAT_COMMAND_SERVICE_EXECUTE && !strcmp(bv.command,"vmcmd"));
    compat_command_capture_destroy(b);
    comspec_length=GetEnvironmentVariableA("COMSPEC",comspec,sizeof(comspec));
    CHECK(comspec_length && comspec_length<sizeof(comspec));
    {
        char shell[MAX_PATH+1];
        memset(shell,'x',MAX_PATH);
        shell[MAX_PATH-1]=0;
        vm_memory[512]=10;
        CHECK(SetEnvironmentVariableA("COMSPEC",shell));
        CHECK(!capture_frame(1200,0x80000000u,1400,&b));
        CHECK(compat_command_capture_read(b,&bv)&&!strcmp(bv.command,shell));
        compat_command_capture_destroy(b);
        shell[MAX_PATH-1]='x';shell[MAX_PATH]=0;
        CHECK(SetEnvironmentVariableA("COMSPEC",shell));
        CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
        CHECK(!failed && no_active_leases());
        CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    }
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 10;
    CHECK(!capture_frame(1200,0x80000000u,1400,&b));
    CHECK(compat_command_capture_read(b,&bv));
    CHECK(bv.service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !strcmp(bv.command,comspec));
    compat_command_capture_destroy(b);
    CHECK(SetEnvironmentVariableA("COMSPEC",NULL));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 10;
    CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
    CHECK(!failed && no_active_leases());
    CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    CHECK(SetEnvironmentVariableA("COMSPEC",NULL));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_ENVIRONMENT);
    CHECK(!failed && no_active_leases());
    frame[7]=2;memcpy(memory+1200,frame,sizeof(frame));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(!capture_frame(1200,0x80000000u,1400,&b));
    compat_command_capture_destroy(b);
    CHECK(SetEnvironmentVariableA("COMSPEC",comspec));
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 9;
    CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_INVALID_FUNCTION);
    CHECK(!failed && no_active_leases());
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(capture_frame(65530,0x80000000u,1400,&failed)==ERROR_INVALID_ADDRESS);
    CHECK(!failed && no_active_leases());
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(capture_frame(1200,0x80000000u,65530,&failed)==ERROR_INVALID_ADDRESS);
    CHECK(!failed && no_active_leases());
    memset(memory+1400,'X',64);
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(capture_frame(1200,0x80000000u,1400,&failed)==ERROR_BAD_PATHNAME);
    CHECK(!failed && no_active_leases());
    memory[1400]=0;
    vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
    vm_memory[512] = 8;
    CHECK(!capture_frame(1200,0x80000000u,1400,&b));
    CHECK(compat_command_capture_read(b,&bv));
    CHECK(!strcmp(bv.directory,"C:\\"));
    memory[1400]='X';
    CHECK(!strcmp(bv.directory,"C:\\"));
    compat_command_capture_destroy(b);

    {
        struct { compat_vm_text_header h; BYTE cells[4]; } screen = {
            {2, 1, 0, 0, 0x0607, 3, 0, 437, 16}, {'A', 7, 'B', 7}};
        uint32_t descriptor[5] = {1200, 0x80000000u, 1400, 2000, sizeof(screen)};
        compat_vm_text *text = NULL;
        compat_console_io_request read = {0}; compat_console_io_reply reply = {0};
        compat_console_io_cell cell;
        unsigned scenario;
        memory[1400] = 0;
        memcpy(memory + 1600, descriptor, sizeof(descriptor));
        memcpy(memory + 2000, &screen, sizeof(screen));
        /* IP zero wraps to FFFF in the VM's instruction mapping. */
        frame[9]=frame[10]=0;
        memcpy(memory+1200,frame,sizeof(frame));
        vm_memory[65535] = 9;
        CHECK(compat_vm_command_snapshot(1600,20,&b,&text)==ERROR_INVALID_FUNCTION);
        CHECK(!b && !text && no_active_leases());
        vm_memory[65535] = 8;
        vm_memory[105] = '\r';
        /* Snapshot must borrow the active inner context, never an F session. */
        CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context));
        CHECK(compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text) == ERROR_INVALID_ADDRESS);
        CHECK(!b && !text && no_active_leases());
        CHECK(COMPAT_WORKER_HOST_CONTEXT_BIND(&owner.host_context));
        fail_acquire = 1;
        CHECK(compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text) == ERROR_INVALID_ADDRESS);
        CHECK(!b && !text && no_active_leases());
        fail_acquire = 0;
        CHECK(!compat_vm_command_snapshot(1600, sizeof(descriptor), &b, &text));
        CHECK(b && text && no_active_leases());
        memset(memory + 2000, 0xff, sizeof(screen));
        read.operation = COMPAT_CONSOLE_IO_READ_CELLS_W;
        read.state.width = read.state.height = 1; reply.data = (BYTE *)&cell;
        CHECK(!compat_vm_text_dispatch(text, &read, &reply));
        CHECK(cell.character == 'A' && cell.attribute == 7);
        compat_command_capture_destroy(b); compat_vm_text_destroy(text);
        for (scenario = 0; scenario < 6; ++scenario) {
            DWORD error;
            memcpy(memory + 2000, &screen, sizeof(screen));
            descriptor[0] = 1200; descriptor[2] = 1400;
            descriptor[3] = 2000; descriptor[4] = sizeof(screen);
            if (scenario == 0) descriptor[4] = 1;
            if (scenario == 1) descriptor[4]++;
            if (scenario == 2) descriptor[3] = 65530;
            if (scenario == 3) descriptor[0] = 65530;
            if (scenario == 4) descriptor[2] = 65530;
            memcpy(memory + 1600, descriptor, sizeof(descriptor));
            vm_memory[105] = '\r'; /* New request: prior capture consumed the CR. */
            error = compat_vm_command_snapshot(1600,
                scenario == 5 ? 19 : sizeof(descriptor), &b, &text);
            CHECK(error == (DWORD)(scenario >= 2 && scenario <= 4 ?
                ERROR_INVALID_ADDRESS : ERROR_INVALID_DATA));
            CHECK(!b && !text && no_active_leases());
        }
        vm_memory[65535] = 9;
        CHECK(compat_vm_command_snapshot(1600, 20, &b, &text) == ERROR_INVALID_FUNCTION);
        CHECK(!b && !text && no_active_leases());
        CHECK(compat_vm_command_snapshot(65530, 20, &b, &text) == ERROR_INVALID_ADDRESS);
        CHECK(!b && !text && no_active_leases());
    }
    compat_command_capture_destroy(a);mvdm_command_native_child_finish();
    CHECK(!mvdm_command_native_child_prepare_launch() && GetLastError()==ERROR_INVALID_STATE);

    {
        static const unsigned endings[] = {0, 123, 124, 126};
        static const unsigned lengths[] = {134, MAX_PATH - 1, MAX_PATH};
        unsigned i, length;
        char command[MAX_PATH + 1];
        compat_command_capture_input boundary = {0};
        boundary.command_offset = 100;
        boundary.environment_offset = 400;
        boundary.standard_offset = 800;
        memset(memory + 400, 0, 2);
        memcpy(memory + 800, handles, sizeof(handles));
        for (i = 0; i < sizeof(endings)/sizeof(endings[0]); ++i) {
            memset(memory + 100, 'x', 128);
            memory[100 + endings[i]] = '\r';
            if (endings[i] < 124) {
                CHECK(compat_command_capture_create(&boundary, &b));
                CHECK(!memory[100 + endings[i]] && no_active_leases());
                compat_command_capture_destroy(b);
            } else {
                CHECK(!compat_command_capture_create(&boundary, &failed));
                CHECK(GetLastError() == ERROR_BAD_FORMAT && !failed && no_active_leases());
                CHECK(memory[100 + endings[i]] == '\r');
            }
        }
        memset(memory + 100, 0, 128);
        CHECK(!compat_command_capture_create(&boundary, &failed));
        CHECK(GetLastError() == ERROR_BAD_FORMAT && !failed && no_active_leases());
        memory[110] = '\r'; /* Original scans past embedded NUL to find CR. */
        CHECK(compat_command_capture_create(&boundary, &b));
        CHECK(!memory[110] && no_active_leases());
        compat_command_capture_destroy(b);
        fail_acquire = 1;
        CHECK(!compat_command_capture_create(&boundary, &failed));
        CHECK(GetLastError() == ERROR_INVALID_ADDRESS && !failed && no_active_leases());
        fail_acquire = 0;
        boundary.host_command = command;
        for (i = 0; i < sizeof(lengths)/sizeof(lengths[0]); ++i) {
            length = lengths[i];
            memset(command, 'x', length); command[length] = 0;
            if (length < MAX_PATH) {
                CHECK(compat_command_capture_create(&boundary, &b));
                CHECK(compat_command_capture_read(b, &bv) && strlen(bv.command) == length);
                compat_command_capture_destroy(b);
                CHECK(mvdm_command_native_child_capture_host_command(command,0,400,0,800,2));
                mvdm_command_native_child_finish();
                memset(memory+100,'x',123);memory[223]='\r';
                CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
                const char *before=mvdm_command_native_child_command();
                CHECK(mvdm_command_native_child_execute(command));
                CHECK(captured().service==COMPAT_COMMAND_SERVICE_EXECUTE && strlen(captured().service_tail)==123);
                CHECK(before==mvdm_command_native_child_command() && !strcmp(before,command));
                CHECK(!mvdm_command_native_child_execute("again") && GetLastError()==ERROR_BAD_FORMAT);
                CHECK(strlen(captured().service_tail)==123);
                CHECK(strlen(mvdm_command_native_child_command()) == length);
                mvdm_command_native_child_finish();
            } else {
                CHECK(!compat_command_capture_create(&boundary, &failed) && !failed);
                CHECK(!mvdm_command_native_child_capture_host_command(command,0,400,0,800,2));
                CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,2));
                CHECK(!mvdm_command_native_child_execute(command));
                CHECK(!strcmp(mvdm_command_native_child_command(), "seed"));
                mvdm_command_native_child_finish();
            }
        }
    }

    if (argc == 2) {
        WCHAR ini[MAX_PATH];
        compat_guest_fs_drives *context = NULL;
        char saved[32768],saved_command[32768];
        DWORD attributes;
        CHECK(MultiByteToWideChar(CP_ACP, 0, argv[1], -1, ini, MAX_PATH));
        CHECK(!compat_guest_fs_drives_open(ini, &context));
        compat_guest_fs_bind(context);
        CHECK(compat_guest_fs_set_current_directory_w(L"C:\\WORK"));
        CHECK(mvdm_command_native_child_capture_host_command("seed",0,400,0,800,2));
        CHECK(captured().service==COMPAT_COMMAND_SERVICE_INTERACTIVE && !captured().service_tail);
        CHECK(mvdm_command_native_child_prepare_launch() && !captured().command);
        mvdm_command_native_child_finish();
        strcpy_s((char *)memory+100,124,"C:\\MISSING.EXE\r");
        CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
        CHECK(!mvdm_command_native_child_prepare_launch() && GetLastError()==ERROR_FILE_NOT_FOUND);
        CHECK(!captured().command);
        mvdm_command_native_child_finish();
        strcpy_s((char *)memory+100,124,"C:\\APP.EXE /literal\r");
        CHECK(mvdm_command_native_child_capture_guest(0,100,0,400,0,800,2));
        CHECK(mvdm_command_native_child_prepare_launch());
        CHECK(captured().command);
        CHECK(strstr(captured().command, "\" /literal"));
        strcpy_s(saved_command,sizeof(saved_command),captured().command);
        CHECK(captured().directory);
        attributes = GetFileAttributesA(captured().directory);
        CHECK(attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY));
        strcpy_s(saved, sizeof(saved), captured().directory);
        CHECK(compat_guest_fs_set_current_directory_w(L"C:\\"));
        compat_guest_fs_bind(NULL);
        compat_guest_fs_drives_close(context);
        CHECK(!strcmp(saved, captured().directory));
        CHECK(captured().guest_directory &&
              !strcmp("C:\\WORK",captured().guest_directory));
        CHECK(!strcmp(saved_command,captured().command));
        mvdm_command_native_child_finish();
        CHECK(!captured().directory);
        CHECK(!captured().guest_directory);
        CHECK(!captured().command);
    }
    CHECK(!mvdm_command_native_child_command());
    compat_guest_memory_lease_end(&owner.guest_memory_lease);
    CHECK(COMPAT_WORKER_HOST_CONTEXT_UNBIND(&owner.host_context));
    compat_worker_host_context_dispose(&owner.host_context);CHECK(!owner.host_context.mvdm_command_native_child);
    printf("PASS %u independent command capture assertions\n",checks);return 0;
}
