#include "run16-exe/admission.h"
#include "lib-win32/process-image/native_image_interface.h"
#include <stdio.h>

static PCWSTR observed_path;
static DWORD image_error, image_machine, image_subsystem;
static unsigned queries;

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

DWORD lib_win32_process_image_native_image(PCWSTR application, DWORD *machine, DWORD *subsystem)
{
    ++queries;
    observed_path = application;
    *machine = image_machine;
    *subsystem = image_subsystem;
    return image_error;
}

int main(void)
{
    static const WCHAR application[] = L"fixture.exe";
    DWORD type = MAXDWORD;

    CHECK(run16_classify_native_launch_type(application, NULL) == ERROR_INVALID_PARAMETER);
    CHECK(queries == 0);

    image_machine = IMAGE_FILE_MACHINE_AMD64;
    image_subsystem = IMAGE_SUBSYSTEM_WINDOWS_CUI;
    image_error = ERROR_ACCESS_DENIED;
    CHECK(run16_classify_native_launch_type(application, &type) == ERROR_ACCESS_DENIED);
    CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_NONE && queries == 1 && observed_path == application);

    image_error = ERROR_SUCCESS;
    CHECK(run16_classify_native_launch_type(application, &type) == ERROR_SUCCESS);
    CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_WIN64_CUI && queries == 2);

    image_subsystem = IMAGE_SUBSYSTEM_NATIVE;
    CHECK(run16_classify_native_launch_type(application, &type) == ERROR_BAD_EXE_FORMAT);
    CHECK(type == COMMON_PROTOCOL_NATIVE_LAUNCH_NONE && queries == 3);

    puts("PASS Run16 image admission: provider call, native type, error propagation and rejected metadata");
    return 0;
}
