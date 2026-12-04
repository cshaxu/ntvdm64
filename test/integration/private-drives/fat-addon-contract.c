/* Native contract checks for the test VDD; no guest execution or volume I/O. */
#include <windows.h>
static BOOL fail_enumeration;
static BOOL WINAPI checked_find_next(HANDLE search, LPWIN32_FIND_DATAW data);
#define FindNextFileW checked_find_next
#include "../../../src/addon/fatadd/fatadd.c"
#undef FindNextFileW
static BOOL WINAPI checked_find_next(HANDLE search, LPWIN32_FIND_DATAW data)
{
    if (fail_enumeration)
    {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    return FindNextFileW(search, data);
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
static BYTE mapped_buffer[512];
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
    if (address == 0x2000000 && size == 512)
        return mapped_buffer;
    if (address == 0x1000010 && size == 10)
        return packet;
    return NULL;
}

static int check_refresh(VOLUME *v)
{
    WCHAR path[MAX_PATH];
    HANDLE file;
    VOLUME *before;
    unsigned n, first, tail, pass;
    CHECK(swprintf_s(path, MAX_PATH, L"%s\\GROW.DAT", v->nodes[0].path) > 0);
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(SetFilePointer(file, 2 * CLUSTER_BYTES, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER);
    CHECK(SetEndOfFile(file));
    CHECK(CloseHandle(file));
    CHECK(refresh(v));
    for (n = 1; n < v->node_count; n++)
        if (!wcscmp(v->nodes[n].path, path))
            break;
    CHECK(n < v->node_count && v->nodes[n].allocated == 2);
    first = v->nodes[n].first;
    tail = v->nodes[n].last;
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(SetFilePointer(file, 512, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER);
    CHECK(SetEndOfFile(file));
    CHECK(CloseHandle(file));
    CHECK(refresh(v));
    CHECK(v->nodes[n].first == first && v->nodes[n].allocated == 1);
    CHECK(v->fat[first] == 0xffff && !v->fat[tail] && !v->owner[tail]);
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(CloseHandle(file));
    CHECK(refresh(v));
    CHECK(!v->nodes[n].first && !v->nodes[n].last && !v->nodes[n].allocated);
    CHECK(!v->fat[first] && !v->owner[first]);
    CHECK(DeleteFileW(path));
    CHECK(refresh(v));
    CHECK(!v->nodes[n].path[0]);
    /* Repeated create/delete reuses both node slots and clusters. */
    for (pass = 0; pass < 3; pass++)
    {
        file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
        CHECK(file != INVALID_HANDLE_VALUE);
        CHECK(SetFilePointer(file, 512, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER);
        CHECK(SetEndOfFile(file));
        CHECK(CloseHandle(file));
        CHECK(refresh(v));
        CHECK(v->nodes[n].first == first);
        CHECK(DeleteFileW(path));
        CHECK(refresh(v));
        CHECK(!v->fat[first] && !v->nodes[n].path[0]);
    }
    before = HeapAlloc(GetProcessHeap(), 0, sizeof(*before));
    CHECK(before);
    memcpy(before, v, sizeof(*before));
    fail_enumeration = TRUE;
    CHECK(!refresh(v));
    CHECK(!memcmp(v, before, sizeof(*v)));
    fail_enumeration = FALSE;
    CHECK(refresh(v));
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

static int check_configuration(const WCHAR *directory)
{
    WCHAR root[MAX_PATH], config[MAX_PATH], state[MAX_PATH], path[MAX_PATH], normalized[MAX_PATH];
    HANDLE file;
    DWORD written;
    BYTE byte = 0x42;
    CHECK(GetFullPathNameW(directory, MAX_PATH, root, NULL) < MAX_PATH);
    CHECK(swprintf_s(config, MAX_PATH, L"%s.ini", root) > 0);
    CHECK(swprintf_s(state, MAX_PATH, L"%s-config-state", root) > 0);
    CHECK(CreateDirectoryW(state, NULL));
    CHECK(WritePrivateProfileStringW(L"Storage", L"Directory", state, config));
    CHECK(WritePrivateProfileStringW(L"Volumes", L"C", root, config));
    CHECK(!configured_directory(L"O:\\", normalized));
    CHECK(!configured_directory(L"relative", normalized));
    CHECK(!configured_directory(L"\\\\.\\PhysicalDrive0", normalized));
    release_volumes();
    CHECK(initialize_volumes(config)); /* No test marker, test path or log required. */
    CHECK(volume_count == 1 && volumes[2] && !volumes[3]);
    CHECK(!initialize_volumes(config)); /* Do not replace a live mount. */
    CHECK(swprintf_s(path, MAX_PATH, L"%s\\fatadd.lock", state) > 0);
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(file == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION);
    volumes[2]->mbr[0] = byte;
    CHECK(persist_boot(volumes[2], volumes[2]->mbr, volumes[2]->vbr));
    release_volumes();
    CHECK(initialize_volumes(config) && volumes[2]->mbr[0] == byte);
    release_volumes();
    CHECK(swprintf_s(path, MAX_PATH, L"%s\\C.boot", state) > 0);
    file = CreateFileW(path, FILE_APPEND_DATA, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file, &byte, 1, &written, NULL) && written == 1);
    CHECK(CloseHandle(file));
    CHECK(!initialize_volumes(config));
    CHECK(!volume_count && state_lock == INVALID_HANDLE_VALUE);
    CHECK(DeleteFileW(path));
    CHECK(WritePrivateProfileStringW(L"Volumes", L"D", L"O:\\", config));
    CHECK(!initialize_volumes(config) && !volumes[2]);
    CHECK(state_lock == INVALID_HANDLE_VALUE);
    CHECK(WritePrivateProfileStringW(L"Volumes", L"D", NULL, config));
    CHECK(initialize_volumes(config));
    release_volumes();
    puts("PASS: marker-free configuration, exclusive state lifetime, boot reload, invalid state/root rollback");
    return 0;
}

int wmain(int argc, WCHAR **argv)
{
    VOLUME *v;
    WCHAR path[MAX_PATH];
    BYTE block[512], actual[512], boot[1024];
    HANDLE file;
    DWORD got, lba;
    unsigned n;
    WIN32_FIND_DATAW name = {0};
    char encoded[11];
    CHECK(argc == 2);
    v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*v));
    CHECK(v);
    v->node_count = 1;
    v->next_cluster = 2;
    v->letter = 2;
    v->bios = 0x80;
    volumes[2] = v;
    volume_count = 1;
    CHECK(GetOEMCP() == 437); /* Explicit fixture encoding for the selected names. */
    /* Refuse existing directories and keep every write beneath this test root. */
    CHECK(!wcsncmp(argv[1], L"build\\private-drives\\fat-check-", 31));
    CHECK(!wcsstr(argv[1], L"..") && !wcschr(argv[1], L':'));
    CHECK(CreateDirectoryW(argv[1], NULL));
    CHECK(swprintf_s(state_path, MAX_PATH, L"%s-state", argv[1]) > 0);
    CHECK(CreateDirectoryW(state_path, NULL));
    CHECK(wcscpy_s(v->nodes[0].path, MAX_PATH, argv[1]) == 0);
    CHECK(swprintf_s(path, MAX_PATH, L"%s-trace", argv[1]) > 0);
    CHECK(wcscpy_s(log_path, MAX_PATH, path) == 0);
    CHECK(swprintf_s(path, MAX_PATH, L"%s\\\x2591\x2593.DAT", argv[1]) > 0);
    memset(block, 0x5a, sizeof(block));
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(WriteFile(file, block, sizeof(block), &got, NULL) && got == sizeof(block));
    CHECK(CloseHandle(file));
    CHECK(refresh(v));
    for (n = 1; n < v->node_count; n++)
        if (!wcscmp(v->nodes[n].path, path))
            break;
    CHECK(n < v->node_count);
    CHECK((BYTE)v->nodes[n].name[0] == 0xb0 && (BYTE)v->nodes[n].name[1] == 0xb2);
    lba = PART + DATA + (v->nodes[n].first - 2) * SPC;
    CHECK(read_sector(v, lba, actual) && !memcmp(actual, block, 512));
    CHECK(read_sector(v, PART + TOTAL - 1, actual));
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

    memset(block, 0xa6, 512);
    CHECK(write_sector(v, lba, block));
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(ReadFile(file, actual, 512, &got, NULL) && got == 512 && !memcmp(actual, block, 512));
    CHECK(CloseHandle(file));
    CHECK(read_sector(v, lba, actual) && !memcmp(actual, block, 512));
    /* Growth beyond the real file, FAT edits and unavailable sectors must fail. */
    CHECK(!write_sector(v, lba + 1, block));
    CHECK(!write_sector(v, PART + 1, block));
    CHECK(!read_sector(v, 1, actual));
    CHECK(!read_sector(v, PART + TOTAL, actual));
    CHECK(read_sector(v, lba, actual) && !memcmp(actual, block, 512));
    word(v->mbr + 510, 0xaa55);
    word(v->vbr + 11, 512);
    word(v->vbr + 510, 0xaa55);
    memcpy(block, v->mbr, 512);
    block[0] = 0x33;
    CHECK(write_sector(v, 0, block));
    memcpy(block, v->vbr, 512);
    block[3] = 'T';
    CHECK(write_sector(v, PART, block));
    CHECK(read_sector(v, PART, actual) && !memcmp(actual, block, 512));
    CHECK(swprintf_s(path, MAX_PATH, L"%s\\C.boot", state_path) > 0);
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    CHECK(ReadFile(file, boot, sizeof(boot), &got, NULL) && got == sizeof(boot));
    CHECK(CloseHandle(file));
    CHECK(!memcmp(boot, v->mbr, 512) && !memcmp(boot + 512, v->vbr, 512));
    block[11] ^= 1;
    CHECK(!write_sector(v, PART, block));
    memcpy(block, v->mbr, 512);
    block[446] ^= 1;
    CHECK(!write_sector(v, 0, block));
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
        CHECK(swprintf_s(path, MAX_PATH, L"%s\\F.boot", state_path) > 0);
        file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        CHECK(file != INVALID_HANDLE_VALUE);
        CHECK(ReadFile(file, boot, sizeof(boot), &got, NULL) && got == sizeof(boot));
        CHECK(CloseHandle(file));
        CHECK(!memcmp(boot, other->mbr, 512) && !memcmp(boot + 512, other->vbr, 512));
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
    CHECK(check_refresh(v) == 0);
    CHECK(check_configuration(argv[1]) == 0);
    puts("PASS: multi-volume DOS/BIOS identity, unknown-drive rejection, separate boot "
         "persistence; OEM names, Unicode paths, real file write/readback, private boot "
         "persistence, rejected unsupported writes");
    return 0;
}
