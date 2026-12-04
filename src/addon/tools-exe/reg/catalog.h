/* Catalogs contain references into an immutable input image. */
typedef struct {
    DWORD id, type, key, name, name_size, value, value_size;
} RegRow;
typedef struct {
    DWORD number, entry, navigation;
    BYTE *path;
    DWORD path_size;
} RegKey;
typedef struct {
    const BYTE *data;
    DWORD size;
    RegKey *keys;
    DWORD key_count, key_capacity;
    RegRow *rows;
    DWORD row_count, row_capacity;
    BOOL shcc;
} Catalog;

static void catalog_drop(Catalog *c)
{
    DWORD i;
    for (i = 0; i < c->key_count; ++i) free(c->keys[i].path);
    free(c->keys); free(c->rows); memset(c, 0, sizeof(*c));
}

static BOOL add_key(Catalog *c, DWORD number, DWORD entry, DWORD *index)
{
    RegKey *q;
    if (c->key_count == c->key_capacity) {
        DWORD cap = c->key_capacity ? c->key_capacity * 2 : 256;
        if (cap > 1048576 || !(q = realloc(c->keys, (size_t)cap * sizeof(*q)))) return FALSE;
        c->keys = q; c->key_capacity = cap;
    }
    *index = c->key_count++;
    memset(&c->keys[*index], 0, sizeof(c->keys[*index]));
    c->keys[*index].number = number; c->keys[*index].entry = entry;
    return TRUE;
}

static BOOL add_row(Catalog *c, DWORD id, DWORD type, DWORD key,
                    DWORD name, DWORD namesize, DWORD value, DWORD valuesize)
{
    RegRow *q, *r;
    if (c->row_count == c->row_capacity) {
        DWORD cap = c->row_capacity ? c->row_capacity * 2 : 256;
        if (cap > 1048576 || !(q = realloc(c->rows, (size_t)cap * sizeof(*q)))) return FALSE;
        c->rows = q; c->row_capacity = cap;
    }
    r = &c->rows[c->row_count++];
    r->id = id; r->type = type; r->key = key;
    r->name = name; r->name_size = namesize; r->value = value; r->value_size = valuesize;
    return TRUE;
}

static BOOL make_path(RegKey *key, const BYTE *parent, DWORD parent_size,
                      const BYTE *name, DWORD name_size)
{
    DWORD n = parent_size + (parent_size && name_size ? 1 : 0) + name_size;
    BYTE *p;
    if (n > 32767 || (name_size && memchr(name, 0, name_size))) return FALSE;
    p = malloc((size_t)n + 1);
    if (!p) return FALSE;
    if (parent_size) memcpy(p, parent, parent_size);
    if (parent_size && name_size) p[parent_size++] = '\\';
    if (name_size) memcpy(p + parent_size, name, name_size);
    p[n] = 0; key->path = p; key->path_size = n;
    return TRUE;
}

static DWORD table_slot(const RegKey *keys, const DWORD *table, DWORD mask, DWORD number)
{
    DWORD slot = (number * 2654435761u) & mask;
    while (table[slot] && keys[table[slot] - 1].number != number)
        slot = (slot + 1) & mask;
    return slot;
}

typedef struct { DWORD offset, parent, parent_key; } NavWork;

/* Win3.x registration strings hash an uppercased prefix of at most 39
 * encoded bytes; the accumulator wraps at 16 bits and bytes are signed. */
static BOOL shcc_bucket(const BYTE *text, DWORD size, DWORD hashes, DWORD *bucket)
{
    DWORD at = 0, n = size < 39 ? size : 39;
    WORD sum = 0;
    while (at < n) {
        char encoded[8]; wchar_t wide[2], upper[2]; BOOL used = FALSE;
        int width = 1, chars, bytes, i;
        if (registry_codepage == CP_UTF8) {
            if (text[at] >= 0xc2 && text[at] <= 0xdf) width = 2;
            else if (text[at] >= 0xe0 && text[at] <= 0xef) width = 3;
            else if (text[at] >= 0xf0 && text[at] <= 0xf4) width = 4;
            if ((DWORD)width > n - at) {
                while (at < n) sum = (WORD)(sum + (signed char)text[at++]);
                break;
            }
        } else if (IsDBCSLeadByteEx(registry_codepage, text[at]) && at + 1 < n) width = 2;
        chars = MultiByteToWideChar(registry_codepage, MB_ERR_INVALID_CHARS,
                                    (const char *)text + at, width, wide, 2);
        if (!chars) {
            /* A prefix may end in the first byte of a multibyte character. */
            if (width != 1 || !IsDBCSLeadByteEx(registry_codepage, text[at])) return FALSE;
            encoded[0] = (char)text[at]; bytes = 1;
        } else {
            if (LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE, wide, chars, upper, 2) != chars) return FALSE;
            bytes = WideCharToMultiByte(registry_codepage,
                                        registry_codepage == CP_UTF8 ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS,
                                        upper, chars, encoded, sizeof(encoded), NULL,
                                        registry_codepage == CP_UTF8 ? NULL : &used);
            if (!bytes || used || bytes != width) return FALSE;
        }
        for (i = 0; i < bytes; ++i) sum = (WORD)(sum + (signed char)encoded[i]);
        at += width;
    }
    *bucket = sum % hashes + 1; return TRUE;
}

