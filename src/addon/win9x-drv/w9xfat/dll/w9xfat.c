/* Directory-backed FAT16 view through the existing BOP58 VDD ABI.
 * Guest filesystem operations use the worker provider; no native volume handles.
 * Unsupported allocation/metadata writes fail rather than pretending success. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <windows.h>
#include <winternl.h>
#define SHARE_ALL (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)
#define NFILES 8192
#define CLUSTERS 32236
#define SPC 32
#define PART 63
#define ROOT 253
#define DATA 285
#define TOTAL 1031773
#define CLUSTER_BYTES (SPC * 512u)
#pragma pack(push, 1)
typedef struct
{
    WORD kind, ax, bx, cx, dx, ds, es, status;
} REQUEST;
#pragma pack(pop)
typedef WORD(WINAPI *GET16)(void);
typedef void(__cdecl *SETCF)(ULONG);
typedef BYTE *(__cdecl *MAP)(ULONG, ULONG, BYTE);
typedef UCHAR (__cdecl *DRIVETYPE)(UCHAR);
typedef HANDLE (WINAPI *OPENOEM)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                                DWORD, DWORD, HANDLE);
typedef NTSTATUS (NTAPI *OPENREL)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
                                 PIO_STATUS_BLOCK, ULONG, ULONG);
static DRIVETYPE g_drive_type;
static OPENOEM g_open_root;
static OPENREL g_open_relative;
static GET16 g_ds, g_si;
static SETCF g_cf;
static MAP g_map;
typedef struct
{
    WCHAR path[MAX_PATH];
    char name[11];
    DWORD size, attrs;
    WORD date, time, first, last;
    unsigned parent, count, allocated;
    BOOL live;
} NODE;
typedef struct
{
    unsigned next_cluster;
    WORD fat[CLUSTERS];
    unsigned owner[CLUSTERS], ordinal[CLUSTERS];
    BYTE mbr[512], vbr[512];
    unsigned letter, bios, node_count;
    NODE nodes[NFILES];
} VOLUME;

/* A refresh owns this index. Slot zero is the root and never a lookup hit. */
typedef struct
{
    WORD slots[2 * NFILES];
    unsigned vacant;
    VOLUME volume;
} SCAN;
static VOLUME *volumes[26];
static unsigned volume_count;
static WCHAR log_path[MAX_PATH];
static BOOL ready;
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
static void trace(const char *text)
{
    FILE *f = NULL;
    if (log_path[0] && !_wfopen_s(&f, log_path, L"ab"))
    {
        fprintf(f, "tick=%llu %s\n", GetTickCount64(), text);
        fclose(f);
    }
}
static BOOL short_name(const WIN32_FIND_DATAW *f, char out[11])
{
    const WCHAR *wide = f->cAlternateFileName[0] ? f->cAlternateFileName : f->cFileName;
    char name[MAX_PATH];
    const char *dot;
    size_t a, b, i;
    BOOL substituted = FALSE;
    if (!WideCharToMultiByte(CP_OEMCP, WC_NO_BEST_FIT_CHARS, wide, -1, name, sizeof(name), NULL,
                             &substituted) ||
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
    while (*slot && _wcsicmp(work->volume.nodes[*slot].path, path))
        slot = &work->slots[++hash % (2 * NFILES)];
    return slot;
}

static unsigned scan_slot(SCAN *work, const WCHAR *path)
{
    VOLUME *v = &work->volume;
    WORD *slot = path_slot(work, path);
    if (*slot)
        return *slot;
    while (work->vacant < v->node_count && v->nodes[work->vacant].path[0])
        ++work->vacant;
    if (work->vacant == NFILES)
        return 0;
    *slot = (WORD)work->vacant++;
    if (*slot == v->node_count)
        ZeroMemory(&v->nodes[v->node_count++], sizeof(NODE));
    wcscpy_s(v->nodes[*slot].path, MAX_PATH, path);
    return *slot;
}

static unsigned scan_entry(SCAN *work, unsigned parent, const WIN32_FIND_DATAW *f,
                           const char name[11])
{
    VOLUME *v = &work->volume;
    WCHAR path[MAX_PATH];
    FILETIME local;
    unsigned i;
    NODE *node;
    if (f->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        return 0;
    if (swprintf_s(path, MAX_PATH, L"%s%s%s", v->nodes[parent].path,
                   parent ? L"\\" : L"", f->cFileName) < 0)
        return 0;
    if (f->nFileSizeHigh)
    {
        trace("SCAN name/size failure");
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
    v->nodes[parent].count++;
    if (FileTimeToLocalFileTime(&f->ftLastWriteTime, &local))
        FileTimeToDosDateTime(&local, &node->date, &node->time);
    return i;
}

/* Only the ASCII drive root crosses the XP OEM boundary. Never retain a
 * directory handle across dispatches or resolve a guest drive on the host. */
static HANDLE open_root(const VOLUME *v)
{
    char drive[] = "A:\\";
    drive[0] = (char)('A' + v->letter);
    return g_open_root(drive, FILE_LIST_DIRECTORY, SHARE_ALL, NULL, OPEN_EXISTING,
                       FILE_FLAG_BACKUP_SEMANTICS, NULL);
}

/* Paths contain only components returned by the directory scan. */
static HANDLE open_relative(HANDLE root, const WCHAR *path, DWORD access)
{
    OBJECT_ATTRIBUTES attrs;
    IO_STATUS_BLOCK io;
    UNICODE_STRING name;
    HANDLE file;
    ULONG kind = access == FILE_LIST_DIRECTORY ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE;
    name.Buffer = (PWSTR)path;
    name.Length = name.MaximumLength = (USHORT)(wcslen(path) * sizeof(WCHAR));
    InitializeObjectAttributes(&attrs, &name, OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE, root, NULL);
    if (g_open_relative(&file, access | SYNCHRONIZE, &attrs, &io,
                        access == GENERIC_WRITE ? FILE_SHARE_READ : SHARE_ALL,
                        kind | FILE_SYNCHRONOUS_IO_NONALERT) < 0)
        return INVALID_HANDLE_VALUE;
    return file;
}

static BOOL scan(SCAN *work, HANDLE root, unsigned parent, unsigned depth);

static BOOL scan_batch(SCAN *work, HANDLE root, unsigned parent, unsigned depth,
                       const FILE_ID_BOTH_DIR_INFO *item)
{
    for (;;)
    {
        WIN32_FIND_DATAW f = {0};
        char name[11];
        unsigned i;
        if (item->FileNameLength >= sizeof(f.cFileName) ||
            (BYTE)item->ShortNameLength > sizeof(item->ShortName))
            return FALSE;
        memcpy(f.cFileName, item->FileName, item->FileNameLength);
        memcpy(f.cAlternateFileName, item->ShortName, (BYTE)item->ShortNameLength);
        if (wcscmp(f.cFileName, L".") && wcscmp(f.cFileName, L"..") && short_name(&f, name))
        {
            f.dwFileAttributes = item->FileAttributes;
            f.nFileSizeHigh = item->EndOfFile.HighPart;
            f.nFileSizeLow = item->EndOfFile.LowPart;
            memcpy(&f.ftLastWriteTime, &item->LastWriteTime, sizeof(FILETIME));
            i = scan_entry(work, parent, &f, name);
            if (!i || ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                       !scan(work, root, i, depth + 1)))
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
        dir = open_relative(root, work->volume.nodes[parent].path, FILE_LIST_DIRECTORY);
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
/* Keep surviving cluster identities, release tails before allocating growth.
 * No FAT metadata writes are admitted here: this is a projection of real files. */
static BOOL resize_chains(VOLUME *v)
{
    unsigned i, cluster, previous, next, count, need;
    DWORD bytes;
    for (i = 1; i < v->node_count; i++)
    {
        NODE *node = &v->nodes[i];
        bytes = (node->attrs & FILE_ATTRIBUTE_DIRECTORY) ? (node->count + 2) * 32 : node->size;
        need = node->live ? bytes / CLUSTER_BYTES + (bytes % CLUSTER_BYTES != 0) : 0;
        if (need > CLUSTERS - 2)
            return FALSE;
        previous = 0;
        cluster = node->first;
        count = 0;
        while (cluster && cluster != 0xffff)
        {
            next = v->fat[cluster];
            if (count < need)
                previous = cluster;
            else
            {
                v->fat[cluster] = 0;
                v->owner[cluster] = 0;
                v->ordinal[cluster] = 0;
            }
            cluster = next;
            count++;
        }
        if (previous)
            v->fat[previous] = 0xffff;
        else
            node->first = 0;
        node->last = (WORD)previous;
        if (node->allocated > need)
            node->allocated = need;
        if (!node->live)
            ZeroMemory(node, sizeof(*node));
    }
    v->next_cluster = 2;
    for (i = 1; i < v->node_count; i++)
        if (v->nodes[i].live)
        {
            NODE *node = &v->nodes[i];
            bytes = (node->attrs & FILE_ATTRIBUTE_DIRECTORY) ? (node->count + 2) * 32 : node->size;
            need = bytes / CLUSTER_BYTES + (bytes % CLUSTER_BYTES != 0);
            while (node->allocated < need)
            {
                while (v->next_cluster < CLUSTERS && v->fat[v->next_cluster])
                    v->next_cluster++;
                if (v->next_cluster == CLUSTERS)
                    return FALSE;
                cluster = v->next_cluster++;
                v->owner[cluster] = i;
                v->ordinal[cluster] = node->allocated++;
                v->fat[cluster] = 0xffff;
                if (node->last)
                    v->fat[node->last] = (WORD)cluster;
                else
                    node->first = (WORD)cluster;
                node->last = (WORD)cluster;
            }
        }
    return TRUE;
}

static BOOL refresh(VOLUME *v, HANDLE root)
{
    SCAN *work = HeapAlloc(GetProcessHeap(), 0, sizeof(*work));
    VOLUME *candidate;
    unsigned i;
    BOOL ok;
    if (!work)
        return FALSE;
    candidate = &work->volume;
    ZeroMemory(work->slots, sizeof(work->slots));
    work->vacant = 1;
    candidate->node_count = v->node_count;
    memcpy(candidate->nodes, v->nodes, v->node_count * sizeof(NODE));
    for (i = 0; i < candidate->node_count; i++)
    {
        if (i && candidate->nodes[i].path[0])
            *path_slot(work, candidate->nodes[i].path) = (WORD)i;
        candidate->nodes[i].live = FALSE;
        candidate->nodes[i].count = 0;
    }
    candidate->nodes[0].live = TRUE;
    ok = scan(work, root, 0, 0) && candidate->nodes[0].count <= 512;
    /* An identical enumeration preserves all chains. File data is read live. */
    if (ok && (candidate->node_count != v->node_count ||
               memcmp(candidate->nodes, v->nodes, v->node_count * sizeof(NODE))))
    {
        memcpy(candidate, v, offsetof(VOLUME, node_count));
        ok = resize_chains(candidate);
        if (ok)
            memcpy(v, candidate, offsetof(VOLUME, nodes) + candidate->node_count * sizeof(NODE));
    }
    HeapFree(GetProcessHeap(), 0, work);
    return ok;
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
    for (i = 1; i < v->node_count; i++)
        if (v->nodes[i].live && v->nodes[i].parent == parent)
        {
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
static BOOL read_sector(VOLUME *v, HANDLE root, DWORD lba, BYTE *b)
{
    DWORD relative, cluster, off, got;
    HANDLE f;
    unsigned n;
    memset(b, 0, 512);
    if (lba == 0)
    {
        memcpy(b, v->mbr, 512);
        return TRUE;
    }
    if (lba < PART || lba >= PART + TOTAL)
        return FALSE;
    relative = lba - PART;
    if (!relative)
    {
        memcpy(b, v->vbr, 512);
        return TRUE;
    }
    if (relative < ROOT)
    {
        DWORD at = (relative - 1) % 126 * 256;
        unsigned k;
        for (k = 0; k < 256; k++)
            if (at + k < CLUSTERS)
                word(b + k * 2, v->fat[at + k]);
        return TRUE;
    }
    if (relative < DATA)
        return directory(v, 0, (relative - ROOT) * 512, b);
    cluster = (relative - DATA) / SPC + 2;
    off = (relative - DATA) % SPC * 512;
    if (cluster >= CLUSTERS)
        return TRUE;
    n = v->owner[cluster];
    if (!n || !v->nodes[n].live)
        return TRUE;
    off += v->ordinal[cluster] * CLUSTER_BYTES;
    if (v->nodes[n].attrs & FILE_ATTRIBUTE_DIRECTORY)
        return directory(v, n, off, b);
    if (off >= v->nodes[n].size)
        return TRUE;
    f = open_relative(root, v->nodes[n].path, GENERIC_READ);
    if (f == INVALID_HANDLE_VALUE)
        return FALSE;
    if (SetFilePointer(f, (LONG)off, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
        !ReadFile(f, b, 512, &got, NULL))
    {
        CloseHandle(f);
        return FALSE;
    }
    CloseHandle(f);
    return TRUE;
}
static BOOL write_block(HANDLE root, const WCHAR *path, DWORD offset, const BYTE *b)
{
    DWORD written;
    HANDLE file = open_relative(root, path, GENERIC_WRITE);
    BOOL ok;
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;
    ok = SetFilePointer(file, (LONG)offset, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
         WriteFile(file, b, 512, &written, NULL) && written == 512 && FlushFileBuffers(file);
    CloseHandle(file);
    return ok;
}

static const NODE *writable_sector(const VOLUME *v, DWORD index, DWORD *offset)
{
    DWORD cluster = index / SPC + 2;
    unsigned n;
    const NODE *node;
    if (cluster >= CLUSTERS)
        return NULL;
    n = v->owner[cluster];
    node = &v->nodes[n];
    if (!n || !node->live || (node->attrs & FILE_ATTRIBUTE_DIRECTORY))
        return NULL;
    *offset = v->ordinal[cluster] * CLUSTER_BYTES + index % SPC * 512;
    if (*offset > node->size || node->size - *offset < 512)
        return NULL;
    return node;
}

static BOOL write_sector(VOLUME *v, HANDLE root, DWORD lba, const BYTE *b)
{
    BYTE old[512];
    WCHAR path[MAX_PATH];
    FILE *f = NULL;
    DWORD offset;
    if (!read_sector(v, root, lba, old))
        return FALSE;
    if (lba == 0)
    {
        if (memcmp(b + 446, v->mbr + 446, 66))
            return FALSE;
        memcpy(v->mbr, b, 512);
        return TRUE;
    }
    if (lba == PART)
    {
        if (memcmp(b + 11, v->vbr + 11, 25) || b[510] != 0x55 || b[511] != 0xaa)
            return FALSE;
        memcpy(v->vbr, b, 512);
        return TRUE;
    }
    if (!memcmp(old, b, 512))
        return TRUE;
    if (lba >= PART + DATA)
    {
        const NODE *node = writable_sector(v, lba - PART - DATA, &offset);
        if (node)
            return write_block(root, node->path, offset, b);
    }
    /* Retain unsupported requests for investigation, without acknowledging them. */
    if (log_path[0] && swprintf_s(path, MAX_PATH, L"%s.%c.writes", log_path, L'A' + v->letter) > 0 &&
        !_wfopen_s(&f, path, L"ab"))
    {
        fwrite(&lba, 4, 1, f);
        fwrite(b, 512, 1, f);
        fclose(f);
    }
    return FALSE;
}
static void release_volumes(void)
{
    unsigned letter;
    ready = FALSE;
    for (letter = 0; letter < 26; letter++)
    {
        if (volumes[letter])
            HeapFree(GetProcessHeap(), 0, volumes[letter]);
        volumes[letter] = NULL;
    }
    volume_count = 0;
}
/* Use the XP DEM drive table already initialized for this DOS session.
 * No mapping knowledge, configuration parsing or persistent private state. */
static BOOL initialize_volumes(void)
{
    unsigned letter;
    VOLUME *v;
    if (volume_count)
        return FALSE;
    for (letter = 2; letter < 26; letter++)
    {
        UCHAR type = g_drive_type((UCHAR)letter);
        if (type != DRIVE_FIXED && type != DRIVE_REMOVABLE)
            continue;
        v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*v));
        if (!v)
            goto fail;
        volumes[letter] = v;
        v->letter = letter;
        v->bios = 0x80 + volume_count++;
        v->node_count = 1;
        v->next_cluster = 2;
        v->fat[0] = 0xfff8;
        v->fat[1] = 0xffff;
        v->mbr[446] = 0x80;
        v->mbr[447] = 1;
        v->mbr[448] = 1;
        v->mbr[450] = 6;
        v->mbr[451] = 15;
        v->mbr[452] = 0x7f;
        v->mbr[453] = 0xff;
        dword(v->mbr + 454, PART);
        dword(v->mbr + 458, TOTAL);
        word(v->mbr + 510, 0xaa55);
        v->vbr[0] = 0xeb;
        v->vbr[1] = 0x3c;
        v->vbr[2] = 0x90;
        memcpy(v->vbr + 3, "FATCMP95", 8);
        word(v->vbr + 11, 512);
        v->vbr[13] = SPC;
        word(v->vbr + 14, 1);
        v->vbr[16] = 2;
        word(v->vbr + 17, 512);
        v->vbr[21] = 0xf8;
        word(v->vbr + 22, 126);
        word(v->vbr + 24, 63);
        word(v->vbr + 26, 16);
        dword(v->vbr + 28, PART);
        dword(v->vbr + 32, TOTAL);
        v->vbr[36] = (BYTE)v->bios;
        v->vbr[38] = 0x29;
        dword(v->vbr + 39, 0x13a10000 + v->letter);
        memcpy(v->vbr + 43, "FATCMP95   ", 11);
        memcpy(v->vbr + 54, "FAT16   ", 8);
        word(v->vbr + 510, 0xaa55);
    }
    if (volume_count)
        return TRUE;
fail:
    release_volumes();
    return FALSE;
}
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_DETACH)
        release_volumes();
    return TRUE;
}
void WINAPI FatInit(void)
{
    HMODULE m = GetModuleHandleW(NULL);
    DWORD length;
    g_ds = (GET16)GetProcAddress(m, "getDS");
    g_si = (GET16)GetProcAddress(m, "getSI");
    g_cf = (SETCF)GetProcAddress(m, "setCF");
    g_map = (MAP)GetProcAddress(m, "MGetVdmPointer");
    g_drive_type = (DRIVETYPE)GetProcAddress(m, "demGetPhysicalDriveType");
    g_open_root = (OPENOEM)GetProcAddress(m, "CreateFileOem");
    g_open_relative = (OPENREL)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenFile");
    if (!g_ds || !g_si || !g_cf || !g_map || !g_drive_type || !g_open_root || !g_open_relative)
    {
        if (g_cf)
            g_cf(1);
        return;
    }
    length = GetEnvironmentVariableW(L"NTVDM_FAT_LOG", log_path, MAX_PATH);
    if (length >= MAX_PATH)
    {
        g_cf(1);
        return;
    }
    ready = initialize_volumes();
    trace(ready ? "INIT OK" : "INIT FAILED");
    g_cf(!ready);
}
typedef struct
{
    DWORD lba, count, buffer;
    BOOL write;
} TRANSFER;

static VOLUME *request_volume(const REQUEST *r)
{
    if (r->kind == 0x13)
    {
        for (unsigned i = 0; i < 26; ++i)
            if (volumes[i] && volumes[i]->bios == (unsigned)(r->dx & 255))
                return volumes[i];
    }
    else if (r->kind == 0x25 || r->kind == 0x26)
    {
        unsigned drive = r->ax & 255;
        if (drive < 26)
            return volumes[drive];
    }
    return NULL;
}

/* Geometry and reset finish here. Only a data command requests transfer. */
static BOOL bios_request(REQUEST *r, TRANSFER *t)
{
    unsigned op = r->ax >> 8, head = r->dx >> 8, sector = r->cx & 63;
    if (op == 8)
    {
        r->cx = 0xff7f;
        r->dx = (WORD)(0x0f00 | volume_count);
    }
    else if (op == 2 || op == 3)
    {
        if (head >= 16 || !sector)
            return FALSE;
        t->count = r->ax & 255;
        t->write = op == 3;
        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 16 + head) * 63 + sector - 1;
        t->buffer = ((DWORD)r->es << 16) | r->bx;
        return TRUE;
    }
    else if (op != 0 && op != 0x0d)
        return FALSE;
    r->status = 0;
    return FALSE;
}

/* A VDD mapping ends at the current linear page. Each request, packet
 * or sector fits in at most two pages. Map both before modifying either. */
static BOOL guest_copy(DWORD address, BYTE *local, DWORD size, BOOL to_guest)
{
    DWORD linear = ((address >> 16) << 4) + LOWORD(address);
    DWORD first = min(size, 4096u - (linear & 4095u));
    BYTE *head, *tail = NULL;
    if (LOWORD(address) + size > 65536)
        return FALSE;
    head = g_map(address, first, FALSE);
    if (!head || (first != size && !(tail = g_map(address + first, size - first, FALSE))))
        return FALSE;
    if (to_guest)
    {
        memcpy(head, local, first);
        if (tail) memcpy(tail, local + first, size - first);
    }
    else
    {
        memcpy(local, head, first);
        if (tail) memcpy(local + first, tail, size - first);
    }
    return TRUE;
}

static BOOL absolute_request(const REQUEST *r, TRANSFER *t)
{
    DWORD address = ((DWORD)r->ds << 16) | r->bx;
    t->write = r->kind == 0x26;
    if (r->cx == 0xffff)
    {
        WORD sectors;
        BYTE p[10];
        if (!guest_copy(address, p, sizeof(p), FALSE))
            return FALSE;
        memcpy(&t->lba, p, 4);
        memcpy(&sectors, p + 4, 2);
        memcpy(&t->buffer, p + 6, 4);
        t->count = sectors;
    }
    else
    {
        t->lba = r->dx;
        t->count = r->cx;
        t->buffer = address;
    }
    if (t->lba >= TOTAL)
        return FALSE;
    t->lba += PART;
    return TRUE;
}

static BOOL transfer_blocks(VOLUME *v, HANDLE root, const TRANSFER *t)
{
    BYTE block[512];
    for (DWORD i = 0; i < t->count; ++i)
    {
        DWORD offset = (t->buffer & 65535) + i * 512;
        DWORD address = t->buffer + i * 512;
        if (offset > 65536 - sizeof(block))
            return FALSE;
        if (t->write)
        {
            if (!guest_copy(address, block, sizeof(block), FALSE) ||
                !write_sector(v, root, t->lba + i, block))
                return FALSE;
        }
        else if (!read_sector(v, root, t->lba + i, block) ||
                 !guest_copy(address, block, sizeof(block), TRUE))
            return FALSE;
    }
    return TRUE;
}

static BOOL transfer_sectors(VOLUME *v, const TRANSFER *t)
{
    HANDLE root;
    BOOL ok;
    if (!t->count || t->count > 127 || t->lba >= PART + TOTAL ||
        t->count > PART + TOTAL - t->lba)
        return FALSE;
    /* Only standalone boot sectors are independent of directory capacity. */
    if (t->count == 1 && (t->lba == 0 || t->lba == PART))
        return transfer_blocks(v, NULL, t);
    root = open_root(v);
    if (root == INVALID_HANDLE_VALUE)
        return FALSE;
    ok = refresh(v, root) && transfer_blocks(v, root, t);
    CloseHandle(root);
    return ok;
}

void WINAPI FatDispatch(void)
{
    REQUEST request, *r = &request;
    DWORD address;
    VOLUME *v;
    TRANSFER t = {0};
    WORD input_dx;
    char line[240];
    if (!g_map)
        return;
    address = ((DWORD)g_ds() << 16) | g_si();
    if (!guest_copy(address, (BYTE *)r, sizeof(*r), FALSE))
        return;
    input_dx = r->dx;
    r->status = 1;
    v = ready ? request_volume(r) : NULL;
    if (v && (r->kind == 0x13 ? bios_request(r, &t) : absolute_request(r, &t)))
        r->status = transfer_sectors(v, &t) ? 0 : 1;
    sprintf_s(line, sizeof(line),
              "drive=%c bios=%02x dx=%04x kind=%04x ax=%04x op=%s lba=%lu count=%lu status=%u "
              "nodes=%u clusters=%u",
              v ? 'A' + v->letter : '?', v ? v->bios : 0, input_dx, r->kind, r->ax,
              t.write ? "write" : "read", t.lba, t.count, r->status, v ? v->node_count : 0,
              v ? v->next_cluster : 0);
    trace(line);
    r->ax = r->status ? (r->kind == 0x13 ? 0xaa00 : 2) : 0;
    guest_copy(address, (BYTE *)r, sizeof(*r), TRUE);
}
