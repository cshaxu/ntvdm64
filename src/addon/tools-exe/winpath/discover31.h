static BOOL join_path(wchar_t *out, DWORD capacity, const wchar_t *left,
                      const wchar_t *right)
{
    return swprintf_s(out, capacity, L"%ls%ls%ls", left,
                      left[wcslen(left) - 1] == L'\\' ? L"" : L"\\", right) >= 0;
}

static BOOL ordinary_file(const wchar_t *path)
{
    DWORD attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

#include "compat/runtime/storage_interface.h"
#include "lib-win32/file/output_interface.h"
#include "lib/ini/ini_interface.h"

static BOOL discover_old_root(const wchar_t *root, wchar_t old_root[MAX_PATH], UINT codepage)
{
    wchar_t candidate[MAX_PATH], group[2 * MAX_PATH];
    BYTE *bytes;
    DWORD size;
    BOOL found = FALSE;
    if (!join_path(candidate, MAX_PATH, root, L"PROGMAN.INI") ||
        !ordinary_file(candidate) ||
        !compat_runtime_win32_read_all(candidate, 1024u * 1024u, &bytes, &size)) return FALSE;
    /* A legacy INI can have a padded tail after the first NUL. */
    char *contents = lib_reallocate(bytes, size + 1);
    if (!contents) { lib_release(bytes); return FALSE; }
    contents[size] = 0;

    char *cursor = contents;
    const char *key, *value;
    lib_ini_kind kind;
    while ((kind = lib_ini_next(&cursor, &key, &value)) != LIB_INI_END) {
        if (kind != LIB_INI_PAIR || !isalpha((unsigned char)value[0]) || value[1] != ':')
            continue;
        /* Decode before looking for separators. A DBCS trail byte can be 0x5c. */
        if (!MultiByteToWideChar(codepage, MB_ERR_INVALID_CHARS, value, -1, group, ARRAYSIZE(group)))
            continue;
        wchar_t *slash = wcsrchr(group, L'\\');
        if (!slash || slash - group >= MAX_PATH) continue;
        slash[wcscspn(slash, L";\"")] = 0;
        if (!slash[1] || wcslen(root) + wcslen(slash) >= MAX_PATH ||
            !join_path(candidate, MAX_PATH, root, slash + 1) ||
            GetFileAttributesW(candidate) == INVALID_FILE_ATTRIBUTES) continue;
        *slash = 0;
        if (!found) { wcscpy_s(old_root, MAX_PATH, group); found = TRUE; }
        else if (CompareStringOrdinal(old_root, -1, group, -1, TRUE) != CSTR_EQUAL) {
            found = FALSE;
            break;
        }
    }
    lib_release(contents);
    return found;
}
