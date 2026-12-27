#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <windows.h>
#include <winternl.h>
#define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
#define NFILES 8192
#define HEADS 32
#define SPT 63
#define PART SPT
#define TOTAL (1024 * HEADS * SPT - PART)
#define CLUSTERS (2 + TOTAL / 64) /* storage ceiling, never the allocation limit */
#define SPC (v->vbr[13])
#define CLUSTER_BYTES (SPC * 512u)
typedef NTSTATUS(NTAPI *OPENREL)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK, ULONG, ULONG);
static OPENREL g_open_relative;
typedef struct
{
    WCHAR path[MAX_PATH];
    char name[11];
    LARGE_INTEGER id;
    FILETIME modified;
    DWORD size, attrs;
    WORD date, time, first;
    unsigned parent, count;
    BOOL live;
} NODE;
typedef struct
{
    WORD fat[CLUSTERS];
    unsigned owner[CLUSTERS], ordinal[CLUSTERS];
    BYTE mbr[512], vbr[512];
    unsigned sectors, cluster_limit;
    unsigned node_count;
    NODE nodes[NFILES];
} VOLUME;

/* The initial scan owns this index. Slot zero is the root and never a lookup hit. */
typedef struct
{
    WORD slots[2 * NFILES];
    VOLUME *volume;
} SCAN;
static void word(BYTE *p, unsigned v)
{
    p[0] = (BYTE)v;
    p[1] = (BYTE)(v >> 8);
}
static void dword(BYTE *p, DWORD v)
{
    word(p, v);
    word(p + 2, v >> 16);
}
static const BYTE lfnpos[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
static BYTE check83(const BYTE *s)
{
    BYTE v = 0;
    for (int i = 0; i < 11; i++)
        v = (BYTE)(((v >> 1) | (v << 7)) + s[i]);
    return v;
}
static const WCHAR *leafname(const NODE *f)
{
    const WCHAR *b = wcsrchr(f->path, L'\\');
    return b ? b + 1 : f->path;
}
static unsigned long_slots(const NODE *f)
{
    const WCHAR *w = leafname(f);
    unsigned k = 0;
    for (unsigned i = 0; i < 11; i++)
        if (f->name[i] != ' ')
        {
            if ((i == 8 && w[k++] != '.') || w[k++] != (BYTE)f->name[i])
                return (unsigned)(wcslen(w) + 12) / 13;
        }
    return w[k] ? (unsigned)(wcslen(w) + 12) / 13 : 0;
}
static BOOL short_name(const WIN32_FIND_DATAW *f, char out[11])
{
    const WCHAR *wide = f->cAlternateFileName[0] ? f->cAlternateFileName : f->cFileName;
    char name[MAX_PATH];
    const char *dot;
    size_t a, b, i;
    BOOL substituted = FALSE;
    if (!WideCharToMultiByte(CP_OEMCP, WC_NO_BEST_FIT_CHARS, wide, -1, name, sizeof(name), NULL, &substituted) ||
        substituted)
        return FALSE;
    dot = strrchr(name, '.');
    a = dot ? (size_t)(dot - name) : strlen(name);
    b = dot ? strlen(dot + 1) : 0;
    if (!a || a > 8 || b > 3)
        return FALSE;
    for (i = 0; name[i]; i++)
    {
        if (IsDBCSLeadByteEx(CP_OEMCP, (BYTE)name[i]))
        {
            if (!name[i + 1])
                return FALSE;
            i++; /* A trail byte is not an ASCII letter or separator. */
            continue;
        }
        if (name + i != dot && ((BYTE)name[i] < 32 || strchr(" .\"*+,/:;<=>?[\\]|", name[i])))
            return FALSE;
        if (name[i] >= 'a' && name[i] <= 'z')
            name[i] = name[i] - 'a' + 'A';
    }
    memset(out, ' ', 11);
    memcpy(out, name, a);
    if (b)
        memcpy(out + 8, dot + 1, b);
    if ((BYTE)out[0] == 0xe5)
        out[0] = 0x05; /* FAT escape for a live name beginning with OEM E5. */
    return TRUE;
}
/* Linear probing stays below half load. Use the same case folding as _wcsicmp. */
static WORD *path_slot(SCAN *work, const WCHAR *path)
{
    const WCHAR *p;
    unsigned hash = 2166136261u;
    WORD *slot;
    for (p = path; *p; ++p)
        hash = (hash ^ towlower(*p)) * 16777619u;
    slot = &work->slots[hash % (2 * NFILES)];
    while (*slot && _wcsicmp(work->volume->nodes[*slot].path, path))
        slot = &work->slots[++hash % (2 * NFILES)];
    return slot;
}

static unsigned scan_slot(SCAN *work, const WCHAR *path)
{
    VOLUME *v = work->volume;
    WORD *slot = path_slot(work, path);
    if (*slot)
        return *slot;
    if (v->node_count == NFILES)
        return 0;
    *slot = (WORD)v->node_count++;
    wcscpy_s(v->nodes[*slot].path, MAX_PATH, path);
    return *slot;
}

static unsigned scan_entry(SCAN *work, unsigned parent, const WIN32_FIND_DATAW *f, const char name[11])
{
    VOLUME *v = work->volume;
    WCHAR path[MAX_PATH];
    FILETIME local;
    unsigned i;
    NODE *node;
    if (swprintf_s(path, MAX_PATH, L"%s%s%s", v->nodes[parent].path, parent ? L"\\" : L"", f->cFileName) < 0)
        return 0;
    if (f->nFileSizeHigh)
    {
        return 0;
    }
    i = scan_slot(work, path);
    if (!i)
        return 0;
    node = &v->nodes[i];
    memcpy(node->name, name, sizeof(node->name));
    node->live = TRUE;
    node->parent = parent;
    node->size = f->nFileSizeLow;
    node->attrs = f->dwFileAttributes;
    node->count = 0;
    v->nodes[parent].count += 1 + long_slots(node);
    if (FileTimeToLocalFileTime(&f->ftLastWriteTime, &local))
        FileTimeToDosDateTime(&local, &node->date, &node->time);
    return i;
}

/* All volume entries are opened relative to the pinned boot directory. */
static HANDLE open_entry(HANDLE root, const WCHAR *path, DWORD access, BOOL folder, DWORD share)
{
    OBJECT_ATTRIBUTES attrs;
    IO_STATUS_BLOCK io;
    UNICODE_STRING name;
    HANDLE file;
    ULONG kind = folder ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE;
    name.Buffer = (PWSTR)path;
    name.Length = name.MaximumLength = (USHORT)(wcslen(path) * sizeof(WCHAR));
    InitializeObjectAttributes(&attrs, &name, OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE, root, NULL);
    if (g_open_relative(&file, access | SYNCHRONIZE, &attrs, &io, share,
                        kind | FILE_SYNCHRONOUS_IO_NONALERT) < 0)
        return INVALID_HANDLE_VALUE;
    return file;
}

static HANDLE open_relative(HANDLE root, const WCHAR *path, DWORD access)
{
    BOOL folder = access == FILE_LIST_DIRECTORY;
    return open_entry(root, path, access, folder, folder ? FILE_SHARE_READ | FILE_SHARE_WRITE : SHARE_ALL);
}

static BOOL scan(SCAN *work, HANDLE root, unsigned parent, unsigned depth);

static BOOL scan_batch(SCAN *work, HANDLE root, unsigned parent, unsigned depth, const FILE_ID_BOTH_DIR_INFO *item)
{
    for (;;)
    {
        WIN32_FIND_DATAW f = {0};
        char name[11];
        unsigned i;
        if (item->FileNameLength >= sizeof(f.cFileName) || (BYTE)item->ShortNameLength > sizeof(item->ShortName))
            return FALSE;
        memcpy(f.cFileName, item->FileName, item->FileNameLength);
        memcpy(f.cAlternateFileName, item->ShortName, (BYTE)item->ShortNameLength);
        if (item->FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
            return FALSE;
        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L".."))
        {
            if (!short_name(&f, name))
            {
                if (!*f.cFileName || wcslen(f.cFileName) > 255)
                    return FALSE;
                memset(name, 0, 11);
            }
            f.dwFileAttributes = item->FileAttributes;
            f.nFileSizeHigh = item->EndOfFile.HighPart;
            f.nFileSizeLow = item->EndOfFile.LowPart;
            memcpy(&f.ftLastWriteTime, &item->LastWriteTime, sizeof(FILETIME));
            i = scan_entry(work, parent, &f, name);
            if (!i)
                return FALSE;
            work->volume->nodes[i].id = item->FileId;
            work->volume->nodes[i].modified = f.ftLastWriteTime;
            if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !scan(work, root, i, depth + 1))
                return FALSE;
        }
        if (!item->NextEntryOffset)
            return TRUE;
        item = (const FILE_ID_BOTH_DIR_INFO *)((const BYTE *)item + item->NextEntryOffset);
    }
}

