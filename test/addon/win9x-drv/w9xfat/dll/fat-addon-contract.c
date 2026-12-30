/* Native contract checks for the test VDD; no guest execution or volume I/O. */
#include <windows.h>
static BOOL fail_enumeration, fail_allocation;
static BOOL WINAPI checked_query(HANDLE dir, FILE_INFO_BY_HANDLE_CLASS kind, void *data, DWORD bytes);
#include <wchar.h>
/* A root handle enumerates the projected OEM file, optional mutable leaf
 * and optional subdirectory. Each successful query returns a single entry. */
typedef struct {
    PCWSTR name;
    DWORD size;
    BYTE sector[512];
    unsigned cursor;
} TEST_ITEM;
static TEST_ITEM tree[] = {
    {L""}, {L"\x2591\x2593.DAT",512}, {NULL}, {NULL}, {L"SUB\\\x2591.DAT",512}
};
static TEST_ITEM *pending;
static DWORD position;

static BOOL checked_sector(HANDLE handle, void *bytes, DWORD size, DWORD *count, BOOL write)
{
    if (!pending || handle != pending || position || size != 512 || pending->size != size)
        return FALSE;
    if (write) memcpy(pending->sector, bytes, size);
    else memcpy(bytes, pending->sector, size);
    *count = size;
    position += size;
    return TRUE;
}
static BOOL checked_close(HANDLE handle)
{
    if (handle == pending) pending = NULL;
    return handle != INVALID_HANDLE_VALUE;
}
#define ReadFile(h,p,n,got,o) checked_sector(h,p,n,got,FALSE)
#define WriteFile(h,p,n,got,o) checked_sector(h,(void *)(p),n,got,TRUE)
#define FlushFileBuffers(h) ((h) == pending)
#define CloseHandle checked_close
#define SetFilePointer(h,n,high,origin) ((h)==pending ? (position=(DWORD)(n)) : INVALID_SET_FILE_POINTER)
static unsigned comparisons;
#define _wcsicmp(a, b) (++comparisons, _wcsicmp(a, b))
#define HeapAlloc(h, f, n) (fail_allocation ? NULL : HeapAlloc(h, f, n))
#define GetFileInformationByHandleEx checked_query
#include "../../../../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c"
#undef HeapAlloc
#undef _wcsicmp
#undef GetFileInformationByHandleEx
static unsigned batches;
static BOOL WINAPI checked_query(HANDLE dir, FILE_INFO_BY_HANDLE_CLASS kind, void *data, DWORD bytes)
{
    if (fail_enumeration && ++batches == 2) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    TEST_ITEM *parent = dir;
    unsigned end = parent == tree ? 3 : 4;
    while (parent->cursor < end) {
        TEST_ITEM *child = &tree[++parent->cursor];
        if (!child->name) continue;
        PCWSTR name = parent == tree ? child->name : wcsrchr(child->name,L'\\')+1;
        FILE_ID_BOTH_DIR_INFO *item = data;
        DWORD length = (DWORD)(wcslen(name)*sizeof(WCHAR));
        if (kind != FileIdBothDirectoryInfo || bytes < sizeof(*item)+length) abort();
        memset(item, 0, sizeof(*item));
        item->FileNameLength = length;
        memcpy(item->FileName, name, length);
        item->FileAttributes = child == &tree[3] ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        item->EndOfFile.QuadPart = child->size;
        return TRUE;
    }
    SetLastError(ERROR_NO_MORE_FILES);
    return FALSE;
}

static HANDLE WINAPI test_root(LPCSTR drive, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                               DWORD creation, DWORD flags, HANDLE template_file)
{
    batches = tree[0].cursor = 0;
    if (strcmp(drive, "C:\\") || access != FILE_LIST_DIRECTORY || creation != OPEN_EXISTING ||
        share != SHARE_ALL || sa || flags != FILE_FLAG_BACKUP_SEMANTICS || template_file)
        return INVALID_HANDLE_VALUE;
    return tree;
}

static NTSTATUS NTAPI test_relative(PHANDLE result, ACCESS_MASK access, POBJECT_ATTRIBUTES attrs,
                                    PIO_STATUS_BLOCK io, ULONG share, ULONG flags)
{
    (void)io;
    if (attrs->RootDirectory != tree || !(attrs->Attributes & OBJ_DONT_REPARSE) ||
        !(flags & FILE_SYNCHRONOUS_IO_NONALERT) ||
        share != (access & GENERIC_WRITE ? FILE_SHARE_READ : SHARE_ALL)) return -1;
    for (unsigned i=1; i<ARRAYSIZE(tree); ++i) {
        TEST_ITEM *item = tree+i;
        if (!item->name || wcscmp(item->name, attrs->ObjectName->Buffer) ||
            attrs->ObjectName->Length != wcslen(item->name)*sizeof(WCHAR)) continue;
        if (flags & FILE_DIRECTORY_FILE) {
            if (i != 3) return -1;
            item->cursor = 3;
        } else {
            if (i == 3 || pending || !(flags & FILE_NON_DIRECTORY_FILE)) return -1;
            pending = item;
            position = INVALID_SET_FILE_POINTER;
        }
        *result = item;
        return 0;
    }
    return -1;
}

