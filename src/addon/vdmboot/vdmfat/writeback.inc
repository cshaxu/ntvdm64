static HANDLE make_relative(HANDLE parent, WCHAR *leaf, BOOL isdir)
{
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK io;
    UNICODE_STRING name;
    name.Buffer = leaf;
    name.Length = name.MaximumLength = (USHORT)(wcslen(leaf) * 2);
    InitializeObjectAttributes(&oa, &name, OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE, parent, NULL);
    HANDLE child;
    typedef NTSTATUS(NTAPI * CREATE)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, PLARGE_INTEGER, ULONG,
                                     ULONG, ULONG, ULONG, PVOID, ULONG);
    CREATE fn = (CREATE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtCreateFile");

    if (!fn || (fn(&child, GENERIC_WRITE | GENERIC_READ | SYNCHRONIZE, &oa, &io, NULL, FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ,
                   FILE_CREATE, (isdir ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE) | FILE_SYNCHRONOUS_IO_NONALERT,
                   NULL, 0)) < 0)
    {
        return INVALID_HANDLE_VALUE;
    }
    return child;
}
static LEAF *prior(INDEX *m, LEAF *f, unsigned i)
{
    if (i < m->count && !wcscmp(m->files[i].path, f->path))
        return m->files + i;
    unsigned owner = m->owner[f->first];
    if (owner && !wcscmp(m->files[owner].path, f->path))
        return m->files + owner;
    for (unsigned k = 1; k < m->count; k++)
        if (!_wcsicmp(m->files[k].path, f->path))
            return m->files + k;
    return NULL;
}
/* Validate the scanned object through the very handle that will mutate it. */
static BOOL identity(HANDLE h, LEAF *f, BOOL capture)
{
    BY_HANDLE_FILE_INFORMATION a;
    if (!GetFileInformationByHandle(h, &a) || (!f->folder && a.nNumberOfLinks != 1))
        return FALSE;
    LARGE_INTEGER id;
    id.LowPart = a.nFileIndexLow;
    id.HighPart = a.nFileIndexHigh;
    if (capture)
    {
        f->id = id;
        f->modified = a.ftLastWriteTime;
        return TRUE;
    }
    return f->id.QuadPart == id.QuadPart &&
           (f->folder || (!a.nFileSizeHigh && a.nFileSizeLow == f->size &&
                          !CompareFileTime(&a.ftLastWriteTime, &f->modified)));
}
static HANDLE edit(DISK *d, LEAF *f, DWORD access)
{
    /* DOS can flush data sectors after marking a file read-only. Keep the
       checked object pinned and restore its attributes before writing. */
    BOOL readonly = access == GENERIC_WRITE && (f->attrs & FILE_ATTRIBUTE_READONLY);
    HANDLE h = open_entry(d->root, f->path, (readonly ? FILE_WRITE_ATTRIBUTES : access) | FILE_READ_ATTRIBUTES,
                          f->folder, readonly ? FILE_SHARE_READ | FILE_SHARE_WRITE : FILE_SHARE_READ);
    if (h != INVALID_HANDLE_VALUE && !identity(h, f, FALSE))
    {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }
    if (readonly && h != INVALID_HANDLE_VALUE)
    {
        FILE_BASIC_INFO info = {0};
        info.FileAttributes = f->attrs & ~FILE_ATTRIBUTE_READONLY;
        if (!info.FileAttributes)
            info.FileAttributes = FILE_ATTRIBUTE_NORMAL;
        HANDLE data = INVALID_HANDLE_VALUE;
        if (SetFileInformationByHandle(h, FileBasicInfo, &info, sizeof info))
        {
            data = ReOpenFile(h, access, FILE_SHARE_READ, 0);
            info.FileAttributes = f->attrs;
            if (!SetFileInformationByHandle(h, FileBasicInfo, &info, sizeof info) && data != INVALID_HANDLE_VALUE)
            {
                CloseHandle(data);
                data = INVALID_HANDLE_VALUE;
            }
        }
        CloseHandle(h);
        return data;
    }
    return h;
}
static BOOL retire(DISK *d, LEAF *old, LEAF *newname)
{
    HANDLE h = edit(d, old, DELETE);
    if (h == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }
    BOOL ok;
    if (newname)
    {
        BYTE storage[sizeof(FILE_RENAME_INFO) + MAX_PATH * sizeof(WCHAR)] = {0};
        FILE_RENAME_INFO *r = (void *)storage;
        r->RootDirectory = d->root;
        r->FileNameLength = (DWORD)(wcslen(newname->path) * sizeof(WCHAR));
        wcscpy(r->FileName, newname->path);
        typedef NTSTATUS(NTAPI * SETINFO)(HANDLE, PIO_STATUS_BLOCK, void *, ULONG, FILE_INFORMATION_CLASS);
        SETINFO set = (SETINFO)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSetInformationFile");
        IO_STATUS_BLOCK io;
        ok = set && set(h, &io, r, sizeof storage, (FILE_INFORMATION_CLASS)10) >= 0;
    }
    else
    {
        FILE_DISPOSITION_INFO_EX info = {FILE_DISPOSITION_FLAG_DELETE};
        if (old->attrs & FILE_ATTRIBUTE_READONLY)
            info.Flags |= FILE_DISPOSITION_FLAG_IGNORE_READONLY_ATTRIBUTE;
        ok = SetFileInformationByHandle(h, FileDispositionInfoEx, &info, sizeof info);
    }
    CloseHandle(h);
    return ok;
}
static BOOL move_entry(DISK *d, LEAF *old, LEAF *to)
{
    if (!retire(d, old, to))
        return FALSE;
    if (old->folder)
    {
        size_t len = wcslen(old->path);
        for (unsigned i = 1; i < d->live->count; i++)
        {
            WCHAR *path = d->live->files[i].path;
            if (!_wcsnicmp(path, old->path, len) && path[len] == L'\\')
            {
                size_t tail = wcslen(path + len) + 1, prefix = wcslen(to->path);
                if (prefix + tail > MAX_PATH)
                    return FALSE;
                wmemmove(path + prefix, path + len, tail);
                wmemcpy(path, to->path, prefix);
            }
        }
    }
    wcscpy(old->path, to->path);
    return TRUE;
}
static BOOL metadata(HANDLE h, LEAF *f, BOOL attributes)
{
    FILE_BASIC_INFO info = {0};
    if (attributes)
        info.FileAttributes = f->attrs ? f->attrs : FILE_ATTRIBUTE_NORMAL;
    if (f->date)
    {
        FILETIME local, utc;
        if (!DosDateTimeToFileTime(f->date, f->time, &local) || !LocalFileTimeToFileTime(&local, &utc))
            return FALSE;
        memcpy(&info.LastWriteTime, &utc, sizeof utc);
    }
    return SetFileInformationByHandle(h, FileBasicInfo, &info, sizeof info);
}
static BOOL update(DISK *d, LEAF *f, LEAF *old)
{
    if (old && old->folder != f->folder)
        return FALSE;
    BOOL resize = !f->folder && (!old || old->size != f->size);
    BOOL attrs = !old || old->attrs != f->attrs;
    if (old && !resize && !attrs && old->date == f->date && old->time == f->time)
    {
        f->id = old->id;
        f->modified = old->modified;
        return TRUE;
    }
    HANDLE h = old ? edit(d, old, resize ? GENERIC_WRITE : FILE_WRITE_ATTRIBUTES)
                   : make_relative(d->root, f->path, f->folder);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    BOOL ok = !resize || (SetFilePointer(h, f->size, NULL, FILE_BEGIN) == f->size && SetEndOfFile(h));
    ok = ok && metadata(h, f, attrs) && (!resize || FlushFileBuffers(h)) && identity(h, f, TRUE);
    CloseHandle(h);
    return ok;
}
static BOOL project(DISK *d)
{
    INDEX *m = d->next;
    m->count = 1;
    memset(m->owner, 0, sizeof m->owner);
    for (unsigned i = 0; i < fatsecs(d->base); i++)
    {
        /* A never-staged pair still has the links copied at mount. */
        if (!d->pages[PART + 1 + i] && !d->pages[PART + 1 + fatsecs(d->base) + i])
            continue;
        BYTE a[512], b[512];
        if (!fetch(d, PART + 1 + i, a) || !fetch(d, PART + 1 + fatsecs(d->base) + i, b) || memcmp(a, b, 512))
            return TRUE;
        for (unsigned k = 0; k < 256 && 256 * i + k < CLUSTERS; k++)
            d->links[256 * i + k] = u16(a + 2 * k);
    }
    if (!walk(d, 0, 0))
        return TRUE;
    /* DOS can reserve an unnamed allocation while copying other files.
       Keep its data pending. A lost old owner still blocks projection,
       and no unlinked allocation is valid at final synchronization. */
    d->unlinked = FALSE;
    for (unsigned cl = 2; cl < d->base->cluster_limit; cl++)
        if (d->links[cl] && !m->owner[cl])
        {
            if (d->live->owner[cl])
                return TRUE;
            d->unlinked = TRUE;
        }
    /* A retired file can be reused as another file's tail. Require all
       replacement sectors before renaming either participant. */
    for (unsigned i = 1; i < d->live->count; i++)
    {
        LEAF *old = d->live->files + i;
        unsigned cl = old->first, n = cl ? m->owner[cl] : 0;
        if (!n || m->files[n].first == cl)
            continue;
        if (old->folder || m->files[n].folder)
            return FALSE;
        unsigned spc = d->base->vbr[13];
        unsigned start = PART + datasector(d->base) + (cl - 2) * spc;
        for (unsigned j = 0; j < spc && (m->ordinal[cl] * spc + j) * 512 < m->files[n].size; j++)
            if (!d->pages[start + j])
                return TRUE;
    }
    for (unsigned i = 1; i < d->live->count; i++)
    {
        LEAF *old = d->live->files + i;
        if (prior(m, old, i))
            continue;
        /* A single directory update can replace several occupied names.
           Resolve the entire chain before moving anything, then work back
           from the free name. A partial update leaves the volume unstable. */
        WORD chain[NFILES];
        unsigned depth = 0;
        while (old)
        {
            unsigned n = old->first ? m->owner[old->first] : 0;
            LEAF *to = m->files + n;
            if (!n || to->first != old->first || (!old->folder && to->folder))
            {
                if (depth)
                {
                    /* A newly decoded directory reusing a file cluster
                       is created by update(), never by renaming the file. */
                    if (old->folder || !retire(d, old, NULL))
                        return FALSE;
                    old->path[0] = 0;
                }
                break;
            }
            if (to->folder != old->folder || (depth && old->folder))
                return FALSE;
            if (depth >= d->live->count || !_wcsicmp(old->path, to->path))
                return TRUE;
            chain[depth++] = (WORD)(old - d->live->files);
            old = prior(d->live, to, n);
        }
        while (depth)
        {
            old = d->live->files + chain[--depth];
            if (!move_entry(d, old, m->files + m->owner[old->first]))
                return FALSE;
        }
    }
    for (unsigned i = d->live->count; --i;)
    {
        LEAF *old = d->live->files + i;
        if (old->path[0] && !prior(m, old, i) && !retire(d, old, NULL))
            return FALSE;
    }
    for (unsigned i = 1; i < m->count; i++)
    {
        LEAF *f = m->files + i;
        if (!update(d, f, prior(d->live, f, i)))
            return FALSE;
    }
    /* Directory sectors remain cached after projection. Release them
       when RD frees their chain so the next owner gets ordinary writes. */
    for (unsigned cl = 2; cl < d->base->cluster_limit; cl++)
    {
        unsigned old = d->live->owner[cl];
        if (!old || m->owner[cl] || !d->live->files[old].folder)
            continue;
        unsigned spc = d->base->vbr[13], start = PART + datasector(d->base) + (cl - 2) * spc;
        for (unsigned i = start; i < start + spc; i++)
        {
            free(d->pages[i]);
            d->pages[i] = NULL;
        }
    }
    d->next = d->live;
    d->live = m;
    d->unstable = FALSE;
    return TRUE;
}
/* Setup can create and remove a temporary file entirely in the DOS
   directory cache. Only at final sync may two newer, matching FAT writes
   establish that its data belongs to free space. */
