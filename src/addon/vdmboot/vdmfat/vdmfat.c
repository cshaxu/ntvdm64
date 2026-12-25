/* x86 VDD. Only the resident request and its aligned page cross the VDM boundary. */
#define _WIN32_WINNT 0x0602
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
typedef BYTE *(__cdecl *MAP)(ULONG, ULONG, BYTE);
static GET16 g_ds, g_si;
static MAP g_map;

static DISK *boot;

static BOOL attach(const char *arg)
{
    WCHAR path[128];
    if (boot || MultiByteToWideChar(CP_OEMCP, 0, arg, -1, path, 128) < 4 || path[1] != ':' || path[2] != '\\')
        return FALSE;
    /* Another mount also requests FILE_ADD_FILE and cannot share this handle.
       Readers may still inspect the directory without modifying its entries. */
    HANDLE h = CreateFileW(path, FILE_LIST_DIRECTORY | FILE_ADD_FILE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;
    BY_HANDLE_FILE_INFORMATION info;
    VOLUME *v = calloc(1, sizeof *v);
    if (!v || !GetFileInformationByHandle(h, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        goto fail;
    format_volume(v);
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
    for (unsigned j = 0; j < PART + TOTAL; j++)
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
        if (head >= 32 || !sector)
            return FALSE;
        t->count = r->ax & 255;
        t->write = op == 3;
        t->lba = (((r->cx >> 8) | ((r->cx & 0xc0) << 2)) * 32 + head) * 63 + sector - 1;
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
            memcpy(&r->cx, boot->base->mbr + 458, 4);
            r->ds = (WORD)(PART + rootsec(boot->base));
            r->es = (WORD)(PART + datasector(boot->base));
            r->status = 0;
        }
        return;
    }
    if (!boot)
        return;
    if (r->kind == 2)
    {
        if (sync(boot) && !boot->unstable && !boot->count)
            r->status = 0;
        return;
    }
    TRANSFER t = {0};
    if (r->kind != 0x13 || (BYTE)r->dx != 0x80 || !bios_request(r, &t))
        return;
    /* DS is the sector offset in this CHS request. ES:BX names the resident page. */
    DWORD sectors;
    memcpy(&sectors, boot->base->mbr + 458, 4);
    if (r->ds >= t.count || t.lba + t.count > PART + sectors)
        return;
    t.lba += r->ds;
    t.count -= r->ds;
    if (t.count > 8)
        t.count = 8;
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
        else if (!fetch(boot, j, data))
            return;
    }
    if (!t.write || sync(boot))
        r->status = 0;
}