static BOOL test_refresh(VOLUME *v)
{
    HANDLE root = open_root(v);
    BOOL ok = root != INVALID_HANDLE_VALUE && refresh(v, root);
    if (root != INVALID_HANDLE_VALUE)
        CloseHandle(root);
    return ok;
}
#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            fprintf(stderr, "check failed at line %d\n", __LINE__);                                \
            return 1;                                                                              \
        }                                                                                          \
    } while (0)

static REQUEST request;
static BYTE mapped_buffer[512], pair[1024];
static BYTE packet[10];
static WORD WINAPI test_ds(void)
{
    return 0x100;
}
static WORD WINAPI test_si(void)
{
    return 0;
}
static BYTE *__cdecl test_map(ULONG address, ULONG size, BYTE mode)
{
    (void)mode;
    if (address == 0x1000000 && size == sizeof(request))
        return (BYTE *)&request;
    if ((address == 0x2000400 || address == 0x2000600) && size == 512)
        return pair + (address - 0x2000400);
    if (address == 0x2000000 && size == 512)
        return mapped_buffer;
    if ((address == 0x1000010 || address == 0x100fff7) && size == 10)
        return packet;
    return NULL;
}

static int check_index(void)
{
    SCAN *work = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*work));
    WCHAR path[MAX_PATH];
    unsigned probes = 0;
    CHECK(work);
    work->vacant = work->volume.node_count = 1;
    for (unsigned i = 1; i < NFILES; ++i)
    {
        CHECK(swprintf_s(path, MAX_PATH, L"C:\\WINDOWS\\SYSTEM\\F%07u.DLL", i) > 0);
        CHECK(scan_slot(work, path) == i);
    }
    CHECK(!scan_slot(work, L"C:\\FULL"));
    for (unsigned i = NFILES - 1; i; --i)
    {
        CHECK(swprintf_s(path, MAX_PATH, L"c:\\windows\\system\\f%07u.dll", i) > 0);
        CHECK(scan_slot(work, path) == i);
    }
    probes = comparisons;
    CHECK(probes > NFILES && probes < 5 * NFILES);
    HeapFree(GetProcessHeap(), 0, work);
    printf("PASS: dense path index, collisions and case folding: %u comparisons\n", probes);
    return 0;
}

static int check_refresh(VOLUME *v)
{
    VOLUME *before;
    unsigned n, first, tail, pass;
    tree[2].name = L"GROW.DAT";
    tree[2].size = 2 * CLUSTER_BYTES;
    CHECK(test_refresh(v));
    for (n = 1; n < v->node_count; n++)
        if (!wcscmp(v->nodes[n].path, tree[2].name))
            break;
    CHECK(n < v->node_count && v->nodes[n].allocated == 2);
    first = v->nodes[n].first;
    tail = v->nodes[n].last;
    tree[2].size = 512;
    CHECK(test_refresh(v));
    CHECK(v->nodes[n].first == first && v->nodes[n].allocated == 1);
    CHECK(v->fat[first] == 0xffff && !v->fat[tail] && !v->owner[tail]);
    tree[2].size = 0;
    CHECK(test_refresh(v));
    CHECK(!v->nodes[n].first && !v->nodes[n].last && !v->nodes[n].allocated);
    CHECK(!v->fat[first] && !v->owner[first]);
    tree[2].name = L"RENAMED.DAT";
    CHECK(test_refresh(v) && !v->nodes[n].path[0]);
    tree[2].name = NULL;
    CHECK(test_refresh(v));
    /* Repeated create/delete reuses both node slots and clusters. */
    for (pass = 0; pass < 3; pass++)
    {
        tree[2].name = L"GROW.DAT";
        tree[2].size = 512;
        CHECK(test_refresh(v));
        CHECK(v->nodes[n].first == first);
        tree[2].name = NULL;
        CHECK(test_refresh(v));
        CHECK(!v->fat[first] && !v->nodes[n].path[0]);
    }
    before = HeapAlloc(GetProcessHeap(), 0, sizeof(*before));
    CHECK(before);
    memcpy(before, v, sizeof(*before));
    fail_allocation = TRUE;
    /* A lone boot sector needs no refresh, but a read spanning the FAT does. */
    TRANSFER boot = {0, 1, 0x2000000, FALSE};
    CHECK(transfer_sectors(v, &boot) && !memcmp(mapped_buffer, v->mbr, 512));
    boot.lba = PART;
    CHECK(transfer_sectors(v, &boot) && !memcmp(mapped_buffer, v->vbr, 512));
    boot.buffer = 0x2000400;
    boot.count = 2;
    CHECK(!transfer_sectors(v, &boot));
    CHECK(!test_refresh(v) && !memcmp(v, before, sizeof(*v)));
    fail_allocation = FALSE;
    CHECK(transfer_sectors(v, &boot) && !memcmp(pair, v->vbr, 512));
    CHECK(!memcmp(pair + 512, v->fat, 512));
    memcpy(before, v, sizeof(*before));
    fail_enumeration = TRUE;
    CHECK(!test_refresh(v));
    CHECK(!memcmp(v, before, sizeof(*v)));
    fail_enumeration = FALSE;
    CHECK(test_refresh(v));
    /* Size rounding must reject the former 32-bit-overflow case. */
    before->node_count = 2;
    before->nodes[1].live = TRUE;
    before->nodes[1].attrs = 0;
    before->nodes[1].size = 0xfffff000;
    CHECK(!resize_chains(before));
    HeapFree(GetProcessHeap(), 0, before);
    puts("PASS: shrink, zero length, deletion/reuse, failed scan rollback, oversize rejection");
    return 0;
}