static BOOL scan(SCAN *work, HANDLE root, unsigned parent, unsigned depth)
{
    const DWORD bytes = 16384;
    HANDLE dir = root;
    FILE_ID_BOTH_DIR_INFO *batch;
    BOOL ok = FALSE;
    if (depth > 24)
        return FALSE;
    if (parent)
        dir = open_relative(root, work->volume->nodes[parent].path, FILE_LIST_DIRECTORY);
    if (dir == INVALID_HANDLE_VALUE)
        return FALSE;
    batch = HeapAlloc(GetProcessHeap(), 0, bytes);
    if (batch)
    {
        while (GetFileInformationByHandleEx(dir, FileIdBothDirectoryInfo, batch, bytes))
            if (!scan_batch(work, root, parent, depth, batch))
                goto done;
        ok = GetLastError() == ERROR_NO_MORE_FILES;
    done:
        HeapFree(GetProcessHeap(), 0, batch);
    }
    if (parent)
        CloseHandle(dir);
    return ok;
}
static unsigned fatsecs(VOLUME *v)
{
    return v->vbr[22];
}
static unsigned rootsec(VOLUME *v)
{
    return 1 + 2 * fatsecs(v);
}
static unsigned datasector(VOLUME *v)
{
    return rootsec(v) + 32;
}

