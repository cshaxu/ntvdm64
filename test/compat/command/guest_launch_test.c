#include "compat/command/mvdm_command_launch_interface.h"
#include "compat/command/mvdm_command_text_interface.h"
#include "compat/command/command_services_interface.h"
#include "compat/command/mvdm_command_native_child_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned compat_command_test_checks, compat_command_test_transforms, compat_command_test_prepares;
static BOOL compat_command_test_fail_transform, compat_command_test_bad_transform, compat_command_test_extra_tail;
static BOOL compat_command_test_fail_oem;
static DWORD compat_command_test_prepare_error;
static unsigned compat_command_test_service=COMPAT_COMMAND_SERVICE_EXECUTE;
static char compat_command_test_expected_command[32], compat_command_test_expected_directory[32];
static HANDLE compat_command_test_expected_streams[3];
#define COMPAT_COMMAND_TEST_CHECK(x) do { ++compat_command_test_checks; if (!(x)) { fprintf(stderr,"line %u: %s\n",__LINE__,#x); exit(1); } } while (0)

/* Inject only the failing conversion; successful paths still call NTDLL. */
NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING output,
    PCOEM_STRING input, BOOLEAN allocate)
{
    typedef NTSTATUS (NTAPI *compat_command_test_converter)(PUNICODE_STRING, PCOEM_STRING, BOOLEAN);
    compat_command_test_converter real;
    if (compat_command_test_fail_oem) return (NTSTATUS)0xc0000022L;
    real = (compat_command_test_converter)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
        "RtlOemStringToUnicodeString");
    COMPAT_COMMAND_TEST_CHECK(real != NULL);
    return real(output, input, allocate);
}

/* This unit checks the composition boundary, not a replacement environment
 * algorithm. Original cmdXformEnvironment is linked by the product. RTL OEM
 * conversions below are real; only environment/owned-launch delegates vary. */
BOOL cmdXformEnvironment(PCHAR source, PANSI_STRING output)
{
    static const WCHAR block[] = L"A=1\0COMSPEC=host\0\0X";
    UNICODE_STRING unicode;
    ++compat_command_test_transforms;
    COMPAT_COMMAND_TEST_CHECK(!memcmp(source,"A=1\0",5));
    if (compat_command_test_fail_transform) return FALSE;
    unicode.Buffer = (PWSTR)block;
    unicode.Length = sizeof(block) - (compat_command_test_extra_tail ? 1 : 2) * sizeof(WCHAR);
    unicode.MaximumLength = sizeof(block);
    COMPAT_COMMAND_TEST_CHECK(NT_SUCCESS(RtlUnicodeStringToAnsiString(output,&unicode,TRUE)));
    if (compat_command_test_bad_transform) memset(output->Buffer,'X',output->Length);
    return TRUE;
}

const compat_command_services *compat_command_current_services(void)
{
    static compat_command_services services;
    services.transform_environment = cmdXformEnvironment;
    return &services;
}

DWORD compat_command_launch_prepare(unsigned int service, const char *command,
    const char *environment, size_t bytes, const char *directory,
    const HANDLE streams[3], compat_command_launch **output)
{
    ++compat_command_test_prepares;
    COMPAT_COMMAND_TEST_CHECK(service == compat_command_test_service);
    COMPAT_COMMAND_TEST_CHECK(!strcmp(command,compat_command_test_expected_command));
    COMPAT_COMMAND_TEST_CHECK(!strcmp(directory,compat_command_test_expected_directory));
    COMPAT_COMMAND_TEST_CHECK(bytes == sizeof("A=1\0COMSPEC=host\0"));
    COMPAT_COMMAND_TEST_CHECK(!memcmp(environment,"A=1\0COMSPEC=host\0",bytes));
    COMPAT_COMMAND_TEST_CHECK(!memcmp(streams,compat_command_test_expected_streams,sizeof(compat_command_test_expected_streams)));
    if (!compat_command_test_prepare_error) *output = (compat_command_launch *)(ULONG_PTR)1;
    return compat_command_test_prepare_error;
}