static BOOL catalog_creg(Catalog *c)
{
    const BYTE *d = c->data; DWORD size = c->size;
    DWORD nav, at, blocks, block, end, entry, entrysize, index, value, k;
    DWORD *table = NULL, mask = 0, i, depth = 0, cap;
    BYTE *visited = NULL;
    NavWork *stack = NULL;
    BOOL ok = FALSE;
    if (size < 64 || memcmp(d, "CREG", 4) || u16(d + 4) || u16(d + 6) != 1 ||
        memcmp(d + 32, "RGKN", 4)) goto done;
    nav = u32(d + 36); at = u32(d + 8); blocks = u16(d + 16);
    if (nav < 60 || nav > size - 32 || at != 32 + nav ||
        !check(d, 32, 18) || !check(d + 32, nav, 16)) goto done;
    for (block = 0; block < blocks; ++block) {
        if (at > size - 32 || memcmp(d + at, "RGDB", 4)) goto done;
        end = u32(d + at + 4);
        if (end < 32 || end > size - at || u16(d + at + 14) != block ||
            !check(d + at, end, 12)) goto done;
        end += at;
        for (entry = at + 32; entry < end; entry += entrysize) {
            if (end - entry < 4) {
                for (i = entry; i < end; ++i) if (d[i]) goto done;
                break;
            }
            entrysize = u32(d + entry);
            if (!entrysize) {
                for (i = entry; i < end; ++i) if (d[i]) goto done;
                break;
            }
            if (entrysize < 8 || entrysize > end - entry) goto done;
            if (u16(d + entry + 4) == 65535) continue;
            if (entrysize < 20 || u16(d + entry + 12) > entrysize - 20) goto done;
            if (!add_key(c, (block << 16) | u16(d + entry + 4), entry, &index)) goto done;
            value = entry + 20 + u16(d + entry + 12);
            for (k = 0; k < u16(d + entry + 14); ++k) {
                DWORD namesize, valuesize;
                if (value > entry + entrysize || entry + entrysize - value < 12) goto done;
                namesize = u16(d + value + 8); valuesize = u16(d + value + 10);
                if (namesize + valuesize > entry + entrysize - value - 12) goto done;
                if (!add_row(c, value, u32(d + value), index, value + 12, namesize,
                             value + 12 + namesize, valuesize)) goto done;
                value += 12 + namesize + valuesize;
            }
        }
        at = end;
    }
    if (at != size) goto done;
    cap = 1;
    while (cap < c->key_count * 2 + 1) cap *= 2;
    mask = cap - 1; table = calloc(cap, sizeof(*table));
    visited = calloc(nav, 1); stack = calloc((size_t)c->key_count + 1, sizeof(*stack));
    if (!table || !visited || !stack) goto done;
    for (i = 0; i < c->key_count; ++i) {
        DWORD slot = table_slot(c->keys, table, mask, c->keys[i].number);
        if (table[slot]) goto done;
        table[slot] = i + 1;
    }
    stack[depth++] = (NavWork){u32(d + 40), 0xffffffffu, 0xffffffffu};
    while (depth) {
        NavWork work = stack[--depth];
        DWORD pos, number, slot, key = 0xffffffffu, child, sibling, next_parent;
        const BYTE *parent = NULL; DWORD parent_size = 0;
        if (work.offset < 32 || work.offset > nav - 28 || visited[work.offset]) goto done;
        visited[work.offset] = 1; pos = 32 + work.offset;
        if (u32(d + pos + 12) != work.parent) goto done;
        number = ((DWORD)u16(d + pos + 26) << 16) | u16(d + pos + 24);
        if (number != 0xffffffffu) {
            slot = table_slot(c->keys, table, mask, number);
            if (!table[slot]) goto done;
            key = table[slot] - 1;
            if (c->keys[key].navigation) goto done;
            c->keys[key].navigation = work.offset + 1;
            if (work.parent_key != 0xffffffffu) {
                parent = c->keys[work.parent_key].path;
                parent_size = c->keys[work.parent_key].path_size;
            }
            entry = c->keys[key].entry;
            if (!make_path(&c->keys[key], parent, parent_size, d + entry + 20,
                           work.parent == 0xffffffffu ? 0 : u16(d + entry + 12))) goto done;
        } else if (work.parent != 0xffffffffu) goto done;
        next_parent = key == 0xffffffffu ? work.parent_key : key;
        child = u32(d + pos + 16); sibling = u32(d + pos + 20);
        if (sibling != 0xffffffffu) {
            if (depth >= c->key_count + 1) goto done;
            stack[depth++] = (NavWork){sibling, work.parent, work.parent_key};
        }
        if (child != 0xffffffffu) {
            if (depth >= c->key_count + 1) goto done;
            stack[depth++] = (NavWork){child, work.offset, next_parent};
        }
    }
    for (i = 0; i < c->key_count; ++i) if (!c->keys[i].navigation) goto done;
    ok = TRUE;
done:
    free(stack); free(visited); free(table); return ok;
}