static void format_volume(VOLUME *v, BOOL compact)
{
    unsigned cylinders = compact ? 20 : 1024;
    v->sectors = cylinders * HEADS * SPT - PART;
    v->fat[0] = 0xfff8;
    v->fat[1] = 0xffff;
    v->mbr[446] = 0x80;
    v->mbr[447] = 1;
    v->mbr[448] = 1;
    v->mbr[450] = compact ? 4 : 6;
    v->mbr[451] = HEADS - 1;
    v->mbr[452] = (BYTE)(SPT | (((cylinders - 1) >> 2) & 0xc0));
    v->mbr[453] = (BYTE)(cylinders - 1);
    dword(v->mbr + 454, PART);
    dword(v->mbr + 458, v->sectors);
    word(v->mbr + 510, 0xaa55);
    v->vbr[0] = 0xeb;
    v->vbr[1] = 0x3c;
    v->vbr[2] = 0x90;
    /* 6.22 tests bytes 8..9 before trusting the BPB cluster size. */
    memcpy(v->vbr + 3, compact ? "MSDOS3.3" : "MSDOS6.2", 8);
    word(v->vbr + 11, 512);
    v->vbr[13] = compact ? 4 : 64;
    word(v->vbr + 14, 1);
    v->vbr[16] = 2;
    word(v->vbr + 17, 512);
    v->vbr[21] = 0xf8;
    /* Size each FAT for 256 words per sector. Exclude both FATs and
       partial trailing clusters before assigning any chains. */
    unsigned entries = 2 + (v->sectors - 1 - 32) / SPC;
    word(v->vbr + 22, (entries + 255) / 256);
    v->cluster_limit = 2 + (v->sectors - datasector(v)) / SPC;
    word(v->vbr + 24, SPT);
    word(v->vbr + 26, HEADS);
    dword(v->vbr + 28, PART);
    if (compact)
        word(v->vbr + 19, v->sectors);
    else
        dword(v->vbr + 32, v->sectors);
    v->vbr[36] = 0x80;
    v->vbr[38] = 0x29;
    dword(v->vbr + 39, 0x13a10002);
    memcpy(v->vbr + 43, "VDMFAT     ", 11);
    memcpy(v->vbr + 54, "FAT16   ", 8);
    word(v->vbr + 510, 0xaa55);
}