static BOOL confirmed_free(DISK *d, unsigned cl, PAGE *page)
{
    unsigned j = PART + 1 + cl / 256;
    PAGE *a = d->pages[j], *b = d->pages[j + fatsecs(d->base)];
    return a && b && a->order > page->order && b->order > page->order;
}
/* Commit full sectors together only within this sync. Partial sectors
   retain their uncommitted suffix and use the ordinary tail handling. */
static BOOL write_run(DISK *d, unsigned j, unsigned n, DWORD off, DWORD len)
{
    LEAF *f = d->live->files + n;
    BYTE bytes[BATCH_SECTORS * 512];
    memcpy(bytes, d->pages[j]->bytes, len);
    while (len % 512 == 0 && len < sizeof bytes && f->size - off >= len + 512)
    {
        unsigned next = j + len / 512;
        if (!follows(d, next, n, off + len) || !d->pages[next] || d->pages[next]->written)
            break;
        memcpy(bytes + len, d->pages[next]->bytes, 512);
        len += 512;
    }
    HANDLE h = edit(d, f, GENERIC_WRITE);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD done;
    BOOL ok = SetFilePointer(h, off, NULL, FILE_BEGIN) == off && WriteFile(h, bytes, len, &done, NULL) &&
              done == len && metadata(h, f, FALSE) && FlushFileBuffers(h) && identity(h, f, TRUE);
    CloseHandle(h);
    if (!ok)
        return FALSE;
    for (unsigned i = 1; i < len / 512; ++i)
    {
        free(d->pages[j + i]);
        d->pages[j + i] = NULL;
    }
    return TRUE;
}

