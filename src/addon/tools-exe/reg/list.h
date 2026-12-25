/* Machine-readable pages carry original bytes as hexadecimal so that names,
 * data, embedded NULs and all legacy codepages round-trip without escaping. */
static BOOL image_hash(const BYTE *data, DWORD size, BYTE digest[32])
{
    lib_base_sha256 *hash;
    if (lib_base_sha256_create(&hash)) return FALSE;
    BOOL ok = lib_base_sha256_update(hash, data, size) == LIB_STATUS_OK;
    return lib_base_sha256_finish(hash, ok ? digest : NULL) == LIB_STATUS_OK && ok;
}

static void hexout(const BYTE *p, DWORD n)
{
    static const char digits[] = "0123456789abcdef"; DWORD i;
    for (i = 0; i < n; ++i) { putchar(digits[p[i] >> 4]); putchar(digits[p[i] & 15]); }
}

static BOOL unsigned_argument(const wchar_t *s, DWORD *value)
{
    wchar_t *end; unsigned __int64 n;
    if (!*s || *s < L'0' || *s > L'9') return FALSE;
    n = _wcstoui64(s, &end, 10);
    if (*end || n > 0xffffffffu) return FALSE;
    *value = (DWORD)n; return TRUE;
}

static int list_command(int argc, wchar_t **argv)
{
    BYTE *data = NULL, digest[32]; DWORD size, cursor, limit, end, i;
    Catalog c = {0}; int result = 1;
    if (argc != 5 || !unsigned_argument(argv[3], &cursor) ||
        !unsigned_argument(argv[4], &limit) || !limit || limit > 256) return 64;
    if (!compat_runtime_win32_read_all(argv[2], REG_MAX_BYTES, &data, &size) || !catalog_read(&c, data, size) ||
        cursor > c.row_count || !image_hash(data, size, digest)) goto done;
    printf("HIVE\t"); hexout(digest, 32); printf("\t%s\n", c.shcc ? "SHCC" : "CREG");
    end = c.row_count - cursor < limit ? c.row_count : cursor + limit;
    for (i = cursor; i < end; ++i) {
        RegRow *r = &c.rows[i]; RegKey *key = &c.keys[r->key];
        printf("ROW\t%lu\t%lu\t", (unsigned long)r->id, (unsigned long)r->type);
        hexout(key->path, key->path_size); putchar('\t');
        hexout(data + r->name, r->name_size); putchar('\t');
        hexout(data + r->value, r->value_size); putchar('\n');
    }
    if (end == c.row_count) printf("NEXT\tEND\n");
    else printf("NEXT\t%lu\n", (unsigned long)end);
    if (!ferror(stdout)) result = 0;
done:
    catalog_drop(&c); lib_release(data);
    if (result) fwprintf(stderr, L"REG: cannot enumerate input\n");
    return result;
}
