/* Utility parser inputs are owned byte vectors from the process-local store. */
#define FILES_BACKEND
#include "memory_files.h"
#include "lib/types/memory_interface.h"

lib_status lib_storage_file_read_owned(const char *name, lib_size limit, void **out, lib_size *size)
{
    DWORD n;
    BYTE *data = files_bytes(name, &n);
    *out = NULL;
    *size = 0;
    if (!data) return LIB_STATUS_IO_ERROR;
    if (n > limit) return LIB_STATUS_LIMIT_EXCEEDED;
    *out = lib_allocate((size_t)n+1);
    if (!*out) abort();
    memcpy(*out, data, n);
    ((char *)*out)[n] = 0;
    *size = n;
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *name, lib_size limit, char **out)
{
    lib_size size;
    lib_status status = lib_storage_file_read_owned(name, limit, (void **)out, &size);
    if (status != LIB_STATUS_OK || !memchr(*out, 0, size)) return status;
    free(*out);
    *out = NULL;
    return LIB_STATUS_INVALID_ARGUMENT;
}
