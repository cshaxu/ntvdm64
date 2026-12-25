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
    HANDLE h = open_entry(d->root, f->path, access | FILE_READ_ATTRIBUTES, f->folder, FILE_SHARE_READ);
    if (h != INVALID_HANDLE_VALUE && !identity(h, f, FALSE))
    {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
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
        r->FileNameLength = wcslen(newname->path) * sizeof(WCHAR);
        wcscpy(r->FileName, newname->path);
        typedef NTSTATUS(NTAPI * SETINFO)(HANDLE, PIO_STATUS_BLOCK, void *, ULONG, FILE_INFORMATION_CLASS);
        SETINFO set = (SETINFO)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSetInformationFile");
        IO_STATUS_BLOCK io;
        ok = set && set(h, &io, r, sizeof storage, (FILE_INFORMATION_CLASS)10) >= 0;
    }
    else
    {
        FILE_DISPOSITION_INFO info = {TRUE};
        ok = SetFileInformationByHandle(h, FileDispositionInfo, &info, sizeof info);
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
        BYTE a[512], b[512];
        if (!fetch(d, PART + 1 + i, a) || !fetch(d, PART + 1 + fatsecs(d->base) + i, b) || memcmp(a, b, 512))
            return TRUE;
        for (unsigned k = 0; k < 256 && 256 * i + k < CLUSTERS; k++)
            d->links[256 * i + k] = u16(a + 2 * k);
    }
    if (!walk(d, 0, 0))
        return TRUE;
    /* Directory entries and the two FATs can arrive in any order. Never
       remove an old name until the entire new allocation map agrees. */
    for (unsigned cl = 2; cl < d->base->cluster_limit; cl++)
        if (d->links[cl] && !m->owner[cl])
            return TRUE;
    for (unsigned i = 1; i < d->live->count; i++)
    {
        LEAF *old = d->live->files + i;
        if (prior(m, old, i))
            continue;
        unsigned n = old->first ? m->owner[old->first] : 0;
        if (!n)
            continue;
        LEAF *to = m->files + n;
        if (to->folder != old->folder || to->first != old->first || prior(d->live, to, n) ||
            !move_entry(d, old, to))
            return FALSE;
    }
    for (unsigned i = d->live->count; --i;)
    {
        LEAF *old = d->live->files + i;
        if (!prior(m, old, i) && !retire(d, old, NULL))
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
static BOOL sync(DISK *d, BOOL final)
{
    if (d->unstable && !project(d))
        return FALSE;
    if (d->unstable)
        return TRUE;
    for (unsigned i = 0; i < d->count;)
    {
        unsigned j = d->pending[i], cl = cluster(d, j), n = d->live->owner[cl];
        LEAF *f = d->live->files + n;
        PAGE *page = d->pages[j];
        if (page && page->written && (!n || f->folder))
        {
            free(page);
            page = d->pages[j] = NULL;
        }
        if (!page)
        {
            d->pending[i] = d->pending[--d->count];
            continue;
        }
        if (!n)
        {
            i++;
            continue;
        }
        if (!f->folder)
        {
            DWORD off =
                (d->live->ordinal[cl] * d->base->vbr[13] + (j - PART - datasector(d->base)) % d->base->vbr[13]) * 512;
            if (off >= f->size)
            {
                i++;
                continue;
            }
            DWORD len = min(512, f->size - off), done;
            if (page->written != len)
            {
                HANDLE h = edit(d, f, GENERIC_WRITE);
                if (h == INVALID_HANDLE_VALUE)
                {
                    return FALSE;
                }
                BOOL ok = SetFilePointer(h, off, NULL, FILE_BEGIN) == off && WriteFile(h, page->bytes, len, &done, NULL) &&
                          done == len;
                ok = ok && metadata(h, f, FALSE) && FlushFileBuffers(h) && identity(h, f, TRUE);
                CloseHandle(h);
                if (!ok)
                    return FALSE;
            }
            /* Directory writes may describe an earlier EOF until DOS closes
               the file. Keep the uncommitted tail across unrelated updates. */
            static const BYTE zeros[512] = {0};
            if (!final && memcmp(page->bytes + len, zeros, 512 - len))
            {
                page->written = (WORD)len;
                i++;
                continue;
            }
            free(page);
            d->pages[j] = NULL;
        }
        d->pending[i] = d->pending[--d->count];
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
    memcpy(m->owner, v->owner, sizeof m->owner);
    memcpy(m->ordinal, v->ordinal, sizeof m->ordinal);
}
