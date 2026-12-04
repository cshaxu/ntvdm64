/* Registry-specific migration policy lives here; REG owns only format I/O. */
typedef struct {
    DWORD id, type;
    BYTE *key, *name, *value;
    DWORD key_size, name_size, value_size;
} RegistryRow;
typedef BOOL (*RegistryVisitor)(const RegistryRow *, void *);

static int registry_hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
static BOOL registry_unhex(const char *s, BYTE **out, DWORD *size)
{
    size_t n = strlen(s), i; BYTE *p;
    if ((n & 1) || n > 131070 || !(p = malloc(n / 2 + 1))) return FALSE;
    for (i = 0; i < n; i += 2) {
        int a = registry_hex_digit(s[i]), b = registry_hex_digit(s[i + 1]);
        if (a < 0 || b < 0) { free(p); return FALSE; }
        p[i / 2] = (BYTE)((a << 4) | b);
    }
    p[n / 2] = 0; *out = p; *size = (DWORD)(n / 2); return TRUE;
}
static BOOL registry_decimal(const char *s, DWORD *out)
{
    unsigned __int64 n = 0;
    if (!*s) return FALSE;
    while (*s) {
        if (*s < '0' || *s > '9') return FALSE;
        n = n * 10 + (unsigned)(*s++ - '0');
        if (n > 0xffffffffu) return FALSE;
    }
    *out = (DWORD)n; return TRUE;
}
static BOOL registry_output(HANDLE file, const char *data, DWORD size)
{
    DWORD written;
    return WriteFile(file, data, size, &written, NULL) && written == size;
}
static BOOL registry_output_hex(HANDLE file, const BYTE *data, DWORD size)
{
    static const char digits[] = "0123456789abcdef";
    char text[4096]; DWORD i = 0;
    while (i < size) {
        DWORD j, n = size - i < sizeof(text) / 2 ? size - i : (DWORD)sizeof(text) / 2;
        for (j = 0; j < n; ++j) {
            text[j * 2] = digits[data[i + j] >> 4];
            text[j * 2 + 1] = digits[data[i + j] & 15];
        }
        if (!registry_output(file, text, n * 2)) return FALSE;
        i += n;
    }
    return TRUE;
}
static BOOL registry_pages(const wchar_t *file, RegistryVisitor visitor, void *context,
                           char identity[65])
{
    const DWORD capacity = 48u * 1024u * 1024u; char *listing = NULL;
    DWORD cursor = 0; BOOL ok = FALSE, done = FALSE;
    wchar_t cursor_text[16], codepage[16]; const wchar_t *args[6];
    listing = malloc(capacity); if (!listing) goto done;
    identity[0] = 0; args[0] = L"list"; args[1] = file; args[2] = cursor_text; args[3] = L"128";
    swprintf_s(codepage, 16, L"%u", cp); args[4] = L"--codepage"; args[5] = codepage;
    while (!done) {
        char *line, *next; DWORD count = 0; BOOL have_header = FALSE, have_next = FALSE;
        swprintf_s(cursor_text, 16, L"%lu", (unsigned long)cursor);
        if (!run(L"REG.EXE", args, 6, listing, capacity)) goto done;
        for (line = listing; *line; line = next) {
            char *f[6], *tab; unsigned j; RegistryRow row = {0}; BOOL accepted;
            next = strchr(line, '\n'); if (!next) goto done; *next++ = 0;
            { size_t len = strlen(line); if (len && line[len - 1] == '\r') line[len - 1] = 0; }
            if (!have_header) {
                char *kind;
                if (strncmp(line, "HIVE\t", 5) || !(kind = strchr(line + 5, '\t'))) goto done;
                *kind++ = 0;
                if (strlen(line + 5) != 64 || (strcmp(kind, "CREG") && strcmp(kind, "SHCC"))) goto done;
                if (identity[0] && strcmp(identity, line + 5)) goto done;
                if (!identity[0]) memcpy(identity, line + 5, 65);
                have_header = TRUE; continue;
            }
            if (!strncmp(line, "NEXT\t", 5)) {
                DWORD next_cursor;
                if (have_next || *next) goto done;
                have_next = TRUE;
                if (!strcmp(line + 5, "END")) done = TRUE;
                else {
                    if (!registry_decimal(line + 5, &next_cursor) || next_cursor <= cursor ||
                        next_cursor - cursor != count) goto done;
                    cursor = next_cursor;
                }
                continue;
            }
            if (have_next || ++count > 128) goto done;
            f[0] = line;
            for (j = 1; j < 6; ++j) {
                tab = strchr(f[j - 1], '\t'); if (!tab) goto done;
                *tab = 0; f[j] = tab + 1;
            }
            if (strcmp(f[0], "ROW") || strchr(f[5], '\t') ||
                !registry_decimal(f[1], &row.id) || !registry_decimal(f[2], &row.type) ||
                !registry_unhex(f[3], &row.key, &row.key_size) ||
                !registry_unhex(f[4], &row.name, &row.name_size) ||
                !registry_unhex(f[5], &row.value, &row.value_size)) {
                free(row.key); free(row.name); free(row.value); goto done;
            }
            accepted = visitor(&row, context);
            free(row.key); free(row.name); free(row.value);
            if (!accepted) goto done;
        }
        if (!have_header || !have_next) goto done;
    }
    ok = TRUE;
done:
    free(listing); return ok;
}

