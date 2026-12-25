#include "run16-exe/admission.h"
#include "lib-win32/process-image/native_image_interface.h"
#include <stdio.h>

static PCWSTR run16_exe_test_observed_path;
static DWORD run16_exe_test_image_error, run16_exe_test_image_machine, run16_exe_test_image_subsystem;
static unsigned run16_exe_test_queries;

#define RUN16_EXE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

DWORD lib_win32_process_image_native_image(PCWSTR application, DWORD *machine, DWORD *subsystem)
{
    ++run16_exe_test_queries;
    run16_exe_test_observed_path = application;
    *machine = run16_exe_test_image_machine;
    *subsystem = run16_exe_test_image_subsystem;
    return run16_exe_test_image_error;
}

int main(void)
{
    static const WCHAR application[] = L"fixture.exe";
    DWORD type = MAXDWORD;

    RUN16_EXE_TEST_CHECK(run16_exe_classify_native_launch_type(application, NULL) == ERROR_INVALID_PARAMETER);
    RUN16_EXE_TEST_CHECK(run16_exe_test_queries == 0);

    run16_exe_test_image_machine = IMAGE_FILE_MACHINE_AMD64;
    run16_exe_test_image_subsystem = IMAGE_SUBSYSTEM_WINDOWS_CUI;
    run16_exe_test_image_error = ERROR_ACCESS_DENIED;
    RUN16_EXE_TEST_CHECK(run16_exe_classify_native_launch_type(application, &type) == ERROR_ACCESS_DENIED);
    RUN16_EXE_TEST_CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_NONE && run16_exe_test_queries == 1 && run16_exe_test_observed_path == application);

    run16_exe_test_image_error = ERROR_SUCCESS;
    RUN16_EXE_TEST_CHECK(run16_exe_classify_native_launch_type(application, &type) == ERROR_SUCCESS);
    RUN16_EXE_TEST_CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI && run16_exe_test_queries == 2);

    run16_exe_test_image_subsystem = IMAGE_SUBSYSTEM_NATIVE;
    RUN16_EXE_TEST_CHECK(run16_exe_classify_native_launch_type(application, &type) == ERROR_BAD_EXE_FORMAT);
    RUN16_EXE_TEST_CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_NONE && run16_exe_test_queries == 3);

    puts("PASS Run16 image admission: provider call, native type, error propagation and rejected metadata");
    return 0;
}