/* Only the NEC 3.30 boot layout has the version string at this offset.
   Do not infer a compact disk from the absence of a 6.22 jump. */
static BOOL boot_layout(VOLUME *v, HANDLE root)
{
    BOOL compact = FALSE;
    WORD version = 0;
    BOOL packed = FALSE;
    for (unsigned i = 1; i <= 2; i++)
    {
        NODE *f = v->nodes + i;
        HANDLE h = open_relative(root, f->path, GENERIC_READ);
        if (h == INVALID_HANDLE_VALUE)
            return FALSE;
        BYTE head[11];
        DWORD got;
        BOOL ok = ReadFile(h, head, sizeof head, &got, NULL);
        if (packed)
            ok = ok && got && (head[0] == ';' || head[0] == '[');
        else if (!ok || got != sizeof head)
            ok = FALSE;
        else if (i == 1 && !memcmp(head, "MZ", 2))
        {
            packed = TRUE;
            ok = SetFilePointer(h, 512, NULL, FILE_BEGIN) == 512 &&
                 ReadFile(h, head, 2, &got, NULL) && got == 2 && !memcmp(head, "BJ", 2);
        }
        else if (i == 1 && head[0] == 0xfa)
        {
            compact = TRUE;
            ok = SetFilePointer(h, 8165, NULL, FILE_BEGIN) == 8165 &&
                 ReadFile(h, head, 4, &got, NULL) && got == 4 && !memcmp(head, "3.30", 4);
        }
        else
        {
            unsigned ver = i == 1 ? 3 : 9;
            WORD pair = MAKEWORD(head[ver], head[ver + 1]);
            if (i == 1)
                version = pair;
            ok = head[0] == 0xe9 && (compact ? !memcmp(head + 6, "BUG ", 4) :
                pair == version && (version == MAKEWORD(6, 22) || version == MAKEWORD(5, 0)));
        }
        CloseHandle(h);
        if (!ok)
            return FALSE;
        f->attrs |= FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_HIDDEN;
    }
    format_volume(v, compact);
    return TRUE;
}