typedef struct { BOOL found; wchar_t result[MAX_PATH]; } RegistryRoot;
static BOOL registry_root_row(const RegistryRow *row, void *context)
{
    static const char key[] = "SOFTWARE\\Microsoft\\Windows\\CurrentVersion";
    static const char name[] = "SystemRoot";
    RegistryRoot *found = context; DWORD n = row->value_size; int length; wchar_t value[MAX_PATH];
    if (row->type != 1 || row->key_size != sizeof(key) - 1 ||
        row->name_size != sizeof(name) - 1 ||
        _strnicmp((const char *)row->key, key, sizeof(key) - 1) ||
        _strnicmp((const char *)row->name, name, sizeof(name) - 1)) return TRUE;
    if (n && !row->value[n - 1]) --n;
    if (!n || memchr(row->value, 0, n)) return FALSE;
    length = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, (const char *)row->value, n, value, MAX_PATH - 1);
    if (!length) return FALSE;
    value[length] = 0;
    if (found->found && _wcsicmp(found->result, value)) return FALSE;
    wcscpy_s(found->result, MAX_PATH, value); found->found = TRUE; return TRUE;
}
static BOOL registry_root(const wchar_t *file, wchar_t result[MAX_PATH])
{
    RegistryRoot found = {0}; char identity[65];
    if (!registry_pages(file, registry_root_row, &found, identity) || !found.found) return FALSE;
    return wcscpy_s(result, MAX_PATH, found.result) == 0;
}

typedef struct { HANDLE file; char from[1024], to[1024]; } RegistryEdit;
static BOOL registry_edit_row(const RegistryRow *row, void *context)
{
    RegistryEdit *edit = context; BYTE *replacement = NULL; DWORD size, changes;
    char prefix[80]; int n; BOOL ok = FALSE;
    if (row->type != 1 && row->type != 2 && row->type != 7) return TRUE;
    if (!path_replace(row->value, row->value_size, edit->from, edit->to, cp, FALSE,
                      &replacement, &size, &changes)) return FALSE;
    if (!changes) { HeapFree(GetProcessHeap(), 0, replacement); return TRUE; }
    if (size > 65535) goto done;
    n = sprintf_s(prefix, sizeof(prefix), "SET\t%lu\t%lu\t%lu\t",
                  (unsigned long)row->id, (unsigned long)row->type, (unsigned long)row->type);
    if (n <= 0 || !registry_output(edit->file, prefix, n) ||
        !registry_output_hex(edit->file, row->value, row->value_size) ||
        !registry_output(edit->file, "\t", 1) ||
        !registry_output_hex(edit->file, replacement, size) ||
        !registry_output(edit->file, "\n", 1)) goto done;
    ok = TRUE;
done:
    HeapFree(GetProcessHeap(), 0, replacement); return ok;
}
static BOOL rewrite_registry(const wchar_t *input, const wchar_t *output)
{
    wchar_t batch_name[MAX_PATH]; char identity[65], placeholder[70];
    const wchar_t *args[6]; wchar_t codepage[16]; RegistryEdit edit = {0}; BOOL ok = FALSE, created = FALSE;
    if (swprintf_s(batch_name, MAX_PATH, L"%ls.regbatch", output) < 0 ||
        !path_encode(cp, old_root, edit.from, sizeof(edit.from)) ||
        !path_encode(cp, root, edit.to, sizeof(edit.to))) return FALSE;
    edit.file = CreateFileW(batch_name, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_NEW,
                            FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (edit.file == INVALID_HANDLE_VALUE) return FALSE;
    created = TRUE;
    memset(placeholder, '0', sizeof(placeholder));
    memcpy(placeholder, "HIVE\t", 5); placeholder[69] = '\n';
    if (!registry_output(edit.file, placeholder, sizeof(placeholder)) ||
        !registry_pages(input, registry_edit_row, &edit, identity) ||
        SetFilePointer(edit.file, 5, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
        !registry_output(edit.file, identity, 64) || !FlushFileBuffers(edit.file)) goto done;
    CloseHandle(edit.file); edit.file = INVALID_HANDLE_VALUE;
    args[0] = L"batch"; args[1] = input; args[2] = output; args[3] = batch_name;
    swprintf_s(codepage, 16, L"%u", cp); args[4] = L"--codepage"; args[5] = codepage;
    ok = run(L"REG.EXE", args, 6, NULL, 0);
done:
    if (edit.file != INVALID_HANDLE_VALUE) CloseHandle(edit.file);
    if (created) DeleteFileW(batch_name);
    return ok;
}