int main(void)
{
    const HANDLE defaults[3] = {(HANDLE)11,(HANDLE)12,(HANDLE)13};
    compat_command_capture_view view = {0};
    compat_command_launch *result = NULL;
    char command[] = "echo \x82", directory[] = "C:\\\x82";
    unsigned before;
    ANSI_STRING prepared_command = {0}, prepared_environment = {0};
    compat_command_test_fail_oem=TRUE;
    COMPAT_COMMAND_TEST_CHECK(compat_command_prepare_text(command,NULL,&prepared_command,
        &prepared_environment)==ERROR_ACCESS_DENIED);
    COMPAT_COMMAND_TEST_CHECK(!prepared_command.Buffer && !prepared_environment.Buffer);
    compat_command_test_fail_oem=FALSE;
    COMPAT_COMMAND_TEST_CHECK(OemToCharA(command,compat_command_test_expected_command));
    COMPAT_COMMAND_TEST_CHECK(OemToCharA(directory,compat_command_test_expected_directory));
    before=compat_command_test_transforms;
    COMPAT_COMMAND_TEST_CHECK(!compat_command_prepare_text(command,NULL,&prepared_command,&prepared_environment));
    COMPAT_COMMAND_TEST_CHECK(!strcmp(prepared_command.Buffer,compat_command_test_expected_command));
    COMPAT_COMMAND_TEST_CHECK(!prepared_environment.Buffer && compat_command_test_transforms==before);
    COMPAT_COMMAND_TEST_CHECK(!strcmp(command,"echo \x82"));
    RtlFreeAnsiString(&prepared_command);
    compat_command_test_fail_transform=TRUE;
    COMPAT_COMMAND_TEST_CHECK(compat_command_prepare_text(command,"A=1\0",&prepared_command,
        &prepared_environment)==ERROR_NOT_ENOUGH_MEMORY);
    COMPAT_COMMAND_TEST_CHECK(!prepared_command.Buffer && !prepared_environment.Buffer);
    COMPAT_COMMAND_TEST_CHECK(!prepared_command.Length && !prepared_environment.Length);
    compat_command_test_fail_transform=FALSE;
    view.command=command;view.directory=directory;view.environment="A=1\0";
    view.environment_bytes=5;view.service=COMPAT_COMMAND_SERVICE_EXECUTE;
    view.standard_handles[0]=UINT32_MAX;
    view.standard_handles[1]=22;view.standard_handles[2]=UINT32_MAX;
    compat_command_test_expected_streams[0]=defaults[0];compat_command_test_expected_streams[1]=(HANDLE)22;compat_command_test_expected_streams[2]=defaults[2];
    COMPAT_COMMAND_TEST_CHECK(!compat_vm_command_launch_prepare_guest(&view,defaults,&result));
    COMPAT_COMMAND_TEST_CHECK(result==(compat_command_launch *)(ULONG_PTR)1);
    COMPAT_COMMAND_TEST_CHECK(!strcmp(command,"echo \x82") && !strcmp(directory,"C:\\\x82"));
    compat_command_test_service=view.service=COMPAT_COMMAND_SERVICE_NONE;
    view.directory="C:\\WORK";
    strcpy_s(compat_command_test_expected_directory,sizeof compat_command_test_expected_directory,view.directory);
    for(unsigned i=0;i<2;i++){
        view.command=i?"APP /x":"\"C:\\APP.EXE\" /x";
        strcpy_s(compat_command_test_expected_command,sizeof compat_command_test_expected_command,view.command);
        COMPAT_COMMAND_TEST_CHECK(!compat_vm_command_launch_prepare_guest(&view,defaults,&result) && result);
    }
    /* The transformer may count bytes beyond the first double NUL. */
    compat_command_test_extra_tail=TRUE; result=NULL;
    COMPAT_COMMAND_TEST_CHECK(!compat_vm_command_launch_prepare_guest(&view,defaults,&result));
    COMPAT_COMMAND_TEST_CHECK(result==(compat_command_launch *)(ULONG_PTR)1);
    compat_command_test_extra_tail=FALSE;
    compat_command_test_prepare_error=ERROR_INVALID_HANDLE;
    COMPAT_COMMAND_TEST_CHECK(compat_vm_command_launch_prepare_guest(&view,defaults,&result)==compat_command_test_prepare_error);
    COMPAT_COMMAND_TEST_CHECK(!result);
    compat_command_test_prepare_error=0;before=compat_command_test_prepares;compat_command_test_fail_transform=TRUE;
    COMPAT_COMMAND_TEST_CHECK(compat_vm_command_launch_prepare_guest(&view,defaults,&result)==ERROR_NOT_ENOUGH_MEMORY);
    COMPAT_COMMAND_TEST_CHECK(!result && compat_command_test_prepares==before);
    compat_command_test_fail_transform=FALSE;compat_command_test_bad_transform=TRUE;
    COMPAT_COMMAND_TEST_CHECK(compat_vm_command_launch_prepare_guest(&view,defaults,&result)==ERROR_INVALID_DATA);
    COMPAT_COMMAND_TEST_CHECK(!result && compat_command_test_prepares==before);
    compat_command_test_bad_transform=FALSE;before=compat_command_test_transforms;view.environment_bytes=4;
    COMPAT_COMMAND_TEST_CHECK(compat_vm_command_launch_prepare_guest(&view,defaults,&result)==ERROR_INVALID_DATA);
    COMPAT_COMMAND_TEST_CHECK(!result && compat_command_test_transforms==before);
    COMPAT_COMMAND_TEST_CHECK(compat_vm_command_launch_prepare_guest(NULL,defaults,&result)==ERROR_INVALID_PARAMETER);
    COMPAT_COMMAND_TEST_CHECK(!result);
    printf("PASS %u guest launch composition assertions\n",compat_command_test_checks);
    return 0;
}
