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
} PAGE;
typedef struct
{
    VOLUME *base;
    HANDLE root;
    PAGE *pages[PART + TOTAL];
    unsigned pending[PART + TOTAL], count;
    WORD links[CLUSTERS];
    INDEX maps[2], *live, *next;
    BOOL unstable, failed;

} DISK;
static unsigned cluster(DISK *d, unsigned lba)
{
    return lba < PART + datasector(d->base) ? 0 : (lba - PART - datasector(d->base)) / d->base->vbr[13] + 2;
}
static BOOL fetch(DISK *d, unsigned j, BYTE *b)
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
    unsigned off =
        (d->live->ordinal[cl] * d->base->vbr[13] + (j - PART - datasector(d->base)) % d->base->vbr[13]) * 512;
    memset(b, 0, 512);
    if (off >= f->size)
        return TRUE;
    HANDLE h = open_relative(d->root, f->path, GENERIC_READ);
    DWORD got;
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD size = min(512, f->size - off);
    BOOL ok = SetFilePointer(h, off, 0, FILE_BEGIN) == off && ReadFile(h, b, size, &got, 0) && got == size;
    CloseHandle(h);
    return ok;
}
static BOOL stage(DISK *d, unsigned j, BYTE *b)
{
    unsigned cl = cluster(d, j);
    if (j <= PART || cl >= d->base->cluster_limit)
        return FALSE;
    if (!d->pages[j])
    {
        if (!(d->pages[j] = malloc(sizeof(PAGE))))
            return FALSE;
        if (j >= PART + datasector(d->base))
            d->pending[d->count++] = j;
    }
    d->pages[j]->written = 0;
    memcpy(d->pages[j]->bytes, b, 512);
    unsigned n = d->live->owner[cl];
    if (!cl || (n && d->live->files[n].folder))
        d->unstable = TRUE;
    return TRUE;
}
