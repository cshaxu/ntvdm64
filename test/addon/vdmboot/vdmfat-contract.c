#define _WIN32_WINNT 0x0A00
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <winioctl.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Count the actual host operations and inject failures in the local build.
   Cold readback uses the separately linked production DLL. */
typedef enum { NO_FAULT, DISK_FULL, SHORT_WRITE, FLUSH_FAILED } FAULT;
static FAULT fault;
static unsigned writes, flushes;
static BOOL WINAPI write_fault(HANDLE h, LPCVOID buf, DWORD bytes, LPDWORD out, LPOVERLAPPED ov)
{
    ++writes;
    if (fault == SHORT_WRITE) {
        fault = NO_FAULT;
        return WriteFile(h, buf, bytes - 1, out, ov);
    }
    if (fault != DISK_FULL) return WriteFile(h, buf, bytes, out, ov);
    SetLastError(ERROR_DISK_FULL);
    fault = NO_FAULT;
    return FALSE;
}
static BOOL WINAPI flush_fault(HANDLE h)
{
    ++flushes;
    if (fault != FLUSH_FAILED) return FlushFileBuffers(h);
    SetLastError(ERROR_WRITE_FAULT);
    fault = NO_FAULT;
    return FALSE;
}
#define WriteFile write_fault
#define FlushFileBuffers flush_fault
#include "../../../src/addon/vdmboot/vdmfat/vdmfat.c"
#undef FlushFileBuffers
#undef WriteFile

static struct { WORD kind, ax, bx, cx, dx, ds, es, status; char root[128]; } packet;
static char lfn_name[MAX_PATH], lfn_directory[67];
static BYTE first_page[MAX_PATH];
static WORD split;
static BYTE sector[4096];
WORD WINAPI getDS(void) { return 0x1200; }
WORD WINAPI getSI(void) { return 0x100; }
BYTE *WINAPI MGetVdmPointer(ULONG address, ULONG bytes, BYTE protected_mode)
{
    if (protected_mode) abort();
    if (address == 0x12000100 && bytes == 16) return (BYTE *)&packet;
    if (address == 0x12000110 && bytes == 128) return (BYTE *)packet.root;
    if (address == 0x12000110 && bytes == 4) return (BYTE *)packet.root;
    if (address == 0x12100000 && bytes == MAX_PATH) return (BYTE *)lfn_name;
    if (address == 0x12200000 && bytes == 67) return (BYTE *)lfn_directory;
    if (address == 0x1f001000u - split && bytes == split) return first_page;
    if (address == 0x1f001000 && bytes + split == MAX_PATH) return (BYTE *)lfn_name + split;
    if (address == 0x2fff000f && bytes == 1) return (BYTE *)lfn_directory;
    if (address == 0x2fff0010 && bytes == 66) return (BYTE *)lfn_directory + 1;
    if (address >= 0x12001000 && address < 0x12002000 && !(address % 512) && bytes == 512)
        return sector + (address - 0x12001000);
    abort();
}

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "VDMFAT line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static unsigned u32(const BYTE *p) { return u16(p) | (u16(p + 2) << 16); }

typedef void (WINAPI *vdd_entry)(void);
static HANDLE lfn_request(vdd_entry serve, WORD action, WORD status)
{
    DWORD cds = 0x12200000;
    packet.kind = 5;
    packet.ax = 936;
    packet.bx = 0x42;
    packet.cx = packet.ds = 0;
    packet.dx = action;
    packet.es = 0x1210;
    if (action == 1 && !status) {
        /* Reopen from non-contiguous V86 pages. Split a CP936 character,
           and put the CDS drive letter at the last byte of another page. */
        split = 1;
        while (split < MAX_PATH && (BYTE)lfn_name[split - 1] < 0x80) ++split;
        CHECK(split < MAX_PATH);
        memcpy(first_page, lfn_name, split);
        packet.es = 0x1f00;
        packet.ds = (WORD)(0x1000 - split);
        cds = 0x2fff000f;
    }
    memcpy(packet.root, &cds, sizeof cds);
    serve();
    CHECK(packet.status == status);
    return status ? INVALID_HANDLE_VALUE : (HANDLE)(ULONG_PTR)MAKELONG(packet.bx, packet.ax);
}