static UCHAR __cdecl no_drives(UCHAR drive) { (void)drive; return DRIVE_UNKNOWN; }
static UCHAR __cdecl test_drive_type(UCHAR drive)
{
    if (drive == 2) return DRIVE_FIXED;
    if (drive == 5) return DRIVE_REMOVABLE;
    return drive == 3 ? DRIVE_CDROM : DRIVE_UNKNOWN;
}
static int check_session(void)
{
    BYTE sector[512];
    release_volumes();
    g_drive_type = no_drives;
    CHECK(!initialize_volumes() && !volume_count);
    g_drive_type = test_drive_type;
    CHECK(initialize_volumes());
    CHECK(volume_count == 2 && volumes[2] && volumes[5] && !volumes[3]);
    /* A populated installation larger than 252 MiB must fit the FAT view. */
    volumes[2]->node_count = 2;
    volumes[2]->nodes[1].live = TRUE;
    volumes[2]->nodes[1].size = 300u * 1024u * 1024u;
    CHECK(resize_chains(volumes[2]));
    CHECK(volumes[2]->nodes[1].allocated == 300u * 1024u * 1024u / CLUSTER_BYTES);
    CHECK(*(DWORD *)(volumes[2]->vbr + 32) == DATA + (CLUSTERS - 2) * SPC);
    CHECK(PART + *(DWORD *)(volumes[2]->vbr + 32) <= 1024u * 16u * 63u);
    CHECK(!volumes[2]->nodes[0].path[0]);
    CHECK(!initialize_volumes());
    memcpy(sector,volumes[2]->mbr,512);
    sector[0]=0x42;
    CHECK(write_sector(volumes[2],NULL,0,sector));
    CHECK(read_sector(volumes[2],NULL,0,sector) && sector[0]==0x42);
    CHECK(volumes[5]->mbr[0]==0);
    release_volumes();
    CHECK(initialize_volumes() && volumes[2]->mbr[0]==0);
    CHECK(volume_count==2);
    release_volumes();
    CHECK(!volume_count && !ready && !volumes[2] && !volumes[5]);
    puts("PASS: provider drive enumeration, in-memory boot read/write, session reset and release");
    return 0;
}
int wmain(int argc, WCHAR **argv)
{
    VOLUME *v;
    BYTE block[512], actual[512], boot[1024];
    DWORD got, lba;
    unsigned n;
    WIN32_FIND_DATAW name = {0};
    char encoded[11];
    CHECK(argc == 2 && !wcscmp(argv[1], L"--unit"));
    CHECK(check_session() == 0);
    CHECK(check_index() == 0);
    HANDLE root;
    g_open_root = test_root;
    g_open_relative = test_relative;
    v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*v));
    CHECK(v);
    v->node_count = 1;
    v->next_cluster = 2;
    v->letter = 2;
    v->bios = 0x80;
    volumes[2] = v;
    volume_count = 1;
    CHECK(GetOEMCP() == 437); /* Explicit fixture encoding for the selected names. */
    root = open_root(v);
    CHECK(root != INVALID_HANDLE_VALUE);
    memset(block, 0x5a, sizeof(block));
    memcpy(tree[1].sector, block, sizeof(block));
    CHECK(test_refresh(v));
    for (n = 1; n < v->node_count; n++)
        if (!wcscmp(v->nodes[n].path, tree[1].name))
            break;
    CHECK(n < v->node_count);
    CHECK((BYTE)v->nodes[n].name[0] == 0xb0 && (BYTE)v->nodes[n].name[1] == 0xb2);
    lba = PART + DATA + (v->nodes[n].first - 2) * SPC;
    CHECK(read_sector(v, root, lba, actual) && !memcmp(actual, block, 512));
    CHECK(read_sector(v, root, PART + TOTAL - 1, actual));
    for (got = 0; got < sizeof(actual); got++) CHECK(actual[got] == 0);
    g_ds = test_ds;
    g_si = test_si;
    g_map = test_map;
    ready = TRUE;
    request.kind = 0x13;
    request.ax = 0x0201;
    request.cx = 1;
    request.dx = 0x80;
    request.es = 0x200;
    FatDispatch();
    CHECK(request.status == 0);
    memset(mapped_buffer, 0x7c, 512);
    request.ax = 0x0201;
    request.cx = 0;
    request.dx = 0x180;
    FatDispatch();
    CHECK(request.status != 0 && mapped_buffer[0] == 0x7c);
    request.ax = 0x0201;
    request.cx = 1;
    request.dx = 0x1080;
    FatDispatch();
    CHECK(request.status != 0 && mapped_buffer[0] == 0x7c);
    request.ax = 0x0501;
    request.cx = 1;
    request.dx = 0x80;
    FatDispatch();
    CHECK(request.status != 0 && mapped_buffer[0] == 0x7c);
    request.kind = 0x25;
    request.ax = 2;
    request.cx = 0xffff;
    request.ds = 0x100;
    request.bx = 0x10;
    dword(packet, 0xffffffc1);
    word(packet + 4, 1);
    dword(packet + 6, 0x2000000);
    FatDispatch();
    CHECK(request.status != 0 && mapped_buffer[0] == 0x7c);

    /* Test the inclusive last sector, overrun and failed second mapping. */
    dword(packet, TOTAL - 1);
    FatDispatch();
    CHECK(!request.status && !request.ax && mapped_buffer[0] == 0);
    request.ax = 2;
    word(packet + 4, 2);
    memset(mapped_buffer, 0x7c, 512);
    FatDispatch();
    CHECK(request.status && request.ax == 2 && mapped_buffer[0] == 0x7c);
    dword(packet, 0);
    FatDispatch();
    CHECK(request.status && request.ax == 2 && !memcmp(mapped_buffer, v->vbr, 512));
    word(packet + 4, 1);
    dword(packet + 6, 0x200fe01);
    FatDispatch();
    CHECK(request.status && request.ax == 2);
    dword(packet + 6, 0x2000000);
    request.bx = 0xfff7;
    FatDispatch();
    CHECK(request.status && request.ax == 2);
    request.bx = 0x10;
    fail_enumeration = TRUE;
    FatDispatch();
    CHECK(!request.status && !memcmp(mapped_buffer, v->vbr, 512));
    request.ax = 2;
    dword(packet, 1); /* Unlike the VBR, the FAT needs the live directory. */
    FatDispatch();
    CHECK(request.status && request.ax == 2);
    fail_enumeration = FALSE;

    memset(block, 0xa6, 512);
    CHECK(write_sector(v, root, lba, block));
    CHECK(!pending && !memcmp(tree[1].sector, block, 512));
    CHECK(read_sector(v, root, lba, actual) && !memcmp(actual, block, 512));
    /* Growth beyond the real file, FAT edits and unavailable sectors must fail. */
    CHECK(!write_sector(v, root, lba + 1, block));
    CHECK(!write_sector(v, root, PART + 1, block));
    CHECK(!read_sector(v, root, 1, actual));
    CHECK(!read_sector(v, root, PART + TOTAL, actual));
    CHECK(read_sector(v, root, lba, actual) && !memcmp(actual, block, 512));
    word(v->mbr + 510, 0xaa55);
    word(v->vbr + 11, 512);
    word(v->vbr + 510, 0xaa55);
    memcpy(block, v->mbr, 512);
    block[0] = 0x33;
    CHECK(write_sector(v, root, 0, block));
    memcpy(block, v->vbr, 512);
    block[3] = 'T';
    CHECK(write_sector(v, root, PART, block));
    CHECK(read_sector(v, root, PART, actual) && !memcmp(actual, block, 512));
    memcpy(boot, v->mbr, 512);
    memcpy(boot + 512, v->vbr, 512);
    block[11] ^= 1;
    CHECK(!write_sector(v, root, PART, block));
    memcpy(block, v->mbr, 512);
    block[446] ^= 1;
    CHECK(!write_sector(v, root, 0, block));
    CHECK(!memcmp(boot, v->mbr, 512) && !memcmp(boot + 512, v->vbr, 512));
    /* An unrepresentable OEM name is rejected, never silently substituted. */
    wcscpy_s(name.cFileName, MAX_PATH, L"\xD83D\xDE00.DAT");
    CHECK(!short_name(&name, encoded));
    wcscpy_s(name.cFileName, MAX_PATH, L"MINI.CAB.BAK");
    CHECK(!short_name(&name, encoded));
    wcscpy_s(name.cAlternateFileName, 14, L"MINICA~1.BAK");
    CHECK(short_name(&name, encoded) && !memcmp(encoded, "MINICA~1BAK", 11));
    name.cAlternateFileName[0] = 0;
    wcscpy_s(name.cFileName, MAX_PATH, L"\x03c3.DAT");
    CHECK(short_name(&name, encoded) && (BYTE)encoded[0] == 0x05);
    /* A non-C DOS letter and a separate BIOS disk must share exactly one state. */
    {
        VOLUME *other = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*other));
        CHECK(other);
        memcpy(other, v, sizeof(*other));
        other->letter = 5;
        other->bios = 0x81;
        other->vbr[36] = 0x81;
        other->vbr[39] = 0xf5;
        other->mbr[0] = 0x55;
        volumes[5] = other;
        volume_count = 2;
        request.kind = 0x13;
        request.ax = 0x0201;
        request.cx = 1;
        request.dx = 0x181;
        request.es = 0x200;
        request.bx = 0;
        FatDispatch();
        CHECK(!request.status && mapped_buffer[36] == 0x81 && mapped_buffer[39] == 0xf5);
        request.kind = 0x25;
        request.ax = 5;
        request.cx = 1;
        request.dx = 0;
        request.ds = 0x200;
        FatDispatch();
        CHECK(!request.status && mapped_buffer[36] == 0x81 && mapped_buffer[39] == 0xf5);
        mapped_buffer[3] = 'F';
        request.kind = 0x26;
        request.ax = 5;
        FatDispatch();
        CHECK(!request.status && other->vbr[3] == 'F' && v->vbr[3] == 'T');
        request.kind = 0x13;
        request.ax = 0x0800;
        request.dx = 0x81;
        FatDispatch();
        CHECK(!request.status && request.dx == 0x0f02);
        request.kind = 0x13;
        request.ax = 0x0301;
        request.dx = 0x82;
        request.cx = 1;
        FatDispatch();
        CHECK(request.status);
        request.kind = 0x26;
        request.ax = 4;
        request.cx = 1;
        request.dx = 0;
        FatDispatch();
        CHECK(request.status && v->vbr[3] == 'T' && other->vbr[3] == 'F');
        HeapFree(GetProcessHeap(), 0, other);
        volumes[5] = NULL;
    }
    request.kind = 0x21;
    request.ax = 0x3d00;
    request.ds = 0x300;
    request.dx = 0xfffe;
    FatDispatch();
    CHECK(request.status != 0);
    CHECK(CloseHandle(root));
    /* A nested Unicode leaf must be read relative to the guest mapping.
     * F: has no mapping here, even if it had a copy of C:'s cluster table. */
    tree[3].name = L"SUB";
    memset(block, 0x3a, sizeof(block));
    memcpy(tree[4].sector, block, sizeof(block));
    CHECK(test_refresh(v));
    for (n = 1; n < v->node_count; n++)
        if (!wcscmp(v->nodes[n].path, L"SUB\\\x2591.DAT"))
            break;
    CHECK(n < v->node_count && v->nodes[n].parent);
    {
        TRANSFER t = {PART + DATA + (v->nodes[n].first - 2) * SPC, 1, 0x2000000, FALSE};
        CHECK(transfer_sectors(v, &t) && !memcmp(mapped_buffer, block, sizeof(block)));
        v->letter = 5;
        CHECK(!transfer_sectors(v, &t));
        v->letter = 2;
    }
    tree[3].name = NULL;
    CHECK(test_refresh(v));
    CHECK(check_refresh(v) == 0);
    puts("PASS: multi-volume DOS/BIOS identity, unknown-drive rejection, separate boot "
         "session state; OEM names, Unicode paths, mapped sector write/readback, private boot "
         "session state, rejected unsupported writes");
    return 0;
}
