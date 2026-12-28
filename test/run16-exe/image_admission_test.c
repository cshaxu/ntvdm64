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

    static const struct {
        PCWSTR path;
        DWORD machine, subsystem, provider_error, expected_error, expected_type;
    } cases[] = {
        { application, IMAGE_FILE_MACHINE_I386, IMAGE_SUBSYSTEM_WINDOWS_CUI, 0, 0, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI },
        { application, IMAGE_FILE_MACHINE_I386, IMAGE_SUBSYSTEM_WINDOWS_GUI, 0, 0, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_GUI },
        { application, IMAGE_FILE_MACHINE_AMD64, IMAGE_SUBSYSTEM_WINDOWS_CUI, 0, 0, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI },
        { application, IMAGE_FILE_MACHINE_AMD64, IMAGE_SUBSYSTEM_WINDOWS_GUI, 0, 0, COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_GUI },
        { application, IMAGE_FILE_MACHINE_UNKNOWN, IMAGE_SUBSYSTEM_WINDOWS_CUI, 0, ERROR_BAD_EXE_FORMAT, 0 },
        { application, IMAGE_FILE_MACHINE_AMD64, IMAGE_SUBSYSTEM_NATIVE, 0, ERROR_BAD_EXE_FORMAT, 0 },
        { application, IMAGE_FILE_MACHINE_AMD64, IMAGE_SUBSYSTEM_WINDOWS_CUI, ERROR_ACCESS_DENIED, ERROR_ACCESS_DENIED, 0 },
        { L"fixture.dll", 0, 0, ERROR_BAD_EXE_FORMAT, ERROR_BAD_EXE_FORMAT, 0 },
        { L"?:\\invalid-image", 0, 0, ERROR_INVALID_NAME, ERROR_INVALID_NAME, 0 },
        { L"", 0, 0, ERROR_INVALID_PARAMETER, ERROR_INVALID_PARAMETER, 0 },
        { NULL, 0, 0, ERROR_INVALID_PARAMETER, ERROR_INVALID_PARAMETER, 0 }
    };
    for (unsigned i = 0; i < ARRAYSIZE(cases); ++i) {
        run16_exe_test_image_machine = cases[i].machine;
        run16_exe_test_image_subsystem = cases[i].subsystem;
        run16_exe_test_image_error = cases[i].provider_error;
        type = MAXDWORD;
        RUN16_EXE_TEST_CHECK(run16_exe_classify_native_launch_type(cases[i].path, &type) == cases[i].expected_error);
        RUN16_EXE_TEST_CHECK(type == cases[i].expected_type);
        RUN16_EXE_TEST_CHECK(run16_exe_test_queries == i + 1 && run16_exe_test_observed_path == cases[i].path);
    }

    puts("PASS Run16 image admission: provider call, native type, error propagation and rejected metadata");
    return 0;
}
