typedef struct {
    DWORD row, type, size;
    BYTE *bytes;
} RegChange;
typedef struct {
    RegChange *items;
    DWORD count, capacity;
    DWORD *by_row;
} RegBatch;

static void batch_drop(RegBatch *batch)
{
    DWORD i;
    for (i = 0; i < batch->count; ++i) free(batch->items[i].bytes);
    free(batch->items); free(batch->by_row); memset(batch, 0, sizeof(*batch));
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static BOOL unhex(const char *s, BYTE **result, DWORD *size)
{
    size_t n = strlen(s), i; BYTE *p;
    if ((n & 1) || n > 131070 || !(p = malloc(n / 2 + 1))) return FALSE;
    for (i = 0; i < n; i += 2) {
        int a = hex_digit(s[i]), b = hex_digit(s[i + 1]);
        if (a < 0 || b < 0) { free(p); return FALSE; }
        p[i / 2] = (BYTE)((a << 4) | b);
    }
    *result = p; *size = (DWORD)(n / 2); return TRUE;
}

static BOOL decimal(const char *s, DWORD *value)
{
    unsigned __int64 n = 0;
    if (!*s) return FALSE;
    while (*s) {
        if (*s < '0' || *s > '9') return FALSE;
        n = n * 10 + (unsigned)(*s++ - '0');
        if (n > 0xffffffffu) return FALSE;
    }
    *value = (DWORD)n; return TRUE;
}

static BOOL batch_parse(RegBatch *batch, const Catalog *c, BYTE *bytes, DWORD size,
                        const BYTE digest[32])
{
    DWORD *table = NULL, cap = 1, mask, i, line_number = 0;
    char *line = (char *)bytes, *end = (char *)bytes + size;
    BOOL ok = FALSE;
    if (memchr(bytes, 0, size)) return FALSE;
    bytes[size] = 0;
    while (cap < c->row_count * 2 + 1) cap *= 2;
    mask = cap - 1; table = calloc(cap, sizeof(*table));
    batch->by_row = calloc(c->row_count ? c->row_count : 1, sizeof(*batch->by_row));
    if (!table || !batch->by_row) goto done;
    for (i = 0; i < c->row_count; ++i) {
        DWORD slot = (c->rows[i].id * 2654435761u) & mask;
        while (table[slot]) {
            if (c->rows[table[slot] - 1].id == c->rows[i].id) goto done;
            slot = (slot + 1) & mask;
        }
        table[slot] = i + 1;
    }
    while (line < end) {
        char *next = memchr(line, '\n', (size_t)(end - line)), *parts[6], *s;
        BYTE *old = NULL, *fresh = NULL; DWORD oldsize, freshsize, id, type, newtype, row, slot, j;
        if (!next) goto done;
        *next++ = 0;
        s = line + strlen(line);
        if (s > line && s[-1] == '\r') *--s = 0;
        if (!line_number++) {
            BYTE *expected = NULL; DWORD expected_size = 0; BOOL matches;
            if (strncmp(line, "HIVE\t", 5) || !unhex(line + 5, &expected, &expected_size)) goto done;
            matches = expected_size == 32 && !memcmp(expected, digest, 32); free(expected);
            if (!matches) goto done;
            line = next; continue;
        }
        parts[0] = line;
        for (j = 1; j < 6; ++j) {
            s = strchr(parts[j - 1], '\t'); if (!s) goto done;
            *s = 0; parts[j] = s + 1;
        }
        if (strchr(parts[5], '\t') || strcmp(parts[0], "SET") ||
            !decimal(parts[1], &id) || !decimal(parts[2], &type) ||
            !decimal(parts[3], &newtype) ||
            !unhex(parts[4], &old, &oldsize) || !unhex(parts[5], &fresh, &freshsize)) {
            free(old); free(fresh); goto done;
        }
        slot = (id * 2654435761u) & mask;
        while (table[slot] && c->rows[table[slot] - 1].id != id) slot = (slot + 1) & mask;
        if (!table[slot]) { free(old); free(fresh); goto done; }
        row = table[slot] - 1;
        if (batch->by_row[row] || type != c->rows[row].type || (c->shcc && newtype != 1) ||
            oldsize != c->rows[row].value_size ||
            memcmp(old, c->data + c->rows[row].value, oldsize)) {
            free(old); free(fresh); goto done;
        }
        free(old);
        if (batch->count == batch->capacity) {
            DWORD newcap = batch->capacity ? batch->capacity * 2 : 64;
            RegChange *q;
            if (newcap > c->row_count || !(q = realloc(batch->items, (size_t)newcap * sizeof(*q)))) {
                if (newcap > c->row_count && batch->count < c->row_count)
                    q = realloc(batch->items, (size_t)(newcap = c->row_count) * sizeof(*q));
                else q = NULL;
                if (!q) { free(fresh); goto done; }
            }
            batch->items = q; batch->capacity = newcap;
        }
        batch->items[batch->count] = (RegChange){row, newtype, freshsize, fresh};
        batch->by_row[row] = ++batch->count;
        line = next;
    }
    ok = line_number != 0;
done:
    free(table); return ok;
}

static BOOL batch_creg(const Catalog *c, const RegBatch *batch, Buffer *out)
{
    const BYTE *d = c->data; DWORD at = u32(d + 8), block, row = 0, changed = 0;
    DWORD blocks = u16(d + 16); Buffer blockout = {0}, key = {0};
    BOOL ok = FALSE; BYTE zeros[4] = {0};
    if (!append(out, d, at)) goto done;
    for (block = 0; block < blocks; ++block) {
        DWORD blocksize = u32(d + at + 4), end = at + blocksize, entry = at + 32;
        DWORD block_changes = 0, used, newsize, freebytes = 0, trailing_free = 0, trailing_start = 0;
        drop(&blockout);
        if (!append(&blockout, d + at, 32)) goto done;
        while (entry < end) {
            DWORD entrysize, value, k, key_changes = 0, oldused;
            if (end - entry < 4) break;
            entrysize = u32(d + entry);
            if (!entrysize) break;
            if (u16(d + entry + 4) == 65535) {
                trailing_start = blockout.n; trailing_free = entrysize;
                if (!append(&blockout, d + entry, entrysize)) goto done;
                freebytes += entrysize;
                entry += entrysize; continue;
            }
            trailing_free = 0;
            drop(&key);
            value = entry + 20 + u16(d + entry + 12);
            if (!append(&key, d + entry, value - entry)) goto done;
            for (k = 0; k < u16(d + entry + 14); ++k, ++row) {
                DWORD namesize = u16(d + value + 8), valuesize = u16(d + value + 10);
                DWORD start = key.n, change_index;
                if (row >= c->row_count || c->rows[row].id != value) goto done;
                change_index = batch->by_row[row];
                if (!append(&key, d + value, 12 + namesize)) goto done;
                if (change_index) {
                    const RegChange *change = &batch->items[change_index - 1];
                    if (change->size > 65535 || !append(&key, change->bytes, change->size)) goto done;
                    p32(key.p + start, change->type);
                    p16(key.p + start + 10, change->size);
                    if (change->type != u32(d + value) || change->size != valuesize ||
                        memcmp(change->bytes, d + value + 12 + namesize, valuesize))
                        ++key_changes;
                } else if (!append(&key, d + value + 12 + namesize, valuesize)) goto done;
                value += 12 + namesize + valuesize;
            }
            oldused = value - entry;
            if (!key_changes) {
                if (!append(&blockout, d + entry, entrysize)) goto done;
            } else {
                DWORD newused = key.n;
                if (!append(&key, d + value, entry + entrysize - value)) goto done;
                p32(key.p, key.n);
                if (u32(d + entry + 8) == oldused) p32(key.p + 8, newused);
                if (!append(&blockout, key.p, key.n)) goto done;
                block_changes += key_changes;
            }
            entry += entrysize;
        }
        if (!block_changes) {
            if (!append(out, d + at, blocksize)) goto done;
        } else {
            used = blockout.n;
            /* Reuse a trailing free entry before expanding the block. */
            if (used > blocksize && trailing_free) {
                DWORD needed = used - blocksize;
                DWORD take = needed < trailing_free ? needed : trailing_free;
                if (trailing_free - take < 12) take = trailing_free;
                blockout.n -= take; freebytes -= take; trailing_free -= take;
                if (trailing_free) p32(blockout.p + trailing_start, trailing_free);
                used = blockout.n;
            }
            newsize = used > blocksize ? (used + 4095u) & ~4095u : blocksize;
            if (newsize > 65536 || newsize < used) goto done;
            while (blockout.n < newsize)
                if (!append(&blockout, zeros, newsize - blockout.n > 4 ? 4 : newsize - blockout.n)) goto done;
            if (trailing_free && newsize > used)
                p32(blockout.p + trailing_start, trailing_free + newsize - used);
            freebytes += newsize - used;
            p32(blockout.p + 4, newsize); p32(blockout.p + 8, freebytes);
            if (u32(blockout.p + 16) != 0xffffffffu) p32(blockout.p + 16, newsize - freebytes);
            checksum(blockout.p, newsize, 12, 28);
            if (!append(out, blockout.p, newsize)) goto done;
            changed += block_changes;
        }
        at = end;
    }
    if (row != c->row_count || (!changed && (out->n != c->size || memcmp(out->p, d, c->size)))) goto done;
    ok = TRUE;
done:
    drop(&blockout); drop(&key); return ok;
}

static BOOL shcc_unlink(Buffer *out, DWORD node)
{
    DWORD hashes = u16(out->p + 28), bucket;
    for (bucket = 1; bucket <= hashes; ++bucket) {
        DWORD prev = bucket, at = u16(out->p + 32 + prev * 8), steps = 0;
        while (at != bucket) {
            if (++steps > u32(out->p + 16)) return FALSE;
            if (at == node) {
                p16(out->p + 32 + prev * 8, u16(out->p + 32 + at * 8)); return TRUE;
            }
            prev = at; at = u16(out->p + 32 + at * 8);
        }
    }
    return FALSE;
}

static BOOL shcc_compact(Buffer *out)
{
    DWORD strings = u32(out->p + 20), hashes = u16(out->p + 28), bucket;
    Buffer packed = {0}; BOOL ok = FALSE;
    for (bucket = 1; bucket <= hashes; ++bucket) {
        DWORD at = u16(out->p + 32 + bucket * 8), steps = 0;
        while (at != bucket) {
            DWORD off = u16(out->p + 32 + at * 8 + 6), n = u16(out->p + 32 + at * 8 + 4);
            BYTE owner[2];
            if (++steps > u32(out->p + 16) || off < 2 || off > out->n - strings ||
                n > out->n - strings - off || n > 65533 || packed.n > 65533 - n) goto done;
            p16(owner, at * 2 + 1);
            if (!append(&packed, owner, 2)) goto done;
            if (!append(&packed, out->p + strings + off, n)) goto done;
            p16(out->p + 32 + at * 8 + 6, packed.n - n);
            at = u16(out->p + 32 + at * 8);
        }
    }
    out->n = strings;
    if (!append(out, packed.p, packed.n)) goto done;
    p32(out->p + 24, packed.n); ok = TRUE;
done:
    drop(&packed); return ok;
}

static BOOL shcc_free_string(Buffer *out, DWORD node)
{
    DWORD refs = u16(out->p + 32 + node * 8 + 2);
    if (!refs) return FALSE;
    p16(out->p + 32 + node * 8 + 2, --refs);
    if (!refs) {
        if (!shcc_unlink(out, node)) return FALSE;
        memset(out->p + 32 + node * 8, 0, 8);
        p16(out->p + 32 + node * 8, u16(out->p + 30));
        p16(out->p + 30, node);
    }
    return TRUE;
}

static BOOL shcc_allocate(Buffer *out, DWORD *node)
{
    DWORD free_node = u16(out->p + 30), count = u32(out->p + 16), strings = u32(out->p + 20);
    BYTE zeros[8] = {0};
    if (free_node) {
        p16(out->p + 30, u16(out->p + 32 + free_node * 8));
        memset(out->p + 32 + free_node * 8, 0, 8); *node = free_node;
        return TRUE;
    }
    if (count >= 8191 || !append(out, zeros, 8)) return FALSE;
    memmove(out->p + strings + 8, out->p + strings, out->n - strings - 8);
    memset(out->p + strings, 0, 8);
    p32(out->p + 16, count + 1); p32(out->p + 20, strings + 8);
    *node = count; return TRUE;
}

static BOOL batch_shcc(const Catalog *c, const RegBatch *batch, Buffer *out)
{
    DWORD i, changes = 0;
    if (!append(out, c->data, c->size)) return FALSE;
    for (i = 0; i < batch->count; ++i) {
        const RegChange *change = &batch->items[i];
        const RegRow *row = &c->rows[change->row];
        DWORD node = row->id, old, refs, bucket, at, found = 0, strings;
        if (change->size == row->value_size &&
            !memcmp(change->bytes, c->data + row->value, change->size)) continue;
        if (change->size > 65535 || memchr(change->bytes, 0, change->size) ||
            !shcc_bucket(change->bytes, change->size, u16(out->p + 28), &bucket)) return FALSE;
        old = u16(out->p + 32 + node * 8 + 6);
        if (!old) return FALSE;
        if (!change->size) {
            p16(out->p + 32 + node * 8 + 6, 0);
            if (!shcc_free_string(out, old)) return FALSE;
            ++changes; continue;
        }
        at = u16(out->p + 32 + bucket * 8);
        while (at != bucket) {
            DWORD off = u16(out->p + 32 + at * 8 + 6), n = u16(out->p + 32 + at * 8 + 4);
            strings = u32(out->p + 20);
            if (n == change->size && !memcmp(out->p + strings + off, change->bytes, n)) {
                found = at; break;
            }
            at = u16(out->p + 32 + at * 8);
        }
        if (found) {
            refs = u16(out->p + 32 + found * 8 + 2);
            if (refs == 65535) return FALSE;
            p16(out->p + 32 + found * 8 + 2, refs + 1);
            p16(out->p + 32 + node * 8 + 6, found);
            if (!shcc_free_string(out, old)) return FALSE;
        } else {
            refs = u16(out->p + 32 + old * 8 + 2);
            if (!refs) return FALSE;
            if (refs == 1) {
                if (!shcc_unlink(out, old)) return FALSE;
                found = old;
            } else {
                if (!shcc_allocate(out, &found)) return FALSE;
                p16(out->p + 32 + found * 8 + 2, 1);
                p16(out->p + 32 + node * 8 + 6, found);
                if (!shcc_free_string(out, old)) return FALSE;
            }
            strings = u32(out->p + 20);
            if (change->size > 65533) return FALSE;
            if (out->n - strings > 65533 - change->size) {
                /* The node being replaced is not in a chain during compaction. */
                if (!shcc_compact(out)) return FALSE;
                strings = u32(out->p + 20);
                if (out->n - strings > 65533 - change->size) return FALSE;
            }
            {
                BYTE owner[2]; p16(owner, found * 2 + 1);
                if (!append(out, owner, 2)) return FALSE;
            }
            p16(out->p + 32 + found * 8 + 4, change->size);
            p16(out->p + 32 + found * 8 + 6, out->n - strings);
            if (!append(out, change->bytes, change->size)) return FALSE;
            p32(out->p + 24, out->n - strings);
            p16(out->p + 32 + found * 8, u16(out->p + 32 + bucket * 8));
            p16(out->p + 32 + bucket * 8, found);
        }
        ++changes;
    }
    if (changes) return shcc_compact(out);
    return out->n == c->size && !memcmp(out->p, c->data, c->size);
}

static int batch_command(int argc, wchar_t **argv)
{
    BYTE *data = NULL, *script = NULL, digest[32]; DWORD size, script_size, written;
    Catalog c = {0}, checked = {0}; RegBatch batch = {0}; Buffer out = {0};
    HANDLE file = INVALID_HANDLE_VALUE; BOOL created = FALSE; int result = 1;
    if (argc != 5) return 64;
    if (!read_all(argv[2], &data, &size) || !catalog_read(&c, data, size) ||
        !read_all(argv[4], &script, &script_size) || !image_hash(data, size, digest) ||
        !batch_parse(&batch, &c, script, script_size, digest)) goto done;
    if (!(c.shcc ? batch_shcc(&c, &batch, &out) : batch_creg(&c, &batch, &out)) ||
        !catalog_read(&checked, out.p, out.n)) goto done;
    file = CreateFileW(argv[3], GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) goto done;
    created = TRUE;
    if (!WriteFile(file, out.p, out.n, &written, NULL) || written != out.n ||
        !FlushFileBuffers(file)) goto done;
    printf("UPDATED\t%lu\n", (unsigned long)batch.count); result = 0;
done:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (created && result) DeleteFileW(argv[3]);
    drop(&out); batch_drop(&batch); catalog_drop(&checked); catalog_drop(&c);
    if (script) HeapFree(GetProcessHeap(), 0, script);
    if (data) HeapFree(GetProcessHeap(), 0, data);
    if (result) fwprintf(stderr, L"REG: batch rejected; input preserved\n");
    return result;
}
