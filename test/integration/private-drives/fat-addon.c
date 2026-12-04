/* Independent test VDD, loaded through the existing BOP58 public ABI.
 * All native files are beneath the harness-owned root. No volume handles.
 * Read view derives from actual files. Unimplemented writes fail and are logged. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#define NFILES 8192
#define CLUSTERS 32236
#define SPC 16
#define PART 63
#define ROOT 253
#define DATA 285
#define TOTAL 516033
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
    NODE nodes[NFILES];
    unsigned node_count, next_cluster;
    WORD fat[CLUSTERS];
    unsigned owner[CLUSTERS], ordinal[CLUSTERS];
    BYTE mbr[512], vbr[512];
    unsigned letter, bios;
} VOLUME;
static VOLUME *volumes[26];
static unsigned volume_count;
static char log_path[MAX_PATH];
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
    if (!fopen_s(&f, log_path, "ab"))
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
    memset(out, ' ', 11);
    for (i = 0; i < a; i++)
        out[i] = (name[i] >= 'a' && name[i] <= 'z') ? name[i] - 'a' + 'A' : name[i];
    for (i = 0; i < b; i++)
        out[8 + i] = (dot[1 + i] >= 'a' && dot[1 + i] <= 'z') ? dot[1 + i] - 'a' + 'A' : dot[1 + i];
    return TRUE;
}
static BOOL scan(VOLUME *v, unsigned parent, unsigned depth)
{
    WCHAR pattern[MAX_PATH], path[MAX_PATH];
    WIN32_FIND_DATAW f;
    HANDLE h;
    unsigned i;
    BOOL ok = TRUE;
    FILETIME local;
    if (depth > 24 || swprintf_s(pattern, MAX_PATH, L"%s\\*", v->nodes[parent].path) < 0)
        return FALSE;
    h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND)
        {
            trace("SCAN enumeration failure");
            trace("Unicode directory enumeration failed");
        }
        return error == ERROR_FILE_NOT_FOUND;
    }
    do
    {
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L".."))
            continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        {
            ok = FALSE;
            break;
        }
        if (swprintf_s(path, MAX_PATH, L"%s\\%s", v->nodes[parent].path, f.cFileName) < 0)
        {
            ok = FALSE;
            break;
        }
        for (i = 1; i < v->node_count; i++)
            if (!_wcsicmp(v->nodes[i].path, path))
                break;
        if (i == v->node_count)
        {
            for (i = 1; i < v->node_count; i++)
                if (!v->nodes[i].path[0])
                    break;
            if (i == NFILES)
            {
                ok = FALSE;
                break;
            }
            if (i == v->node_count)
                v->node_count++;
            wcscpy_s(v->nodes[i].path, MAX_PATH, path);
        }
        if (!short_name(&f, v->nodes[i].name) || f.nFileSizeHigh)
        {
            trace("SCAN name/size failure");
            ok = FALSE;
            break;
        }
        v->nodes[i].live = TRUE;
        v->nodes[i].parent = parent;
        v->nodes[i].size = f.nFileSizeLow;
        v->nodes[i].attrs = f.dwFileAttributes;
        v->nodes[i].count = 0;
        v->nodes[parent].count++;
        if (FileTimeToLocalFileTime(&f.ftLastWriteTime, &local))
            FileTimeToDosDateTime(&local, &v->nodes[i].date, &v->nodes[i].time);
        if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !scan(v, i, depth + 1))
        {
            ok = FALSE;
            break;
        }
    } while (FindNextFileW(h, &f));
    if (ok && GetLastError() != ERROR_NO_MORE_FILES)
        ok = FALSE;
    FindClose(h);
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

static BOOL refresh(VOLUME *v)
{
    VOLUME *candidate = HeapAlloc(GetProcessHeap(), 0, sizeof(*candidate));
    unsigned i;
    BOOL ok;
    if (!candidate)
        return FALSE;
    memcpy(candidate, v, sizeof(*candidate));
    for (i = 0; i < candidate->node_count; i++)
    {
        candidate->nodes[i].live = FALSE;
        candidate->nodes[i].count = 0;
    }
    candidate->nodes[0].live = TRUE;
    ok = scan(candidate, 0, 0) && candidate->nodes[0].count <= 512 && resize_chains(candidate);
    if (ok)
        memcpy(v, candidate, sizeof(*v));
    HeapFree(GetProcessHeap(), 0, candidate);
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
static BOOL read_sector(VOLUME *v, DWORD lba, BYTE *b)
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
    off += v->ordinal[cluster] * 8192;
    if (v->nodes[n].attrs & FILE_ATTRIBUTE_DIRECTORY)
        return directory(v, n, off, b);
    if (off >= v->nodes[n].size)
        return TRUE;
    f = CreateFileW(v->nodes[n].path, GENERIC_READ,
                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0,
                    NULL);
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
static BOOL persist_boot(VOLUME *v, const BYTE *new_mbr, const BYTE *new_vbr)
{
    char path[MAX_PATH], temp[MAX_PATH];
    HANDLE f;
    DWORD n;
    BOOL ok;
    if (sprintf_s(path, sizeof(path), "%s.%c.boot", log_path, 'A' + v->letter) < 0 ||
        sprintf_s(temp, sizeof(temp), "%s.tmp", path) < 0)
        return FALSE;
    f = CreateFileA(temp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return FALSE;
    ok = WriteFile(f, new_mbr, 512, &n, NULL) && n == 512 && WriteFile(f, new_vbr, 512, &n, NULL) &&
         n == 512 && FlushFileBuffers(f);
    CloseHandle(f);
    if (ok)
        ok = MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok)
        DeleteFileA(temp);
    return ok;
}
static BOOL write_sector(VOLUME *v, DWORD lba, const BYTE *b)
{
    BYTE old[512];
    char path[MAX_PATH];
    FILE *f = NULL;
    DWORD relative, cluster, off, n, written;
    HANDLE file;
    BOOL ok;
    if (!read_sector(v, lba, old))
        return FALSE;
    if (lba == 0)
    {
        if (memcmp(b + 446, v->mbr + 446, 66))
            return FALSE;
        if (!persist_boot(v, b, v->vbr))
            return FALSE;
        memcpy(v->mbr, b, 512);
        return TRUE;
    }
    if (lba == PART)
    {
        if (memcmp(b + 11, v->vbr + 11, 25) || b[510] != 0x55 || b[511] != 0xaa)
            return FALSE;
        if (!persist_boot(v, v->mbr, b))
            return FALSE;
        memcpy(v->vbr, b, 512);
        return TRUE;
    }
    if (!memcmp(old, b, 512))
        return TRUE;
    relative = lba - PART;
    if (lba >= PART + DATA)
    {
        cluster = (relative - DATA) / SPC + 2;
        if (cluster < CLUSTERS)
        {
            n = v->owner[cluster];
            off = v->ordinal[cluster] * 8192 + (relative - DATA) % SPC * 512;
            if (n && v->nodes[n].live && !(v->nodes[n].attrs & FILE_ATTRIBUTE_DIRECTORY) &&
                off <= v->nodes[n].size && v->nodes[n].size - off >= 512)
            {
                file = CreateFileW(v->nodes[n].path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                                   OPEN_EXISTING, 0, NULL);
                if (file == INVALID_HANDLE_VALUE)
                    return FALSE;
                ok =
                    SetFilePointer(file, (LONG)off, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
                    WriteFile(file, b, 512, &written, NULL) && written == 512 &&
                    FlushFileBuffers(file);
                CloseHandle(file);
                return ok;
            }
        }
    }
    /* Retain unsupported requests for investigation, without acknowledging them. */
    if (sprintf_s(path, sizeof(path), "%s.%c.writes", log_path, 'A' + v->letter) > 0 &&
        !fopen_s(&f, path, "ab"))
    {
        fwrite(&lba, 4, 1, f);
        fwrite(b, 512, 1, f);
        fclose(f);
    }
    return FALSE;
}
static BOOL initialize_volumes(const WCHAR *config)
{
    unsigned letter;
    WCHAR key[2] = {0}, root[MAX_PATH], marker[MAX_PATH];
    DWORD length;
    VOLUME *v;
    for (letter = 0; letter < 26; letter++)
    {
        key[0] = (WCHAR)('A' + letter);
        length = GetPrivateProfileStringW(L"Volumes", key, L"", root, MAX_PATH, config);
        if (!length)
            continue;
        /* Test-only admission: owned isolated roots, never native volume/device paths. */
        if (length >= MAX_PATH - 1 || wcsncmp(root, L"O:\\tmp\\n", 8) || wcsstr(root, L"..") ||
            swprintf_s(marker, MAX_PATH, L"%s\\MARKER.TXT", root) < 0 ||
            GetFileAttributesW(marker) == INVALID_FILE_ATTRIBUTES)
            goto fail;
        v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*v));
        if (!v)
            goto fail;
        volumes[letter] = v;
        v->letter = letter;
        v->bios = 0x80 + volume_count++;
        v->node_count = 1;
        v->next_cluster = 2;
        wcscpy_s(v->nodes[0].path, MAX_PATH, root);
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
        memcpy(v->vbr + 3, "FATADD  ", 8);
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
        memcpy(v->vbr + 43, "TEST VOLUME", 11);
        memcpy(v->vbr + 54, "FAT16   ", 8);
        word(v->vbr + 510, 0xaa55);
        if (!refresh(v))
            goto fail;
    }
    return volume_count != 0;