static BOOL sync(DISK *d, BOOL final)
{
    BOOL changed = d->unstable;
    if (changed && !project(d))
        return FALSE;
    if (d->unstable)
        return !final;
    BOOL settled = !d->unlinked;
    /* Preserve LBA runs when a directory update releases many pages. */
    unsigned kept = 0;
    for (unsigned i = 0; i < d->count; ++i)
    {
        unsigned j = d->pending[i], cl = cluster(d, j), n = d->live->owner[cl];
        LEAF *f = d->live->files + n;
        PAGE *page = d->pages[j];
        if (page && ((page->written && (!n || f->folder)) ||
                     (!n && !d->links[cl] && page->allocated)))
        {
            free(page);
            page = d->pages[j] = NULL;
        }
        if (!page)
            continue;
        page->allocated = d->links[cl] != 0;
        if (!n)
        {
            if (final && (page->allocated || !confirmed_free(d, cl, page)))
                settled = FALSE;
            d->pending[kept++] = j;
            continue;
        }
        if (!f->folder)
        {
            DWORD off = file_offset(d, j);
            /* Win9x may pad the last cluster. Only the final directory
               size settles its slack. Never discard an extra cluster. */
            DWORD len = off < f->size ? min(512, f->size - off) : 0;
            if (!len)
            {
                if (d->links[cl] < 0xfff8 || f->size <= d->live->ordinal[cl] * d->base->vbr[13] * 512u)
                    settled = FALSE;
                page->written = 0;
                d->pending[kept++] = j;
                continue;
            }
            /* After projection next holds the preceding map. A saved prefix
               is valid only for the same file and offset. */
            if (changed && page->written &&
                (d->next->ordinal[cl] != d->live->ordinal[cl] ||
                 d->next->files[d->next->owner[cl]].id.QuadPart != f->id.QuadPart))
                page->written = 0;
            if (page->written != len && !write_run(d, j, n, off, len))
            {
                memmove(d->pending + kept, d->pending + i, (d->count - i) * sizeof *d->pending);
                d->count -= i - kept;
                return FALSE;
            }
            /* Directory writes may describe an earlier EOF until DOS closes
               the file. Keep the uncommitted tail across unrelated updates. */
            static const BYTE zeros[512] = {0};
            if (memcmp(page->bytes + len, zeros, 512 - len))
            {
                page->written = (WORD)len;
                d->pending[kept++] = j;
                continue;
            }
            free(page);
            d->pages[j] = NULL;
        }
    }
    d->count = kept;
    /* Keep the readable tails intact if any other page prevents a flush. */
    if (!final || !settled)
        return !final;
    while (d->count)
    {
        unsigned j = d->pending[--d->count];
        free(d->pages[j]);
        d->pages[j] = NULL;
    }
    return TRUE;
}
static void index_volume(DISK *d, VOLUME *v, HANDLE h)
{
    d->root = h;
    d->base = v;
    d->next = d->maps + 1;
    d->live = d->maps;
    INDEX *m = d->live;
    m->count = v->node_count;
    for (unsigned i = 1; i < m->count; i++)
    {
        LEAF *f = m->files + i;
        NODE *a = v->nodes + i;
        wcscpy(f->path, a->path);
        f->parent = (WORD)a->parent;
        memcpy(f->alias, a->name, sizeof f->alias);
        f->folder = !!(a->attrs & 16);
        f->size = a->size;
        f->date = a->date;
        f->time = a->time;
        f->attrs = (BYTE)(a->attrs & 0x27);
        f->id = a->id;
        f->modified = a->modified;
        f->first = a->first;
    }
    memcpy(d->links, v->fat, sizeof d->links);
    memcpy(m->owner, v->owner, sizeof m->owner);
    memcpy(m->ordinal, v->ordinal, sizeof m->ordinal);
}
