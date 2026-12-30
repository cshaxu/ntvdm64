/* Only linked into the REG and WINLOGO parser batches. Real-file
 * cases run the shipped entry separately, including REG batch edits. */
#include "../vector_input.h"
#include "lib/storage/file_interface.h"

lib_status lib_storage_file_read_owned(const char *name, lib_size limit, void **bytes, lib_size *size)
{
    if (!name || strcmp(name, ":vector")) exit(2);
    *bytes = addon_read_vector(limit, size);
    return LIB_STATUS_OK;
}

lib_status lib_storage_file_read_text(const char *name, lib_size limit, char **text)
{
    (void)name;
    (void)limit;
    (void)text;
    exit(2);
}
