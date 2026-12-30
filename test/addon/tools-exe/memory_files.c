#define FILES_BACKEND
#include "memory_files.h"
#include "../vector_input.h"
#include <stdio.h>

/* Inputs are UTF-8 name + content records. A null data pointer represents
 * a directory. Only changes travel back, after the command output. */
typedef struct {
    char *name;
    BYTE *data;
    DWORD size, offset;
    BOOL dirty, deleted;
} ENTRY;
static ENTRY entries[512];
static unsigned used;

static ENTRY *lookup(PCSTR name)
{
    for (unsigned i = 0; i < used; ++i)
        if (!entries[i].deleted && !_stricmp(entries[i].name, name)) return entries+i;
    return NULL;
}

static ENTRY *insert(PCSTR name)
{
    if (used >= ARRAYSIZE(entries)) abort();
    ENTRY *file = entries + used++;
    file->name = _strdup(name);
    if (!file->name) abort();
    return file;
}

/* Each request has a fresh table and a response delimiter supplied by
 * its caller. Bytes following the argument block are ordinary file inputs. */
static BYTE delimiter[16];
static PWSTR arguments;
PWSTR files_begin(unsigned *count)
{
    size_t size;
    PWSTR args = addon_read_vector(65536, &size);
    if (!size) { free(args); return NULL; }
    if (size % sizeof(WCHAR) || args[size / sizeof(WCHAR) - 1]) abort();
    *count = 0;
    for (size_t i = 0; i < size / sizeof(WCHAR); ++i)
        if (!args[i]) ++*count;
    addon_read_exact(delimiter, sizeof delimiter);
    DWORD n;
    addon_read_exact(&n, sizeof n);
    while (n--) {
        char *name = addon_read_vector(4096, &size);
        if (!size || name[size-1]) abort();
        ENTRY *file = insert(name);
        free(name);
        DWORD length;
        addon_read_exact(&length, sizeof length);
        if (length == MAXDWORD) continue;
        file->data = malloc((size_t)length + 1);
        if (!file->data) abort();
        file->size = length;
        addon_read_exact(file->data, length);
    }
    arguments = args;
    return args;
}

static DWORD send_bytes(const void *p, DWORD n)
{
    DWORD sent;
    if (n && (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), p, n, &sent, NULL) || sent != n)) abort();
    return n;
}

void files_end(void)
{
    DWORD total = 0;
    if (fflush(stdout)) abort();
    for (unsigned i = 0; i < used; ++i) {
        ENTRY *file = entries + i;
        if (file->dirty) {
            DWORD name = (DWORD)strlen(file->name);
            DWORD size = file->deleted ? MAXDWORD : file->data ? file->size : MAXDWORD-1;
            total += send_bytes(&name, sizeof name);
            total += send_bytes(file->name, name);
            total += send_bytes(&size, sizeof size);
            if (!file->deleted && file->data) total += send_bytes(file->data, size);
        }
        free(file->name);
        free(file->data);
    }
    free(arguments);
    ZeroMemory(entries, used * sizeof(*entries));
    used = 0;
    send_bytes(&total, sizeof total);
    send_bytes(delimiter, sizeof delimiter);
}

BOOL files_create(PCSTR name, BOOL directory)
{
    if (lookup(name)) return FALSE;
    ENTRY *file = insert(name);
    if (!directory && !(file->data = malloc(1))) abort();
    file->dirty = TRUE;
    return TRUE;
}

BOOL files_remove(PCSTR name)
{
    ENTRY *file = lookup(name);
    if (!file) return FALSE;
    file->deleted = file->dirty = TRUE;
    return TRUE;
}

BYTE *files_bytes(PCSTR name, DWORD *size)
{
    ENTRY *file = lookup(name);
    *size = file ? file->size : 0;
    return file ? file->data : NULL;
}

static BOOL write_at(ENTRY *file, DWORD pos, const void *p, DWORD n)
{
    if (!file || !file->data || n > MAXDWORD-pos) return FALSE;
    if (pos+n > file->size) {
        file->data = realloc(file->data, pos+n);
        if (!file->data) abort();
        if (pos > file->size) memset(file->data+file->size, 0, pos-file->size);
        file->size = pos+n;
    }
    if (n) memcpy(file->data+pos, p, n);
    file->dirty = TRUE;
    return TRUE;
}

BOOL files_write(PCSTR path, DWORD pos, const void *p, DWORD n)
{ return write_at(lookup(path), pos, p, n); }

BOOL files_copy(PCSTR source, PCSTR target)
{
    ENTRY *file = lookup(source);
    return file && files_create(target, FALSE) && files_write(target, 0, file->data, file->size);
}

PCSTR files_entry(unsigned index, DWORD *size, BOOL *folder)
{
    if (index >= used) return NULL;
    *size = entries[index].size;
    *folder = entries[index].data == NULL;
    return entries[index].deleted ? "" : entries[index].name;
}

lib_status lib_storage_file_write_all(const char *name, const void *data, lib_size size)
{
    files_remove(name);
    return size <= MAXDWORD && files_create(name, FALSE) && files_write(name, 0, data, (DWORD)size)
        ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

static PCSTR narrow(PCWSTR name)
{
    static char key[4096];
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name, -1, key, sizeof key, NULL, NULL)) abort();
    return key;
}

HANDLE files_open(PCWSTR name, DWORD mode)
{
    PCSTR key = narrow(name);
    if (mode == CREATE_ALWAYS) files_remove(key);
    if (mode != OPEN_EXISTING && !files_create(key, FALSE)) return INVALID_HANDLE_VALUE;
    ENTRY *file = lookup(key);
    if (!file || !file->data) return INVALID_HANDLE_VALUE;
    file->offset = 0;
    return file;
}

BOOL files_read(HANDLE handle, void *p, DWORD n, DWORD *count)
{
    ENTRY *file = handle;
    *count = min(n, file->size-file->offset);
    memcpy(p, file->data+file->offset, *count);
    file->offset += *count;
    return TRUE;
}

BOOL files_append(HANDLE handle, const void *p, DWORD n, DWORD *count)
{
    ENTRY *file = handle;
    if (!write_at(file, file->offset, p, n)) return FALSE;
    file->offset += n;
    *count = n;
    return TRUE;
}

BOOL files_delete(PCWSTR name) { return files_remove(narrow(name)); }
DWORD files_attributes(PCWSTR name)
{
    ENTRY *file = lookup(narrow(name));
    return !file ? INVALID_FILE_ATTRIBUTES : file->data ? FILE_ATTRIBUTE_NORMAL : FILE_ATTRIBUTE_DIRECTORY;
}
BOOL files_move(PCWSTR from, PCWSTR to, DWORD flags)
{
    ENTRY *file = lookup(narrow(from));
    PCSTR target = narrow(to);
    if (!file) return FALSE;
    if (flags & MOVEFILE_REPLACE_EXISTING) files_remove(target);
    if (!files_create(target, FALSE)) return FALSE;
    return files_write(target, 0, file->data, file->size) && files_remove(file->name);
}
UINT files_temp(PCWSTR root, PWSTR name)
{
    return swprintf_s(name, MAX_PATH, L"%lsunit%u.tmp", root, used) > 0 && files_create(narrow(name), FALSE);
}
