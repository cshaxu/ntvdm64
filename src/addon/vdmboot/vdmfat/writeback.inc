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

    if (!fn || (fn(&child, GENERIC_WRITE | GENERIC_READ | SYNCHRONIZE, &oa, &io, NULL, FILE_ATTRIBUTE_NORMAL, SHARE_ALL,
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
static BOOL retire(DISK *d, LEAF *old, LEAF *newname)
{
    HANDLE h = open_relative(d->root, old->path, DELETE);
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
    for (unsigned i = 1; i < d->live->count; i++)
    {
        LEAF *old = d->live->files + i;
        if (old->folder || prior(m, old, i))
            continue;
        unsigned n = old->first ? m->owner[old->first] : 0;
        LEAF *newname = n ? m->files + n : NULL;
        if (!newname && old->first && d->links[old->first])
            return TRUE;
        if (newname && (newname->folder || newname->first != old->first || prior(d->live, newname, n)))
            newname = NULL;
        if (!retire(d, old, newname))
            return FALSE;
        if (newname)
            wcscpy(old->path, newname->path);
    }
    for (unsigned i = 1; i < m->count; i++)
    {
        LEAF *f = m->files + i, *old = prior(d->live, f, i);
        if (old && old->folder == f->folder && old->size == f->size)
            continue;
        HANDLE h = old ? open_relative(d->root, f->path, GENERIC_WRITE) : make_relative(d->root, f->path, f->folder);
        if (h == INVALID_HANDLE_VALUE)
        {
            return FALSE;
        }
        BOOL ok = f->folder || (SetFilePointer(h, f->size, 0, FILE_BEGIN) == f->size && SetEndOfFile(h));
        CloseHandle(h);
        if (!ok)
            return FALSE;
    }
    d->next = d->live;
    d->live = m;
    d->unstable = FALSE;
    return TRUE;
}
static BOOL sync(DISK *d)
{
    BOOL projecting = d->unstable;
    if (d->unstable && !project(d))
        return FALSE;
    if (d->unstable)
        return TRUE;
    for (unsigned i = 0; i < d->count;)
    {
        unsigned j = d->pending[i], cl = cluster(d, j), n = d->live->owner[cl];
        LEAF *f = d->live->files + n;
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
            HANDLE h = open_relative(d->root, f->path, GENERIC_WRITE);
            if (h == INVALID_HANDLE_VALUE)
            {
                return FALSE;
            }
            DWORD len = min(512, f->size - off), done;
            BOOL ok = SetFilePointer(h, off, NULL, FILE_BEGIN) == off && WriteFile(h, d->pages[j], len, &done, NULL) &&
                      done == len;
            CloseHandle(h);
            if (!ok)
                return FALSE;
            if (len < 512 && !projecting)
            {
                i++;
                continue;
            }
            free(d->pages[j]);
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
        f->folder = !!(a->attrs & 16);
        f->size = a->size;
        f->first = a->first;
    }
    memcpy(m->owner, v->owner, sizeof m->owner);
    memcpy(m->ordinal, v->ordinal, sizeof m->ordinal);
}