static void redirected_open(vdd_entry serve, const WCHAR *volume)
{
    WCHAR path[MAX_PATH], child[MAX_PATH];
    CHECK(swprintf_s(path, MAX_PATH, L"%ls-\x6d4b\x8bd5 Folder", volume) > 0);
    CHECK(CreateDirectoryW(path, NULL));
    CHECK(swprintf_s(child, MAX_PATH, L"%ls\\Long \x6587\x4ef6.txt", path) > 0);
    CHECK(WideCharToMultiByte(936, 0, child, -1, lfn_name, sizeof lfn_name, NULL, NULL));
    size_t prefix = 3;
    for (size_t i = 3; i < sizeof lfn_directory && lfn_name[i]; ++i)
        if (lfn_name[i] == '\\') prefix = i;
    memcpy(lfn_directory, lfn_name, prefix);
    lfn_directory[prefix] = 0;
    HANDLE file = lfn_request(serve, 0x10, 0);
    DWORD count;
    CHECK(packet.dx == 2 && WriteFile(file, "X", 1, &count, NULL) && count == 1 && CloseHandle(file));
    CHECK(GetFileAttributesW(child) != INVALID_FILE_ATTRIBUTES);
    char full[MAX_PATH];
    strcpy_s(full, sizeof full, lfn_name);
    const char *relative = full + prefix + (prefix > 3);
    const char *forms[] = {full + 2, relative, relative};
    for (unsigned i = 0; i < ARRAYSIZE(forms); ++i) {
        size_t skip = i == 2 ? 2 : 0;
        memcpy(lfn_name, full, skip);
        strcpy_s(lfn_name + skip, sizeof lfn_name - skip, forms[i]);
        file = lfn_request(serve, 1, 0);
        CHECK(packet.dx == 1 && packet.cx == 1 && !packet.es && CloseHandle(file));
    }
    CHECK(DeleteFileW(child) && RemoveDirectoryW(path));
    CHECK(swprintf_s(child, MAX_PATH, L"%ls\\COMMAND.COM", volume) > 0);
    CHECK(WideCharToMultiByte(936, 0, child, -1, lfn_name, sizeof lfn_name, NULL, NULL));
    lfn_request(serve, 1, ERROR_ACCESS_DENIED);
}

static BOOL transfer(vdd_entry serve, unsigned lba, WORD command, WORD offset)
{
    unsigned cylinder = lba / (32 * 63);
    packet.kind = 0x13;
    packet.ax = command;
    packet.es = 0x1200;
    packet.bx = 0x1000;
    packet.ds = offset;
    packet.cx = (WORD)((cylinder << 8) | ((cylinder >> 2) & 0xc0) | (lba % 63 + 1));
    packet.dx = (WORD)(((lba / 63 % 32) << 8) | 0x80);
    serve();
    return !packet.status;
}

static BOOL read_sector(vdd_entry serve, unsigned lba)
{
    return transfer(serve, lba, 0x201, 0);
}

static BOOL write_sector(vdd_entry serve, unsigned lba)
{
    return transfer(serve, lba, 0x301, 0);
}

static BOOL flush_volume(vdd_entry serve)
{
    packet.kind = 2;
    packet.status = 0;
    serve();
    return !packet.status;
}