/* The initial FAT is contiguous and immutable. Sector writes overlay it. */
static BOOL build_layout(VOLUME *v, HANDLE root)
{
    SCAN work = {0};
    work.volume = v;
    v->node_count = 4;
    wcscpy(v->nodes[1].path, L"IO.SYS");
    wcscpy(v->nodes[2].path, L"MSDOS.SYS");
    wcscpy(v->nodes[3].path, L"COMMAND.COM");
    for (unsigned i = 1; i < v->node_count; i++)
        *path_slot(&work, v->nodes[i].path) = (WORD)i;
    if (!scan(&work, root, 0, 0) || v->nodes[0].count > 512)
        return FALSE;
    for (unsigned i = 1; i <= 3; i++)
    {
        NODE *f = v->nodes + i;
        if (!f->live || !f->size || (f->attrs & FILE_ATTRIBUTE_DIRECTORY))
            return FALSE;
    }
    if (!boot_layout(v, root))
        return FALSE;
    unsigned next = 2;
    for (unsigned i = 1; i < v->node_count; i++)
    {
        NODE *node = v->nodes + i;
        unsigned bytes = (node->attrs & FILE_ATTRIBUTE_DIRECTORY) ? (node->count + 2) * 32 : node->size;
        unsigned need = bytes / CLUSTER_BYTES + (bytes % CLUSTER_BYTES != 0);
        if (need > v->cluster_limit - next)
            return FALSE;
        if (need)
            node->first = (WORD)next;
        for (unsigned k = 0; k < need; k++, next++)
        {
            v->owner[next] = i;
            v->ordinal[next] = k;
            v->fat[next] = (WORD)(k + 1 == need ? 0xffff : next + 1);
        }
    }
    for (unsigned a = 1; a < v->node_count; a++)
    {
        NODE *f = &v->nodes[a];
        if (f->name[0])
            continue;
        const WCHAR *w = leafname(f), *dot = wcsrchr(w, L'.');
        memset(f->name, ' ', 11);
        for (unsigned j = 0; j < 3 && dot && dot[1 + j]; j++)
        {
            WCHAR ch = towupper(dot[j + 1]);
            f->name[j + 8] = (char)(ch < 128 && isalnum(ch) ? ch : '_');
        }
        for (unsigned k = 1;; k++)
        {
            char alias[10];
            sprintf(alias, "V~%06u", k);
            memcpy(f->name, alias, 8);
            unsigned b;
            for (b = 1; b < v->node_count; b++)
            {
                NODE *o = &v->nodes[b];
                if (b != a && o->live && f->parent == o->parent && !memcmp(o->name, f->name, 11))
                    break;
            }
            if (b == v->node_count)
                break;
        }
    }
    return TRUE;
}
static void entry(VOLUME *v, BYTE *p, unsigned n)
{
    NODE *f = &v->nodes[n];
    memcpy(p, f->name, 11);
    p[11] = (BYTE)(f->attrs & 0x37);
    word(p + 22, f->time);
    word(p + 24, f->date);
    word(p + 26, f->first);
    dword(p + 28, (f->attrs & FILE_ATTRIBUTE_DIRECTORY) ? 0 : f->size);
}
static BOOL directory(VOLUME *v, unsigned parent, DWORD offset, BYTE *b)
{
    unsigned i, index = 0;
    BYTE e[32];
    memset(b, 0, 512);
    if (parent)
    {
        memset(e, 0, 32);
        memset(e, ' ', 11);
        e[0] = '.';
        e[11] = 0x10;
        word(e + 26, v->nodes[parent].first);
        if (offset == 0)
            memcpy(b, e, 32);
        e[1] = '.';
        word(e + 26, v->nodes[v->nodes[parent].parent].first);
        if (offset == 0)
            memcpy(b + 32, e, 32);
        index = 2;
    }
    for (i = 1; i < v->node_count && index * 32 < offset + 512; i++)
        if (v->nodes[i].live && v->nodes[i].parent == parent)
        {
            NODE *file = &v->nodes[i];
            unsigned last = long_slots(file);
            for (unsigned k = last; k; k--, index++)
            {
                if (index * 32 < offset || index * 32 >= offset + 512)
                    continue;
                const WCHAR *w = leafname(file);
                size_t len = wcslen(w);
                BYTE *p = b + index * 32 - offset;
                p[0] = (BYTE)(k | (k == last ? 64 : 0));
                p[11] = 15;
                p[13] = check83((BYTE *)file->name);
                for (unsigned a = 0; a < 13; a++)
                {
                    unsigned j = (k - 1) * 13 + a;
                    word(p + lfnpos[a], j <= len ? w[j] : 0xffff);
                }
            }
            if (index * 32 >= offset && index * 32 < offset + 512)
            {
                memset(e, 0, 32);
                entry(v, e, i);
                memcpy(b + index * 32 - offset, e, 32);
            }
            index++;
        }
    return TRUE;
}
static BOOL layout_sector(VOLUME *v, DWORD lba, BYTE *b)
{
    DWORD relative, cluster, off;
    unsigned n;
    memset(b, 0, 512);
    if (lba == 0)
    {
        memcpy(b, v->mbr, 512);
        return TRUE;
    }
    if (lba < PART || lba >= PART + v->sectors)
        return FALSE;
    relative = lba - PART;
    if (!relative)
    {
        memcpy(b, v->vbr, 512);
        return TRUE;
    }
    if (relative < rootsec(v))
    {
        DWORD at = (relative - 1) % fatsecs(v) * 256;
        unsigned k;
        for (k = 0; k < 256; k++)
            if (at + k < v->cluster_limit)
                word(b + k * 2, v->fat[at + k]);
        return TRUE;
    }
    if (relative < datasector(v))
        return directory(v, 0, (relative - rootsec(v)) * 512, b);
    cluster = (relative - datasector(v)) / SPC + 2;
    off = (relative - datasector(v)) % SPC * 512;
    if (cluster >= v->cluster_limit)
        return TRUE;
    n = v->owner[cluster];
    if (!n || !v->nodes[n].live)
        return TRUE;
    off += v->ordinal[cluster] * CLUSTER_BYTES;
    return directory(v, n, off, b);
}
