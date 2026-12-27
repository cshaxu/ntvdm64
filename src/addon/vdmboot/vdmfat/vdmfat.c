/* In-process VDD. Only the resident request and its aligned page cross the VDM boundary. */
#define _WIN32_WINNT 0x0A00
#include "fat-layout.inc"
#include "volume.inc"
#include "decode.inc"
#include "writeback.inc"

#pragma pack(push, 1)
typedef struct
{
    WORD kind, ax, bx, cx, dx, ds, es, status;
} REQUEST;
#pragma pack(pop)
typedef WORD(WINAPI *GET16)(void);
typedef BYTE *(WINAPI *MAP)(ULONG, ULONG, BYTE);
static GET16 g_ds, g_si;
static MAP g_map;

static DISK *boot;
static WCHAR mounted[MAX_PATH + 48];

/* The new root already denies another mount. Probe its ancestors while
   holding it. The recursive scan probes descendants in the reverse case. */
static BOOL independent(HANDLE h)
{
    DWORD n = GetFinalPathNameByHandleW(h, mounted, ARRAYSIZE(mounted), VOLUME_NAME_GUID);
    if (!n || n >= ARRAYSIZE(mounted))
        return FALSE;
    WCHAR *volume = wcschr(mounted + 4, L'\\');
    if (!volume || !volume[1])
        return FALSE;
    for (WCHAR *p = volume + 1; (p = wcschr(p, L'\\')) != NULL; ++p)
    {
        *p = 0;
        HANDLE parent = CreateFileW(mounted, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
        *p = L'\\';
        if (parent == INVALID_HANDLE_VALUE)
            return FALSE;
        CloseHandle(parent);
    }
    return TRUE;
}

static BOOL within(const WCHAR *target, const WCHAR *dir)
{
    size_t n = wcslen(dir);
    return !_wcsnicmp(target, dir, n) && (!target[n] || target[n] == L'\\');
}

/* Resolve the actual file, or the parent for creates and searches. DOS
   short names, alternate drive letters and junctions can spell the same C. */
static BOOL redirected_path(WCHAR *path, BYTE op)
{
    WCHAR target[ARRAYSIZE(mounted)];
    DWORD flags = FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT;
    HANDLE h = CreateFileW(path, FILE_READ_ATTRIBUTES, SHARE_ALL, NULL, OPEN_EXISTING, flags, NULL);
    BOOL existing = h != INVALID_HANDLE_VALUE;
    if (!existing)
    {
        DWORD error = GetLastError();
        if (!op || (error != ERROR_FILE_NOT_FOUND && error != ERROR_INVALID_NAME))
            return FALSE;
        WCHAR *leaf = wcsrchr(path, L'\\');
        if (leaf == path + 2)
            ++leaf;
        *leaf = 0;
        h = CreateFileW(path, FILE_READ_ATTRIBUTES, SHARE_ALL, NULL, OPEN_EXISTING, flags, NULL);
        if (h == INVALID_HANDLE_VALUE)
            return FALSE;
    }
    BY_HANDLE_FILE_INFORMATION info;
    DWORD n = GetFinalPathNameByHandleW(h, target, ARRAYSIZE(target), VOLUME_NAME_GUID);
    BOOL ok = n && n < ARRAYSIZE(target) && !within(target, mounted) &&
              GetFileInformationByHandle(h, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
              ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || info.nNumberOfLinks == 1);
    CloseHandle(h);
    if (ok && existing && (op == 1 || op == 0x11 || op == 0x0e))
        return !within(mounted, target);
    return ok;
}

/* MGetVdmPointer translates only the first byte. Adjacent V86 pages can
   have unrelated backing, including in the middle of a DBCS character. */
static BOOL v86_name(ULONG address, char *out, unsigned limit)
{
    unsigned room = 0x10000u - LOWORD(address);
    if (limit > room)
        limit = room;
    while (limit)
    {
        unsigned span = 4096 - (((HIWORD(address) << 4) + LOWORD(address)) & 4095);
        if (span > limit)
            span = limit;
        const BYTE *source = g_map(address, span, FALSE);
        if (!source)
            return FALSE;
        for (unsigned i = 0; i < span; ++i)
            if (!(*out++ = (char)source[i]))
                return TRUE;
        address += span;
        limit -= span;
    }
    return FALSE;
}

/* 716C arrives before DOS shortens the path. The redirector supplies the
   calling VM's CDS, never the process-wide current directory. Return the
   same handle and length words as DEM open to the DOS-allocated SFT. */
static WORD long_open(REQUEST *r, ULONG packet)
{
    static const DWORD access[] = {GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE, 0, GENERIC_READ};
    static const DWORD share[] = {SHARE_ALL, 0, FILE_SHARE_READ, FILE_SHARE_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE};
    unsigned mode = r->bx & 7, sharing = (r->bx >> 4) & 7;
    if (mode >= ARRAYSIZE(access) || !access[mode] || sharing >= ARRAYSIZE(share))
        return ERROR_INVALID_ACCESS;
    DWORD disposition;
    switch (r->dx)
    {
    case 1: disposition = OPEN_EXISTING; break;
    case 2: disposition = TRUNCATE_EXISTING; break;
    case 0x10: disposition = CREATE_NEW; break;
    case 0x11: disposition = OPEN_ALWAYS; break;
    case 0x12: disposition = CREATE_ALWAYS; break;
    default: return ERROR_INVALID_PARAMETER;
    }
    DWORD *cds = (DWORD *)g_map(packet + sizeof *r, sizeof(DWORD), FALSE);
    char raw[MAX_PATH], dir[67];
    WCHAR name[MAX_PATH], path[MAX_PATH];
    if (!cds || !v86_name(*cds, dir, sizeof dir) ||
        !v86_name(MAKELONG(r->ds, r->es), raw, sizeof raw) ||
        MultiByteToWideChar(r->ax, MB_ERR_INVALID_CHARS, raw, -1, name, MAX_PATH) < 2 ||
        dir[0] < 'D' || dir[0] > 'Z' || dir[1] != ':' || dir[2] != '\\')
        return ERROR_INVALID_NAME;
    WCHAR joined[MAX_PATH + 68];
    const WCHAR *part = name;
    if (name[1] == ':')
    {
        if (towupper(name[0]) != dir[0])
            return ERROR_INVALID_DRIVE;
        part += 2;
    }
    if (!*part || wcschr(part, ':'))
        return ERROR_INVALID_NAME;
    int prefix = MultiByteToWideChar(r->ax, MB_ERR_INVALID_CHARS, dir, -1, joined, 67) - 1;
    if (prefix < 3)
        return ERROR_PATH_NOT_FOUND;
    if (*part == '\\' || *part == '/')
        prefix = 2;
    else if (joined[prefix - 1] != '\\')
        joined[prefix++] = '\\';
    wcscpy(joined + prefix, part);
    DWORD len = GetFullPathNameW(joined, MAX_PATH, path, NULL);
    if (!len || len >= MAX_PATH)
        return ERROR_INVALID_NAME;
    wcscpy(name, path);
    if (!redirected_path(name, 0x2e))
        return ERROR_ACCESS_DENIED;
    DWORD flags = (r->cx & 0x27) | FILE_FLAG_OPEN_REPARSE_POINT;
    if (r->bx & 0x4000)
        flags |= FILE_FLAG_WRITE_THROUGH;
    SetLastError(0);
    HANDLE file = CreateFileW(path, access[mode], share[sharing], NULL, disposition, flags, NULL);
    DWORD error = GetLastError();
    if (file == INVALID_HANDLE_VALUE)
        return (WORD)error;
    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size) || size.HighPart)
    {
        CloseHandle(file);
        return ERROR_OPEN_FAILED;
    }
    r->ax = HIWORD((ULONG_PTR)file);
    r->bx = LOWORD((ULONG_PTR)file);
    r->cx = LOWORD(size.LowPart);
    r->es = HIWORD(size.LowPart);
    r->dx = disposition == TRUNCATE_EXISTING ? 3 : disposition == OPEN_EXISTING ? 1 :
            error != ERROR_ALREADY_EXISTS ? 2 : disposition == CREATE_ALWAYS ? 3 : 1;
    return 0;
}

