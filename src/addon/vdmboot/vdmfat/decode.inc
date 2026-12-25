static WORD u16(const BYTE *p)
{
    return p[0] + 256 * p[1];
}
static BOOL dosname(const BYTE *e, WCHAR *w)
{
    unsigned pos = 0;
    for (int i = 0; i < 11; i++)
    {
        if (e[i] == ' ')
            continue;
        if (!e[i] || !strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-$~!#%&'()@^{}", e[i]))
            return FALSE;
        if (i == 8)
            w[pos++] = L'.';
        w[pos++] = e[i];
    }
    w[pos] = 0;
    return pos > 0;
}
static BOOL walk(DISK *, unsigned, unsigned);
static BOOL enter(DISK *d, unsigned parent, unsigned depth, BYTE *e, WCHAR *longname)
{
    if (!e[0] || e[0] == 0xe5 || e[0] == '.' || e[11] & 8)
        return TRUE;
    INDEX *m = d->next;
    if (m->count >= NFILES)
        return FALSE;
    unsigned id = m->count++;
    LEAF *f = m->files + id;
    WCHAR shortbuf[14], *leaf = longname ? longname : shortbuf;
    if (!longname && !dosname(e, leaf))
        return FALSE;
    if (!wcscmp(leaf, L".") || !wcscmp(leaf, L".."))
        return FALSE;
    if (swprintf_s(f->path, MAX_PATH, L"%ls%ls%ls", m->files[parent].path, parent ? L"\\" : L"", leaf) < 0)
        return FALSE;
    f->parent = (WORD)parent;
    memcpy(f->alias, e, sizeof f->alias);
    f->attrs = e[11] & 0x27;
    f->date = u16(e + 24);
    f->time = u16(e + 22);
    f->folder = !!(e[11] & 16);
    f->size = u16(e + 28) + ((DWORD)u16(e + 30) << 16);
    WORD cl = f->first = u16(e + 26);
    unsigned blocks = 0;
    if (cl >= d->base->cluster_limit)
        return FALSE;
    while (cl && cl < 0xfff8)
    {
        if (cl < 2 || cl >= d->base->cluster_limit || m->owner[cl])
            return FALSE;
        m->owner[cl] = id;
        m->ordinal[cl] = blocks++;
        cl = d->links[cl];
        if (!cl)
            return FALSE;
    }
    if (f->folder)
        return blocks && walk(d, id, depth + 1);
    return f->size <= blocks * (d->base->vbr[13] * 512u);
}
static BOOL walk(DISK *d, unsigned id, unsigned depth)
{
    WORD cl = d->next->files[id].first;
    if (depth > 32)
        return FALSE;
    WCHAR w[261] = {0};
    unsigned expect = 0;
    BYTE check = 0;
    do
    {
        unsigned start = PART + (depth ? datasector(d->base) + (cl - 2) * d->base->vbr[13] : rootsec(d->base));
        for (unsigned i = 0; i < (depth ? d->base->vbr[13] : 32u); i++)
        {
            BYTE data[512];
            if (!fetch(d, start + i, data))
                return FALSE;
            for (unsigned j = 0; j < 512; j += 32)
            {
                if (!data[j])
                    return TRUE;
                BYTE *p = data + j;
                if (*p == 0xe5)
                {
                    expect = 0;
                    continue;
                }
                if (p[11] == 15)
                {
                    unsigned n = *p & 31;
                    if (!n || n > 20 || (*p & 0xa0) || p[12] || u16(p + 26))
                        return FALSE;
                    if (*p & 64)
                    {
                        expect = n + 1;
                        check = p[13];
                        w[13 * n] = 0;
                    }
                    if (n + 1 != expect || check != p[13])
                        return FALSE;
                    for (int a = 0; a < 13; a++)
                        w[(n - 1) * 13 + a] = u16(p + lfnpos[a]);
                    --expect;
                    continue;
                }
                if (expect)
                {
                    size_t len = wcslen(w);
                    if (expect != 1 || check != check83(p) || !len || len > 255 || w[len - 1] == '.' ||
                        w[len - 1] == ' ')
                        return FALSE;
                    for (unsigned k = 0; k < len; k++)
                        if (w[k] < 32 || w[k] == 0xffff || wcschr(L"\\/:*?\"<>|", w[k]))
                            return FALSE;
                }
                if (!enter(d, id, depth, p, expect ? w : NULL))
                    return FALSE;
                expect = 0;
            }
        }
        if (!depth)
            return TRUE;
        cl = d->links[cl];
    } while (cl < 0xfff8);
    return TRUE;
}
