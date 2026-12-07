#include "application.h"
#include "native_image.h"
#include <shellapi.h>
#include <wchar.h>

DWORD win32_application_identify(PCWSTR command, win32_application_resolver resolve,
    void *context, PWSTR path, DWORD path_capacity, PWSTR normalized,
    DWORD normalized_capacity, win32_application *application)
{
    WCHAR split[MAX_PATH];
    PCWSTR option, tail;
    int count;
    BOOL resolved = FALSE;

    if (!application) return ERROR_INVALID_PARAMETER;
    ZeroMemory(application, sizeof(*application));
    if (!command || !resolve || !path || !path_capacity || !normalized || !normalized_capacity)
        return ERROR_INVALID_PARAMETER;
    application->command = command;
    command += wcsspn(command, L" \t");
    if (!*command) return ERROR_INVALID_PARAMETER;
    application->arguments = CommandLineToArgvW(command, &count);
    if (!application->arguments) return GetLastError();
    if (!count || !*application->arguments[0]) return ERROR_INVALID_PARAMETER;
    application->image = application->arguments[0];

    /* A resolvable bare image may carry a compact first option (command/c). */
    option = wcschr(application->image, L'/');
    if (option && option != application->image && !wcschr(application->image, L'\\') &&
        !wcschr(application->image, L':') &&
        (size_t)(option - application->image) < ARRAYSIZE(split))
    {
        size_t length = (size_t)(option - application->image);
        memcpy(split, application->image, length * sizeof(WCHAR));
        split[length] = 0;
        if (!resolve(context, split, path, path_capacity))
        {
            tail = command;
            if (*tail == L'"') {
                ++tail;
                while (*tail && *tail != L'"') ++tail;
                if (*tail) ++tail;
            } else {
                while (*tail && *tail != L' ' && *tail != L'\t') ++tail;
            }
            if (swprintf_s(normalized, normalized_capacity, L"%ls %ls%ls", split, option, tail) < 0)
                return ERROR_FILENAME_EXCED_RANGE;
            resolved = TRUE;
            application->command = normalized;
        }
    }
    if (!resolved && resolve(context, application->image, path, path_capacity))
        return ERROR_SUCCESS;
    application->image = path;
    application->classified = GetBinaryTypeW(application->image, &application->type);
    if (!application->classified || application->type == SCS_32BIT_BINARY ||
        application->type == SCS_64BIT_BINARY)
    {
        application->native_error = win32_native_image(application->image,
            &application->machine, &application->subsystem);
        if (!application->classified && !application->native_error) {
            application->type = application->machine == IMAGE_FILE_MACHINE_AMD64 ?
                SCS_64BIT_BINARY : SCS_32BIT_BINARY;
            application->classified = TRUE;
        }
    }
    return ERROR_SUCCESS;
}

void win32_application_release(win32_application *application)
{
    if (application->arguments) LocalFree(application->arguments);
}