/* Virtual FAT aliases can differ from every name on the host volume. */
static HANDLE boot_program(WCHAR *part)
{
    INDEX *m = boot->live;
    unsigned parent = 0;
    for (;;)
    {
        WCHAR *next = wcschr(part, L'\\');
        if (next)
            *next++ = 0;
        WIN32_FIND_DATAW item = {0};
        char name[11];
        wcscpy(item.cFileName, part);
        if (!short_name(&item, name))
            return INVALID_HANDLE_VALUE;
        unsigned i = 1;
        while (i < m->count && (m->files[i].parent != parent || memcmp(name, m->files[i].alias, sizeof name)))
            ++i;
        if (i == m->count || m->files[i].folder != (next != NULL))
            return INVALID_HANDLE_VALUE;
        if (!next)
            return edit(boot, m->files + i, GENERIC_READ);
        parent = i;
        part = next;
    }
}

/* EXEC supplies an already resolved DOS name. Leave DOS/NE images to DOS.
   Once recognized as native, never run the DOS stub on conversion failure. */
static WORD program_path(WCHAR *path, char *arg)
{
    WCHAR full[MAX_PATH + 4];
    HANDLE h = INVALID_HANDLE_VALUE;
    if (towupper(path[0]) == L'C')
    {
        if (boot->failed || boot->unstable)
            return 1;
        h = boot_program(path + 3);
        if (h == INVALID_HANDLE_VALUE)
            return 1;
        DWORD length = GetFinalPathNameByHandleW(h, full, ARRAYSIZE(full), VOLUME_NAME_DOS);
        if (length < 7 || length >= ARRAYSIZE(full) || full[5] != L':')
        {
            CloseHandle(h);
            return 2;
        }
        path = full + 4;
    }
    else if (!redirected_path(path, 0))
        return 1;
    DWORD type;
    BOOL binary = GetBinaryTypeW(path, &type);
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    if (!binary || (type != SCS_32BIT_BINARY && type != SCS_64BIT_BINARY))
        return 1;
    BOOL quoted = wcspbrk(path, L" \t") != NULL, lossy;
    int bytes = WideCharToMultiByte(CP_OEMCP, WC_NO_BEST_FIT_CHARS, path, -1,
                                    arg + quoted, 128 - 2 * quoted, NULL, &lossy);
    if (!bytes || lossy)
        return 2;
    if (quoted)
    {
        arg[0] = arg[bytes] = '"';
        arg[bytes + 1] = 0;
    }
    return 0;
}

