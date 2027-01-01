typedef struct
{
    WCHAR path[MAX_PATH];
    DWORD size;
    WORD first, date, time, parent;
    char alias[11];
    BYTE attrs;
    LARGE_INTEGER id;
    FILETIME modified;
    BOOL folder;
} LEAF;
typedef struct
{
    unsigned count;
    LEAF files[NFILES];
    unsigned owner[CLUSTERS], ordinal[CLUSTERS];
} INDEX;
typedef struct
{
    BYTE bytes[512];
    WORD written;
    BYTE allocated;
    unsigned order;
} PAGE;
typedef struct
{
    VOLUME *base;
    HANDLE root;
    PAGE *pages[PART + TOTAL];
    unsigned pending[PART + TOTAL], count;
    WORD links[CLUSTERS];
    INDEX maps[2], *live, *next;
    BOOL unstable, failed, unlinked;
    unsigned order;
} DISK;
static unsigned cluster(DISK *d, unsigned lba)
{
    return lba < PART + datasector(d->base) ? 0 : (lba - PART - datasector(d->base)) / d->base->vbr[13] + 2;
}
enum { BATCH_SECTORS = 8 };
static unsigned file_offset(DISK *d, unsigned j)
{
    unsigned spc = d->base->vbr[13];
    return (d->live->ordinal[cluster(d, j)] * spc + (j - PART - datasector(d->base)) % spc) * 512;
}

/* Adjacent LBAs can belong to different files or fragmented chains. */
static BOOL follows(DISK *d, unsigned j, unsigned owner, DWORD offset)
{
    if (j >= PART + d->base->sectors)
        return FALSE;
    unsigned cl = cluster(d, j);
    return cl < d->base->cluster_limit && d->live->owner[cl] == owner && file_offset(d, j) == offset;
}

static BOOL fetch_run(DISK *d, unsigned j, BYTE *b, unsigned limit, unsigned *count)
{
    if (j >= PART + d->base->sectors)
        return FALSE;
    if (d->pages[j])
    {
        memcpy(b, d->pages[j]->bytes, 512);
        return TRUE;
    }
    unsigned cl = cluster(d, j);
    if (!cl)
        return layout_sector(d->base, j, b);
    /* The unallocated tail of the final cylinder may be read but has no FAT entry. */
    unsigned n = cl < d->base->cluster_limit ? d->live->owner[cl] : 0;
    if (!n)
    {
        memset(b, 0, 512);
        return TRUE;
    }
    LEAF *f = d->live->files + n;
    if (f->folder)
        return layout_sector(d->base, j, b);
    unsigned off = file_offset(d, j);
    while (*count < limit && off + *count * 512 < f->size &&
           follows(d, j + *count, n, off + *count * 512) && !d->pages[j + *count])
        ++*count;
    memset(b, 0, *count * 512);
    if (off >= f->size)
        return TRUE;
    HANDLE h = open_relative(d->root, f->path, GENERIC_READ);
    DWORD got;
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD size = min(*count * 512, f->size - off);
    BOOL ok = SetFilePointer(h, off, 0, FILE_BEGIN) == off && ReadFile(h, b, size, &got, 0) && got == size;
    CloseHandle(h);
    return ok;
}
static BOOL fetch(DISK *d, unsigned j, BYTE *b)
{
    unsigned count = 1;
    return fetch_run(d, j, b, 1, &count);
}
static BOOL stage(DISK *d, unsigned j, BYTE *b)
{
    unsigned cl = cluster(d, j);
    /* Setup writes boot code before installing IO.SYS. The directory
       loader regenerates this sector at mount and owns the volume geometry. */
    if (!j)
    {
        if (memcmp(b + 446, d->base->mbr + 446, 66))
            return FALSE;
        memcpy(d->base->mbr, b, 446);
        return TRUE;
    }
    if (j == PART)
    {
        if (memcmp(b + 11, d->base->vbr + 11, 25) || b[510] != 0x55 || b[511] != 0xaa)
            return FALSE;
        memcpy(d->base->vbr, b, 512);
        return TRUE;
    }
    if (j < PART || cl >= d->base->cluster_limit)
        return FALSE;
    if (!d->pages[j])
    {
        if (!(d->pages[j] = malloc(sizeof(PAGE))))
            return FALSE;
        if (j >= PART + datasector(d->base))
            d->pending[d->count++] = j;
    }
    d->pages[j]->written = 0;
    d->pages[j]->allocated = FALSE;
    d->pages[j]->order = ++d->order;
    memcpy(d->pages[j]->bytes, b, 512);
    unsigned n = d->live->owner[cl];
    if (!cl || (n && d->live->files[n].folder))
        d->unstable = TRUE;
    return TRUE;
}
