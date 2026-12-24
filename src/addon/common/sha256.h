#pragma once
#include "lib/base/sha256_interface.h"

/* The caller owns the file and its reparse-point policy. */
static BOOL sha256_file(HANDLE file, BYTE digest[LIB_BASE_SHA256_BYTES])
{
    BYTE bytes[65536];
    DWORD count;
    lib_base_sha256 *hash;
    if (lib_base_sha256_create(&hash)) return FALSE;
    while (ReadFile(file, bytes, sizeof(bytes), &count, NULL)) {
        if (!count) return lib_base_sha256_finish(hash, digest) == LIB_STATUS_OK;
        if (lib_base_sha256_update(hash, bytes, count)) break;
    }
    lib_base_sha256_finish(hash, NULL);
    return FALSE;
}