static BOOL catalog_shcc(Catalog *c)
{
    const BYTE *d = c->data; DWORD size = c->size;
    DWORD nt, count, strings, string_size, hashes, bucket, at, n, offset, i, depth = 0;
    BYTE *roles = NULL; DWORD *refs = NULL;
    NavWork *stack = NULL; BOOL ok = FALSE;
    if (size < 32 || memcmp(d, "SHCC3.10", 8) || u32(d + 8) != 32) goto done;
    nt = u32(d + 12); count = u32(d + 16); strings = u32(d + 20);
    string_size = u32(d + 24); hashes = u16(d + 28);
    if (nt != 32 || !hashes || count <= hashes + 1 || count > 8191 ||
        strings != nt + count * 8 || strings > size || string_size != size - strings ||
        string_size > 65535) goto done;
    roles = calloc(count, 1); refs = calloc(count, sizeof(*refs));
    stack = calloc(count, sizeof(*stack));
    if (!roles || !refs || !stack) goto done;
    roles[0] = 1;
    for (bucket = 1; bucket <= hashes; ++bucket) {
        roles[bucket] = 1; at = u16(d + nt + bucket * 8);
        while (at != bucket) {
            DWORD expected_bucket;
            if (at <= hashes || at >= count || roles[at]) goto done;
            roles[at] = 2; offset = u16(d + nt + at * 8 + 6); n = u16(d + nt + at * 8 + 4);
            if (offset < 2 || offset > string_size || n > string_size - offset ||
                u16(d + strings + offset - 2) != at * 2 + 1 ||
                memchr(d + strings + offset, 0, n)) goto done;
            if (!shcc_bucket(d + strings + offset, n, hashes, &expected_bucket) ||
                expected_bucket != bucket) goto done;
            at = u16(d + nt + at * 8);
        }
    }
    {
        DWORD root_key, root_value = u16(d + nt + 6);
        if (!add_key(c, 0, nt, &root_key) || !make_path(&c->keys[root_key], NULL, 0, NULL, 0)) goto done;
        if (root_value) {
            if (root_value >= count || roles[root_value] != 2) goto done;
            ++refs[root_value];
            if (!add_row(c, 0, 1, root_key, 0, 0,
                         strings + u16(d + nt + root_value * 8 + 6),
                         u16(d + nt + root_value * 8 + 4))) goto done;
        }
        at = u16(d + nt + 2);
        if (at) stack[depth++] = (NavWork){at, 0, root_key};
    }
    while (depth) {
        NavWork work = stack[--depth]; DWORD kn, vn, idx, sibling, child, nameoff, namesize;
        const BYTE *parent = NULL; DWORD parent_size = 0;
        at = work.offset;
        if (at <= hashes || at >= count || roles[at]) goto done;
        roles[at] = 3;
        kn = u16(d + nt + at * 8 + 4); vn = u16(d + nt + at * 8 + 6);
        if (kn >= count || roles[kn] != 2 || (vn && (vn >= count || roles[vn] != 2))) goto done;
        ++refs[kn]; if (vn) ++refs[vn];
        nameoff = strings + u16(d + nt + kn * 8 + 6);
        namesize = u16(d + nt + kn * 8 + 4);
        if (!add_key(c, at, nt + at * 8, &idx)) goto done;
        if (work.parent_key != 0xffffffffu) {
            parent = c->keys[work.parent_key].path;
            parent_size = c->keys[work.parent_key].path_size;
        }
        if (!make_path(&c->keys[idx], parent, parent_size, d + nameoff, namesize)) goto done;
        if (vn && !add_row(c, at, 1, idx, 0, 0,
                           strings + u16(d + nt + vn * 8 + 6),
                           u16(d + nt + vn * 8 + 4))) goto done;
        sibling = u16(d + nt + at * 8); child = u16(d + nt + at * 8 + 2);
        if (sibling) {
            if (depth >= count) goto done;
            stack[depth++] = (NavWork){sibling, 0, work.parent_key};
        }
        if (child) {
            if (depth >= count) goto done;
            stack[depth++] = (NavWork){child, 0, idx};
        }
    }
    for (i = hashes + 1; i < count; ++i)
        if (roles[i] == 2 && refs[i] != u16(d + nt + i * 8 + 2)) goto done;
    at = u16(d + 30);
    while (at) {
        if (at <= hashes || at >= count || roles[at]) goto done;
        roles[at] = 4; at = u16(d + nt + at * 8);
    }
    for (i = hashes + 1; i < count; ++i) if (!roles[i]) goto done;
    c->shcc = TRUE; ok = TRUE;
done:
    free(stack); free(refs); free(roles); return ok;
}

static BOOL catalog_read(Catalog *c, const BYTE *data, DWORD size)
{
    memset(c, 0, sizeof(*c)); c->data = data; c->size = size;
    if ((size >= 4 && !memcmp(data, "CREG", 4) && catalog_creg(c)) ||
        (size >= 8 && !memcmp(data, "SHCC3.10", 8) && catalog_shcc(c))) return TRUE;
    catalog_drop(c); return FALSE;
}
