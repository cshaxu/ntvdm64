#pragma once
#include <windows.h>
#include "lib/types/memory_interface.h"

/* Binary stdin records. Broken transport must fail the driver even when
 * the parser is expected to reject the input. */
static void addon_read_exact(void *destination, DWORD size)
{
    BYTE *bytes = destination;
    while (size) {
        DWORD n;
        if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), bytes, size, &n, NULL) || !n) exit(2);
        bytes += n;
        size -= n;
    }
}

static void *addon_read_vector(size_t maximum, size_t *size)
{
    DWORD length;
    addon_read_exact(&length, sizeof length);
    if (length > maximum) exit(2);
    void *bytes = lib_allocate(length ? length : 1);
    if (!bytes) exit(2);
    addon_read_exact(bytes, length);
    *size = length;
    return bytes;
}
