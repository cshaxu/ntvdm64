#define _WIN32_WINNT 0x0602
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <winioctl.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Exercise actual error paths without filling a real disk. All other
   checks below use the separately linked production DLL. */
static DWORD fault;
static BOOL WINAPI write_fault(HANDLE h, LPCVOID buf, DWORD bytes, LPDWORD out, LPOVERLAPPED ov)
{
    if (fault != ERROR_DISK_FULL) return WriteFile(h, buf, bytes, out, ov);
    SetLastError(fault);
    fault = 0;
    return FALSE;
}
static BOOL WINAPI flush_fault(HANDLE h)
{
    if (fault != ERROR_WRITE_FAULT) return FlushFileBuffers(h);
    SetLastError(fault);
    fault = 0;
    return FALSE;
}
#define WriteFile write_fault
#define FlushFileBuffers flush_fault
#include "../../../src/addon/vdmboot/vdmfat/vdmfat.c"
#undef FlushFileBuffers
#undef WriteFile

static struct { WORD kind, ax, bx, cx, dx, ds, es, status; char root[128]; } packet;
static BYTE sector[4096];
WORD WINAPI getDS(void) { return 0x1200; }
WORD WINAPI getSI(void) { return 0x100; }
BYTE *__cdecl MGetVdmPointer(ULONG address, ULONG bytes, BYTE protected_mode)
{
    if (protected_mode) abort();
    if (address == 0x12000100 && bytes == 16) return (BYTE *)&packet;
    if (address == 0x12000110 && bytes == 128) return (BYTE *)packet.root;
    if (address >= 0x12001000 && address < 0x12002000 && !(address % 512) && bytes == 512)
        return sector + (address - 0x12001000);
    abort();
}

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "VDMFAT line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
static unsigned u32(const BYTE *p) { return u16(p) | (u16(p + 2) << 16); }

typedef void (WINAPI *vdd_entry)(void);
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
    char root[128];
    strcpy_s(root, sizeof root, packet.root);
    packet.kind = 3;
    packet.ax = 0x1117;
    WCHAR alias[MAX_PATH];
    CHECK(swprintf_s(alias, MAX_PATH, L"%ls\\DIR\\NEW.TXT", argv[4]) > 0);
    CHECK(WideCharToMultiByte(CP_OEMCP, 0, alias, -1, packet.root, sizeof packet.root, NULL, NULL));
    serve();
    CHECK(packet.status);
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
    const DWORD failures[] = { ERROR_DISK_FULL, ERROR_WRITE_FAULT };
    for (unsigned i = 0; i < ARRAYSIZE(failures); i++) {
        packet.kind = 0;
        Serve();
        CHECK(!packet.status && read_sector(Serve, first) && sector[0] == 'H');
        fault = failures[i];
        if (!i) sector[0] = 'X';
        CHECK(!write_sector(Serve, first) && !fault && !flush_volume(Serve));
        detach();
    }
    return 0;
}