fail:
    for (letter = 0; letter < 26; letter++)
    {
        if (volumes[letter])
            HeapFree(GetProcessHeap(), 0, volumes[letter]);
        volumes[letter] = NULL;
    }
    volume_count = 0;
    return FALSE;
}
void WINAPI FatInit(void)
{
    HMODULE m = GetModuleHandleW(NULL);
    WCHAR config[MAX_PATH];
    DWORD length;
    g_ds = (GET16)GetProcAddress(m, "getDS");
    g_si = (GET16)GetProcAddress(m, "getSI");
    g_cf = (SETCF)GetProcAddress(m, "setCF");
    g_map = (MAP)GetProcAddress(m, "MGetVdmPointer");
    if (!g_ds || !g_si || !g_cf || !g_map)
    {
        if (g_cf)
            g_cf(1);
        return;
    }
    length = GetEnvironmentVariableW(L"NTVDM_TEST_FAT_VOLUMES", config, MAX_PATH);
    if (!length || length >= MAX_PATH ||
        !GetEnvironmentVariableA("NTVDM_TEST_FAT_LOG", log_path, sizeof(log_path)))
    {
        g_cf(1);
        return;
    }
    ready = initialize_volumes(config);
    trace(ready ? "INIT OK" : "INIT FAILED");
    g_cf(!ready);
}
void WINAPI FatDispatch(void)
{
    REQUEST *r;
    VOLUME *v = NULL;
    WORD input_ax, input_dx;
    DWORD lba = 0, count = 0, buffer = 0;
    BOOL write = FALSE, ok = FALSE;
    BYTE block[512];
    char line[240];
    unsigned i;
    if (!g_map)
        return;
    r = (REQUEST *)g_map(((DWORD)g_ds() << 16) | g_si(), sizeof(*r), FALSE);
    if (!r)
        return;
    input_ax = r->ax;
    input_dx = r->dx;
    r->status = 1;
    if (r->kind == 0x21)
    {
        if ((r->ax >> 8) != 0x6c)
        {
            char name[181];
            unsigned used;
            for (used = 0; used < 180 && (DWORD)r->dx + used < 65536; used++)
            {
                BYTE *character = g_map(((DWORD)r->ds << 16) | (r->dx + used), 1, FALSE);
                if (!character || !*character)
                    break;
                name[used] = (char)*character;
            }
            name[used] = 0;
            sprintf_s(line, sizeof(line), "DOS ax=%04x path=%s", r->ax, name);
            trace(line);
        }
        r->status = 0;
        return;
    }
    if (!ready)
        goto done;
    for (i = 0; i < 26; i++)
        if (volumes[i] && ((r->kind == 0x13 && volumes[i]->bios == (unsigned)(r->dx & 255)) ||
                           ((r->kind == 0x25 || r->kind == 0x26) && i == (unsigned)(r->ax & 255))))
        {
            v = volumes[i];
            break;
        }
    if (!v)
        goto done;
    if (r->kind == 0x13)
    {
        unsigned op = r->ax >> 8, head = r->dx >> 8, sector = r->cx & 63;
        if (op == 8)
        {
            r->cx = 0xff7f;
            r->dx = (WORD)(0x0f00 | volume_count);
            r->ax = 0;
            r->status = 0;
            goto done;
        }
        if (op == 0 || op == 0x0d)
        {
            r->ax = 0;
            r->status = 0;
            goto done;
        }
        if (op != 2 && op != 3)
            goto done;
        if (head >= 16 || !sector)
            goto done;
        count = r->ax & 255;
        write = op == 3;
        lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 16 + (r->dx >> 8)) * 63 + (r->cx & 63) - 1;
        buffer = ((DWORD)r->es << 16) | r->bx;
    }
    else if (r->kind == 0x25 || r->kind == 0x26)
    {
        write = r->kind == 0x26;
        if (r->cx == 0xffff)
        {
            BYTE *p = g_map(((DWORD)r->ds << 16) | r->bx, 10, FALSE);
            if (!p)
                goto done;
            memcpy(&lba, p, 4);
            count = *(WORD *)(p + 4);
            memcpy(&buffer, p + 6, 4);
        }
        else
        {
            lba = r->dx;
            count = r->cx;
            buffer = ((DWORD)r->ds << 16) | r->bx;
        }
        if (lba >= TOTAL)
            goto done;
        lba += PART;
    }
    else
        goto done;
    if (!count || count > 127 || lba >= PART + TOTAL || count > PART + TOTAL - lba || !refresh(v))
        goto done;
    for (i = 0; i < count; i++)
    {
        BYTE *p;
        DWORD offset = (buffer & 65535) + i * 512;
        if (offset > 65536 - 512)
            break;
        p = g_map((buffer & 0xffff0000) | offset, 512, FALSE);
        if (!p)
            break;
        if (write)
        {
            memcpy(block, p, 512);
            if (!write_sector(v, lba + i, block))
                break;
        }
        else
        {
            if (!read_sector(v, lba + i, block))
                break;
            memcpy(p, block, 512);
        }
    }
    ok = i == count;
    r->status = ok ? 0 : 1;
    r->ax = ok ? 0 : (r->kind == 0x13 ? 0xaa00 : 2);
done:
    sprintf_s(line, sizeof(line),
              "drive=%c bios=%02x dx=%04x kind=%04x ax=%04x op=%s lba=%lu count=%lu status=%u "
              "nodes=%u clusters=%u",
              v ? 'A' + v->letter : '?', v ? v->bios : 0, input_dx, r->kind, input_ax,
              write ? "write" : "read", lba, count, r->status, v ? v->node_count : 0,
              v ? v->next_cluster : 0);
    trace(line);
    if (r->status)
        r->ax = r->kind == 0x13 ? 0xaa00 : 2;
}