static BOOL attach(const char *arg)
{
    WCHAR path[128];
    if (boot || MultiByteToWideChar(CP_OEMCP, 0, arg, -1, path, 128) < 4 || path[1] != ':' || path[2] != '\\')
        return FALSE;
    /* Deny a second DELETE lease. Denying writes also blocks rename
       into this directory through NtSetInformationFile. */
    HANDLE h = CreateFileW(path, FILE_LIST_DIRECTORY | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    BY_HANDLE_FILE_INFORMATION info;
    VOLUME *v = calloc(1, sizeof *v);
    if (!v || !GetFileInformationByHandle(h, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !independent(h))
        goto fail;
    if (!build_layout(v, h))
        goto fail;
    boot = calloc(1, sizeof *boot);
    if (!boot)
        goto fail;
    index_volume(boot, v, h);
    return TRUE;
fail:
    free(v);
    CloseHandle(h);
    return FALSE;
}
static void detach(void)
{
    if (!boot)
        return;
    for (unsigned j = 0; j < PART + boot->base->sectors; j++)
        if (boot->pages[j])
            free(boot->pages[j]);
    CloseHandle(boot->root);
    free(boot->base);
    free(boot);
    boot = NULL;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    if (reason == DLL_PROCESS_DETACH && !reserved)
        detach();
    return TRUE;
}
typedef struct
{
    DWORD lba, count, buffer;
    BOOL write;
} TRANSFER;

static BOOL bios_request(REQUEST *r, TRANSFER *t)
{
    unsigned op = r->ax >> 8, head = r->dx >> 8, sector = r->cx & 63;
    if (op == 2 || op == 3)
    {
        if (head >= HEADS || !sector)
            return FALSE;
        t->count = r->ax & 255;
        t->write = op == 3;
        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * HEADS + head) * SPT + sector - 1;
        t->buffer = ((DWORD)r->es << 16) | r->bx;
        return TRUE;
    }
    else if (op != 0 && op != 0x0d)
        return FALSE;
    r->status = 0;
    return FALSE;
}

void WINAPI Begin(void)
{
    HMODULE m = GetModuleHandleW(NULL);
    g_map = (MAP)GetProcAddress(m, "MGetVdmPointer");
    g_ds = (GET16)GetProcAddress(m, "getDS");
    g_si = (GET16)GetProcAddress(m, "getSI");
    g_open_relative = (OPENREL)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenFile");
}
void WINAPI Serve(void)
{
    if (!g_map || !g_ds || !g_si)
        return;
    DWORD packet = ((DWORD)g_ds() << 16) | g_si();
    REQUEST *r = (REQUEST *)g_map(packet, sizeof(REQUEST), FALSE);
    if (!r)
        return;
    r->status = 1;
    if (!r->kind)
    {
        char *arg = (char *)g_map(packet + sizeof(REQUEST), 128, FALSE);
        if (g_open_relative && arg && memchr(arg, 0, 128) && attach(arg))
        {
            DWORD mask = GetLogicalDrives() & ~(1u << 2);
            memcpy(&r->ax, &mask, 4);
            memcpy(&r->cx, &boot->base->sectors, 4);
            r->ds = (WORD)(PART + rootsec(boot->base));
            r->es = (WORD)(PART + datasector(boot->base));
            r->status = 0;
        }
        return;
    }
    if (!boot)
        return;
    if (r->kind == 5)
    {
        r->status = long_open(r, packet);
        return;
    }
    if (r->kind == 3 || r->kind == 4)
    {
        char *arg = (char *)g_map(packet + sizeof(REQUEST), 128, FALSE);
        WCHAR path[128];
        if (arg && memchr(arg, 0, 128) && MultiByteToWideChar(CP_OEMCP, 0, arg, -1, path, 128) >= 4 &&
            path[1] == ':' && path[2] == '\\' && towupper(path[0]) >= 'A' && towupper(path[0]) <= 'Z')
            r->status = r->kind == 4 ? program_path(path, arg) : (WORD)!redirected_path(path, (BYTE)r->ax);
        return;
    }
    if (r->kind == 2)
    {
        if (!boot->failed && sync(boot, TRUE))
            r->status = 0;
        return;
    }
    TRANSFER t = {0};
    if (r->kind != 0x13 || (BYTE)r->dx != 0x80 || !bios_request(r, &t))
        return;
    /* DS is the sector offset in this CHS request. ES:BX names the resident page. */
    if (r->ds >= t.count || t.lba + t.count > PART + boot->base->sectors)
        return;
    if (t.write && (boot->failed || (t.lba < PART && (t.lba || t.count != 1)) ||
                    cluster(boot, t.lba + t.count - 1) >= boot->base->cluster_limit))
        return;
    t.lba += r->ds;
    t.count -= r->ds;
    if (t.count > BATCH_SECTORS)
        t.count = BATCH_SECTORS;
    BYTE buffer[BATCH_SECTORS * 512];
    unsigned available = 0;
    for (unsigned i = 0; i < t.count; i++)
    {
        unsigned j;
        DWORD off = (t.buffer & 65535) + 512 * i;
        if (off > 65536 - 512)
            return;
        BYTE *data = g_map((t.buffer & 0xffff0000) | off, 512, FALSE);
        if (!data)
            return;
        j = t.lba + i;
        if (t.write)
        {
            if (!stage(boot, j, data))
                return;
        }
        else
        {
            if (i == available)
            {
                unsigned count = 1;
                if (!fetch_run(boot, j, buffer + 512 * i, t.count - i, &count))
                    return;
                available += count;
            }
            memcpy(data, buffer + 512 * i, 512);
        }
    }
    if (!t.write || sync(boot, FALSE))
        r->status = 0;
    else
        boot->failed = TRUE;
}