static unsigned verify_volume(vdd_entry serve, const WCHAR *name, BOOL small_disk)
{
    unsigned cylinders = small_disk ? 20 : 1024, spc = small_disk ? 4 : 64;
    unsigned total = 32 * 63 * cylinders, fat = small_disk ? 40 : 126;
    unsigned directory = 64 + fat * 2, data = directory + 32;
    unsigned clusters = (total - data) / spc;
    CHECK(packet.ds == directory && packet.es == data);
    CHECK((packet.cx | ((unsigned)packet.dx << 16)) == total - 63);
    CHECK(read_sector(serve, 0) && u16(sector + 510) == 0xaa55);
    CHECK(sector[446] == 0x80 && sector[450] == (small_disk ? 4 : 6));
    CHECK(u32(sector + 454) == 63 && u32(sector + 458) == total - 63);
    CHECK(sector[447] == 1 && u16(sector + 448) == 1 && sector[451] == 31);
    CHECK((sector[452] & 63) == 63 && (sector[453] | ((unsigned)(sector[452] & 0xc0) << 2)) == cylinders - 1);
    CHECK(read_sector(serve, 63) && u16(sector + 510) == 0xaa55);
    CHECK(u16(sector + 11) == 512 && sector[13] == spc && u16(sector + 14) == 1);
    CHECK(sector[16] == 2 && u16(sector + 17) == 512 && sector[21] == 0xf8 && u16(sector + 22) == fat);
    CHECK(u16(sector + 24) == 63 && u16(sector + 26) == 32 && u16(sector + 28) == 63);
    if (small_disk)
        CHECK(u16(sector + 19) == total - 63);
    else {
        /* DOS 6.22's second loader tests the OEM version before trusting the BPB. */
        CHECK(!memcmp(sector + 3, "MSDOS6.2", 8) && !u16(sector + 19) && u32(sector + 32) == total - 63);
    }

    /* Account for every allocated cluster, including the subdirectory. */
    unsigned kernel = 2 + (40774 + spc * 512 - 1) / (spc * 512);
    unsigned folder = kernel + 2, file = folder + 1, last = file + 71 / spc;
    CHECK(fat * 256 >= clusters + 2 && last <= clusters + 1);
    for (unsigned i = 0; i < fat; ++i) {
        BYTE copy[512];
        CHECK(read_sector(serve, 64 + i));
        memcpy(copy, sector, sizeof copy);
        CHECK(read_sector(serve, 64 + fat + i) && !memcmp(copy, sector, sizeof copy));
        for (unsigned j = 0; j < 256; ++j) {
            unsigned n = i * 256 + j;
            unsigned expected = n == 0 ? 0xfff8 : n > last ? 0 :
                (n >= 2 && n < kernel - 1) || (n >= file && n < last) ? n + 1 : 0xffff;
            CHECK(u16(sector + 2 * j) == expected);
        }
    }
    CHECK(read_sector(serve, directory));
    CHECK(!memcmp(sector, "IO      SYS", 11) && u16(sector + 26) == 2);
    CHECK(!memcmp(sector + 32, "MSDOS   SYS", 11) && u16(sector + 58) == kernel);
    CHECK(!memcmp(sector + 64, "COMMAND COM", 11) && u16(sector + 90) == kernel + 1);
    CHECK(!memcmp(sector + 96, "DIR        ", 11) && u16(sector + 122) == folder);
    CHECK(read_sector(serve, data + (kernel - 2) * spc));
    if (!small_disk) CHECK(sector[9] == 6 && sector[10] == 22);
    CHECK(read_sector(serve, data + (folder - 2) * spc));
    CHECK(!memcmp(sector, ".          ", 11) && u16(sector + 26) == folder);
    CHECK(!memcmp(sector + 32, "..         ", 11) && u16(sector + 58) == 0);
    CHECK(!memcmp(sector + 64, "DATA    BIN", 11) && u16(sector + 90) == file && u32(sector + 92) == 71 * 512 + 13);

    /* Sector 63 of DATA.BIN is the last in a cluster in both profiles.
       Deny its first read, then check the 4 KiB page and the final partial sector. */
    unsigned start = data + (file - 2) * spc + 63;
    HANDLE lock = CreateFileW(name, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(lock != INVALID_HANDLE_VALUE);
    CHECK(!read_sector(serve, start));
    CHECK(CloseHandle(lock));
    CHECK(transfer(serve, start, 0x209, 0));
    for (unsigned i = 0; i < sizeof sector; ++i) CHECK(sector[i] == 63 + i / 512);
    CHECK(transfer(serve, start, 0x209, 8));
    for (unsigned i = 0; i < 512; ++i) CHECK(sector[i] == (i < 13 ? 71 : 0));

    CHECK(read_sector(serve, total - 1));
    for (unsigned i = 0; i < 512; ++i) CHECK(!sector[i]);
    CHECK(!transfer(serve, total - 1, 0x202, 0));
    CHECK(!transfer(serve, 63, 0x201, 1));
    packet.ds = 0;
    packet.cx = 0;
    serve();
    CHECK(packet.status);
    packet.cx = 1;
    packet.dx = 0x2080;
    serve();
    CHECK(packet.status);
    return start - 63;
}

static HMODULE dll;
static vdd_entry load(const WCHAR *path)
{
    dll = LoadLibraryW(path);
    CHECK(dll);
    vdd_entry begin = (vdd_entry)GetProcAddress(dll, "Begin");
    vdd_entry serve = (vdd_entry)GetProcAddress(dll, "Serve");
    CHECK(begin && serve);
    begin();
    return serve;
}

static vdd_entry remount(const WCHAR *path)
{
    CHECK(FreeLibrary(dll));
    vdd_entry serve = load(path);
    packet.kind = 0;
    serve();
    CHECK(!packet.status);
    return serve;
}

/* Starting at sector 63 crosses a cluster boundary on both volumes. The ninth sector
   is a separate BIOS page with only 13 bytes before EOF. */
static void write_batch(unsigned start)
{
    packet.kind = 0;
    Serve();
    CHECK(!packet.status);
    /* A directory update can release more than one batch at once. */
    for (unsigned i = 0; i < 16; ++i) {
        memset(sector, 47 + i, 512);
        CHECK(stage(boot, start - 16 + i, sector));
    }
    writes = flushes = 0;
    CHECK(sync(boot, FALSE) && writes == 2 && flushes == 2);
    for (unsigned i = 0; i < sizeof sector; ++i) sector[i] = (BYTE)(0x80 + i / 512);
    writes = flushes = 0;
    CHECK(transfer(Serve, start, 0x309, 0));
    CHECK(writes == 1 && flushes == 1);
    memset(sector, 0x88, 512);
    writes = flushes = 0;
    CHECK(transfer(Serve, start, 0x309, 8));
    CHECK(writes == 1 && flushes == 1);
    /* No final sync may rescue a page that was not written at batch end. */
    detach();
}

static void verify_batch(vdd_entry serve, unsigned start)
{
    CHECK(transfer(serve, start, 0x209, 0));
    for (unsigned i = 0; i < sizeof sector; ++i) {
        CHECK(sector[i] == 0x80 + i / 512);
        sector[i] = (BYTE)(63 + i / 512);
    }
    CHECK(transfer(serve, start, 0x309, 0));
    CHECK(transfer(serve, start, 0x209, 8));
    for (unsigned i = 0; i < 512; ++i) CHECK(sector[i] == (i < 13 ? 0x88 : 0));
    memset(sector, 0xa5, 13);
    CHECK(transfer(serve, start, 0x309, 8) && flush_volume(serve));
}

static void capacity(vdd_entry serve, const WCHAR *root)
{
    WCHAR path[MAX_PATH];
    CHECK(swprintf_s(path, MAX_PATH, L"%ls\\FULL.BIN", root) > 0);
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    CHECK(file != INVALID_HANDLE_VALUE);
    DWORD size = 20 * 1024 * 1024, done;
    CHECK(DeviceIoControl(file, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &done, NULL));
    CHECK(SetFilePointer(file, size, NULL, FILE_BEGIN) == size && SetEndOfFile(file));
    CHECK(CloseHandle(file));
    packet.kind = 0;
    packet.status = 0;
    serve();
    CHECK(packet.status);
    WIN32_FILE_ATTRIBUTE_DATA stat;
    CHECK(GetFileAttributesExW(path, GetFileExInfoStandard, &stat) && stat.nFileSizeLow == size);
    CHECK(DeleteFileW(path));
}

int wmain(int argc, wchar_t **argv)
{
    if (argc == 2 && !wcscmp(argv[1], L"--memory")) {
        for (int compact = 0; compact <= 1; ++compact) {
            DISK *d = calloc(1, sizeof *d);
            CHECK(d && (d->base = calloc(1, sizeof *d->base)) != NULL);
            d->live = d->maps;
            format_volume(d->base, compact);
            unsigned total = (compact ? 20u : 1024u) * 32 * 63;
            unsigned fat = compact ? 40 : 126;
            CHECK(fetch(d, 0, sector) && u32(sector+454) == 63 && u32(sector+458) == total-63);
            CHECK(fetch(d, 63, sector) && u16(sector+510) == 0xaa55);
            CHECK(sector[13] == (compact ? 4 : 64) && u16(sector+22) == fat);
            CHECK((compact ? u16(sector+19) : u32(sector+32)) == total-63);
            sector[11] ^= 1;
            CHECK(!stage(d, 63, sector) && !fetch(d, total, sector));
            unsigned start = PART + datasector(d->base);
            memset(sector, 0x51, 512);
            CHECK(stage(d, start, sector));
            sector[0]++;
            CHECK(stage(d, start, sector) && d->count == 1);
            CHECK(fetch(d, start, sector) && sector[0] == 0x52);
            CHECK(fetch(d, 64, sector) && u32(sector) == 0xfffffff8u);
            CHECK(stage(d, 64, sector) && !confirmed_free(d, 2, d->pages[start]));
            CHECK(stage(d, 64+fat, sector) && confirmed_free(d, 2, d->pages[start]));
            CHECK(stage(d, start, sector) && !confirmed_free(d, 2, d->pages[start]));
            free(d->pages[start]);
            free(d->pages[64]);
            free(d->pages[64+fat]);
            free(d->base);
            free(d);
        }
        return 0;
    }
    CHECK(argc == 5);
    vdd_entry serve = load(argv[1]);
    /* A malformed mount cannot leave a live drive. */
    memset(packet.root, 'X', sizeof packet.root);
    serve();
    if (packet.status != 1) return 3;
    memcpy(packet.root, "relative", sizeof "relative");
    const WORD requests[] = {0, 0x13, 2};
    for (unsigned i = 0; i < ARRAYSIZE(requests); ++i) {
        packet.kind = requests[i];
        packet.status = 0;
        serve();
        if (packet.status != 1) return 4;
    }
    packet.kind = 0;
    CHECK(WideCharToMultiByte(CP_OEMCP, 0, argv[4], -1, packet.root, sizeof packet.root, NULL, NULL));
    serve();
    CHECK(packet.status);
    if (!WideCharToMultiByte(CP_OEMCP, 0, argv[2], -1, packet.root, sizeof packet.root, NULL, NULL))
        return 5;
    BOOL small_disk = !wcscmp(argv[3], L"330");
    if (small_disk) capacity(serve, argv[2]);
    serve();
    CHECK(!packet.status);
    WCHAR name[MAX_PATH];
    CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\DATA.BIN", argv[2]) > 0);
    unsigned first = verify_volume(serve, name, small_disk);
    CHECK(read_sector(serve, 0));
    sector[100] = 0x66;
    CHECK(write_sector(serve, 0) && read_sector(serve, 0) && sector[100] == 0x66);
    sector[446] ^= 0x80;
    CHECK(!write_sector(serve, 0) && !write_sector(serve, 1));
    CHECK(read_sector(serve, 63));
    sector[100] = 0x77;
    CHECK(write_sector(serve, 63) && read_sector(serve, 63) && sector[100] == 0x77);
    sector[13] ^= 1;
    CHECK(!write_sector(serve, 63) && !write_sector(serve, 0));
    CHECK(read_sector(serve, 63) && sector[13] == (small_disk ? 4 : 64));
    char root[128];
    strcpy_s(root, sizeof root, packet.root);
    packet.kind = 3;
    packet.ax = 0x1117;
    WCHAR alias[MAX_PATH];
    CHECK(swprintf_s(alias, MAX_PATH, L"%ls\\DIR\\NEW.TXT", argv[4]) > 0);
    CHECK(WideCharToMultiByte(CP_OEMCP, 0, alias, -1, packet.root, sizeof packet.root, NULL, NULL));
    serve();
    CHECK(packet.status);
    redirected_open(serve, argv[2]);
    strcpy_s(packet.root, sizeof packet.root, root);

    /* A final partial sector must commit even without a directory update. */
    memset(sector, 0xa5, 512);
    CHECK(write_sector(serve, first + 71) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, first + 71));
    for (unsigned i = 0; i < 512; ++i) CHECK(sector[i] == (i < 13 ? 0xa5 : 0));

    /* A directory write can precede the new length of a growing INI.
       The intervening metadata projection must not discard the sector tail. */
    unsigned dir = first - (small_disk ? 4 : 64);
    memset(sector + 13, 0x73, 28);
    CHECK(write_sector(serve, first + 71));
    CHECK(read_sector(serve, dir) && write_sector(serve, dir));
    sector[92] = 41;
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, first + 71));
    for (unsigned i = 0; i < 512; ++i) CHECK(sector[i] == (i < 13 ? 0xa5 : i < 41 ? 0x73 : 0));
    CHECK(read_sector(serve, dir));
    sector[92] = 13;
    CHECK(write_sector(serve, dir) && flush_volume(serve));

    /* Me writes complete sectors in the last cluster past setupapi.log's
       directory size. A later close can still make those bytes visible. */
    if (!small_disk) {
        memset(sector, 0x53, 512);
        CHECK(write_sector(serve, first + 72));
        CHECK(read_sector(serve, dir) && write_sector(serve, dir));
        CHECK(read_sector(serve, first + 72) && sector[0] == 0x53);
        CHECK(flush_volume(serve));
        serve = remount(argv[1]);
        CHECK(read_sector(serve, first + 72) && !sector[0]);
        memset(sector, 0x63, 512);
        CHECK(write_sector(serve, first + 72) && flush_volume(serve));
        CHECK(read_sector(serve, first + 71) && sector[12] == 0xa5 && !sector[13]);
    }

    /* Me reserves an unlinked cluster throughout file copy. Known
       files must reach the host without declaring the disk synchronized. */
    CHECK(read_sector(serve, 64) && !u16(sector + 400));
    word(sector + 400, 0xffff);
    CHECK(write_sector(serve, 64) && write_sector(serve, 64 + (small_disk ? 40 : 126)));
    unsigned reserved = 96 + 2 * (small_disk ? 40 : 126) + 198 * (small_disk ? 4 : 64);
    memset(sector, 0x53, 512);
    CHECK(write_sector(serve, reserved));
    CHECK(read_sector(serve, first));
    sector[0] = 0x52;
    CHECK(write_sector(serve, first));
    FILE *check = _wfopen(name, L"rb");
    CHECK(check && fgetc(check) == 0x52 && !fclose(check));
    CHECK(!flush_volume(serve));
    CHECK(read_sector(serve, 64));
    word(sector + 400, 0);
    CHECK(write_sector(serve, 64) && write_sector(serve, 64 + (small_disk ? 40 : 126)));
    CHECK(read_sector(serve, first));
    sector[0] = 0;
    CHECK(write_sector(serve, first) && flush_volume(serve));

    CHECK(read_sector(serve, reserved) && !sector[0]);

    /* A temporary directory can be created and deleted entirely in DOS's
       cache. The final pair of FAT sectors confirms it stayed free. */
    sector[0] = 0x2e;
    CHECK(write_sector(serve, reserved));
    memset(sector, 0x7b, 512);
    CHECK(write_sector(serve, first + 71) && !flush_volume(serve));
    CHECK(read_sector(serve, first + 71) && sector[13] == 0x7b);
    memset(sector, 0, 512);
    memset(sector, 0xa5, 13);
    CHECK(write_sector(serve, first + 71));
    CHECK(read_sector(serve, 64) && write_sector(serve, 64) && !flush_volume(serve));
    CHECK(write_sector(serve, 64 + (small_disk ? 40 : 126)));
    CHECK(read_sector(serve, reserved) && sector[0] == 0x2e);
    CHECK(flush_volume(serve) && read_sector(serve, reserved) && !sector[0]);

    /* No allocation owns this sector. An unload must not commit it. */
    CHECK(write_sector(serve, first + 128) && !flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, first + 128) && !sector[0]);

    /* Lose power between FAT copies with a write pending against the old chain. */
    CHECK(read_sector(serve, 64));
    sector[4] ^= 1;
    CHECK(write_sector(serve, 64));
    memset(sector, 0x5a, 512);
    CHECK(write_sector(serve, first) && !flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, first) && !sector[0]);

    HANDLE lock = CreateFileW(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(lock != INVALID_HANDLE_VALUE);
    memset(sector, 0x5a, 512);
    write_sector(serve, first);
    CHECK(!flush_volume(serve));
    CHECK(CloseHandle(lock));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, first) && !sector[0]);

    /* A same-size host edit after mount must win over a stale guest write. */
    HANDLE edit = CreateFileW(name, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(edit != INVALID_HANDLE_VALUE);
    DWORD done;
    FILETIME stamp;
    CHECK(WriteFile(edit, "H", 1, &done, NULL) && done == 1);
    CHECK(DosDateTimeToFileTime(0x5021, 0, &stamp) && SetFileTime(edit, NULL, NULL, &stamp));
    CHECK(CloseHandle(edit));
    memset(sector, 0x5a, 512);
    write_sector(serve, first);
    CHECK(!flush_volume(serve));
    CHECK(FreeLibrary(dll));

    Begin();
    CHECK(g_map == MGetVdmPointer);
    const struct { FAULT cause; WORD count; } failures[] = {
        {DISK_FULL, 1}, {FLUSH_FAILED, 1},
        {DISK_FULL, 8}, {SHORT_WRITE, 8}, {FLUSH_FAILED, 8}
    };
    for (unsigned i = 0; i < ARRAYSIZE(failures); i++) {
        WORD count = failures[i].count;
        packet.kind = 0;
        Serve();
        CHECK(!packet.status && transfer(Serve, first, (WORD)(0x200 | count), 0) && sector[0] == 'H');
        fault = failures[i].cause;
        if (fault == DISK_FULL) sector[0] = 'X';
        CHECK(!transfer(Serve, first, (WORD)(0x300 | count), 0) && !fault && !flush_volume(Serve));
        detach();
    }
    write_batch(first + 63);

    /* Win9x Setup replaces SUWARN with SUCHECK in one directory write.
       Both files already have data on disk, so no pending page can rescue
       a projection which keeps the destination's previous contents. */
    const WCHAR *batch[] = {L"SUCHECK.BAT", L"SUWARN.BAT"};
    for (unsigned i = 0; i < 2; ++i) {
        CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\%ls", argv[2], batch[i]) > 0);
        FILE *out = _wfopen(name, L"wbx");
        CHECK(out && fputs(i ? "OLD" : "NEW", out) >= 0 && !fclose(out));
    }
    serve = load(argv[1]);
    packet.kind = 0;
    serve();
    CHECK(!packet.status);
    verify_batch(serve, first + 63);
    CHECK(read_sector(serve, dir));
    CHECK(!memcmp(sector + 96, "SUCHECK BAT", 11) && !memcmp(sector + 128, "SUWARN  BAT", 11));
    /* USER.~~~ can already have the new name before the old entry moves. */
    memcpy(sector + 96, "SUWARN  BAT", 11);
    CHECK(write_sector(serve, dir));
    /* Setup first saves the old destination under a third name. */
    memcpy(sector + 128, "SUFAIL  BAT", 11);
    memcpy(sector + 96, "SUWARN  BAT", 11);
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir));
    CHECK(!memcmp(sector + 96, "SUFAIL  BAT", 11) && !memcmp(sector + 128, "SUWARN  BAT", 11));
    unsigned saved = u16(sector + 96 + 26), released = u16(sector + 128 + 26);
    unsigned data = 96 + 2 * (small_disk ? 40 : 126), spc = small_disk ? 4 : 64;
    CHECK(read_sector(serve, data + (saved - 2) * spc) && !memcmp(sector, "OLD", 3));
    CHECK(read_sector(serve, data + (released - 2) * spc) && !memcmp(sector, "NEW", 3));

    /* The replacement target can be read-only, like SYSTEM.NEW. */
    CHECK(read_sector(serve, dir));
    sector[128 + 11] |= 7;
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    /* Restore the saved contents by unlinking and replacing SUWARN. */
    CHECK(released < 256 && read_sector(serve, 64));
    word(sector + 2 * released, 0);
    CHECK(write_sector(serve, 64) && write_sector(serve, 64 + (small_disk ? 40 : 126)));
    CHECK(read_sector(serve, dir));
    memcpy(sector + 96, "SUWARN  BAT", 11);
    sector[128] = 0xe5;
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !memcmp(sector + 96, "SUWARN  BAT", 11) && !sector[128]);
    CHECK(read_sector(serve, data + (u16(sector + 96 + 26) - 2) * spc));
    CHECK(!memcmp(sector, "OLD", 3));

    /* Setup marks SYSTEM.NEW read-only before writing its data sectors. */
    CHECK(read_sector(serve, dir));
    sector[96 + 11] |= 7;
    CHECK(write_sector(serve, dir));
    unsigned file = data + (u16(sector + 96 + 26) - 2) * spc;
    CHECK(read_sector(serve, file));
    memcpy(sector, "REG", 3);
    CHECK(write_sector(serve, file) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && (sector[96 + 11] & 7) == 7);
    CHECK(read_sector(serve, file) && !memcmp(sector, "REG", 3));
    CHECK(read_sector(serve, dir));
    sector[96 + 11] &= ~7;
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    /* Me reuses a deleted PNF cluster for VCM before the next flush. */
    memset(sector, 0, sizeof sector);
    CHECK(write_sector(serve, file) && read_sector(serve, dir));
    memcpy(sector + 96, "VCM        ", 11);
    sector[96 + 11] = 16;
    memset(sector + 96 + 28, 0, 4);
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !memcmp(sector + 96, "VCM        ", 11) && (sector[107] & 16));
    CHECK(FreeLibrary(dll));

    /* A single Win98 directory update replaces two occupied names. */
    for (unsigned i = 0; i < 3; ++i) {
        CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\X%u.PNF", argv[2], i) > 0);
        FILE *out = _wfopen(name, L"wbx");
        CHECK(out && fputs(i == 0 ? "ONE" : i == 1 ? "TWO" : "END", out) >= 0 && !fclose(out));
    }
    serve = load(argv[1]);
    packet.kind = 0;
    serve();
    CHECK(!packet.status && read_sector(serve, dir));
    CHECK(!memcmp(sector + 128, "X0      PNF", 11) && !memcmp(sector + 160, "X1      PNF", 11));
    for (unsigned i = 0; i < 3; i++)
        sector[129 + i * 32]++;
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    for (unsigned i = 0; i < 3; i++) {
        CHECK(read_sector(serve, dir) && sector[129 + 32 * i] == '1' + i);
        CHECK(read_sector(serve, data + (u16(sector + 154 + 32 * i) - 2) * spc));
        CHECK(!memcmp(sector, i == 0 ? "ONE" : i == 1 ? "TWO" : "END", 3));
    }
    /* This time the final occupant is freed, not renamed. */
    CHECK(read_sector(serve, dir));
    unsigned z = u16(sector + 192 + 26);
    unsigned slack = data + (z - 2) * spc + 1;
    memset(sector, 0x53, 512);
    CHECK(write_sector(serve, slack));
    CHECK(z < 256 && read_sector(serve, 64));
    word(sector + 2 * z, 0);
    CHECK(write_sector(serve, 64) && read_sector(serve, dir));
    sector[129]++;
    sector[161]++;
    sector[192] = 0xe5;
    CHECK(write_sector(serve, dir) && read_sector(serve, slack) && sector[0] == 0x53);
    CHECK(read_sector(serve, 64) && write_sector(serve, 64 + (small_disk ? 40 : 126)));
    CHECK(read_sector(serve, slack) && !sector[0] && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !sector[192]);
    CHECK(!memcmp(sector + 128, "X2      PNF", 11) && !memcmp(sector + 160, "X3      PNF", 11));
    /* Two deleted PNF files can also become a single new allocation. */
    unsigned x = u16(sector + 128 + 26), y = u16(sector + 160 + 26);
    CHECK(read_sector(serve, data + (x - 2) * spc) && !memcmp(sector, "ONE", 3));
    CHECK(read_sector(serve, data + (y - 2) * spc) && !memcmp(sector, "TWO", 3));
    CHECK(x < 256 && y < 256 && read_sector(serve, 64));
    word(sector + 2 * x, y);
    CHECK(write_sector(serve, 64));
    memset(sector, 0x61, 512);
    for (unsigned i = 0; i + 1 < spc; ++i)
        CHECK(write_sector(serve, data + (y - 2) * spc + i));
    CHECK(read_sector(serve, dir));
    memcpy(sector + 128, "XZ      TMP", 11);
    word(sector + 128 + 28, (1024 * spc) & 0xffff);
    word(sector + 128 + 30, (1024 * spc) >> 16);
    sector[160] = 0xe5;
    CHECK(write_sector(serve, dir) && read_sector(serve, 64));
    CHECK(write_sector(serve, 64 + (small_disk ? 40 : 126)) && !flush_volume(serve));
    /* Until the final replacement sector arrives both old names must survive. */
    for (unsigned i = 2; i <= 3; ++i) {
        CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\X%u.PNF", argv[2], i) > 0);
        FILE *in = _wfopen(name, L"rb");
        CHECK(in && fgetc(in) == (i == 2 ? 'O' : 'T') && !fclose(in));
    }
    memset(sector, 0x61, 512);
    CHECK(write_sector(serve, data + (y - 1) * spc - 1) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !memcmp(sector + 128, "XZ      TMP", 11));
    CHECK(read_sector(serve, data + (u16(sector + 128 + 26) - 1) * spc) && !memcmp(sector, "aaa", 3));
    CHECK(FreeLibrary(dll));

    /* Me replaces USER.DAT while its old cluster becomes a new folder. */
    for (unsigned i = 0; i < 2; i++) {
        CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\Y%u.DAT", argv[2], i) > 0);
        FILE *out = _wfopen(name, L"wbx");
        CHECK(out && fputs(i ? "OLD" : "NEW", out) >= 0 && !fclose(out));
    }
    serve = load(argv[1]);
    packet.kind = 0;
    serve();
    CHECK(!packet.status && read_sector(serve, dir));
    CHECK(!memcmp(sector + 160, "Y0      DAT", 11) && !memcmp(sector + 192, "Y1      DAT", 11));
    unsigned folder = data + (u16(sector + 218) - 2) * spc;
    memset(sector, 0, sizeof sector);
    CHECK(write_sector(serve, folder) && read_sector(serve, dir));
    sector[161] = '1';
    memcpy(sector + 192, "WEB        ", 11);
    sector[203] = 16;
    memset(sector + 220, 0, 4);
    CHECK(write_sector(serve, dir) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !memcmp(sector + 128, "WEB        ", 11) && (sector[139] & 16));
    CHECK(!memcmp(sector + 192, "Y1      DAT", 11) && !sector[224]);
    CHECK(read_sector(serve, data + (u16(sector + 218) - 2) * spc) && !memcmp(sector, "NEW", 3));
    /* The same three bytes now belong to a different file at a new offset. */
    CHECK(read_sector(serve, dir) && !memcmp(sector + 160, "XZ      TMP", 11));
    x = u16(sector + 186);
    y = u16(sector + 218);
    memset(sector, 0x61, 512);
    CHECK(write_sector(serve, data + (y - 2) * spc));
    CHECK(x + 1 < 256 && read_sector(serve, 64) && u16(sector + x * 2) == x + 1);
    word(sector + (x + 1) * 2, y);
    CHECK(write_sector(serve, 64) && read_sector(serve, dir));
    word(sector + 188, 3 + (1024 * spc & 0xffff));
    sector[192] = 0xe5;
    CHECK(write_sector(serve, dir) && read_sector(serve, 64));
    CHECK(write_sector(serve, 64 + (small_disk ? 40 : 126)) && flush_volume(serve));
    serve = remount(argv[1]);
    CHECK(read_sector(serve, dir) && !sector[192]);
    CHECK(read_sector(serve, data + u16(sector + 186) * spc) && !memcmp(sector, "aaa", 3));
    CHECK(FreeLibrary(dll));
    return 0;
}
