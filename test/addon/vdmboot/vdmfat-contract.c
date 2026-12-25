#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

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
static unsigned u16(const BYTE *p) { return p[0] | ((unsigned)p[1] << 8); }
static unsigned u32(const BYTE *p) { return u16(p) | (u16(p + 2) << 16); }

typedef void (WINAPI *entry)(void);
static BOOL transfer(entry serve, unsigned lba, BYTE count, WORD offset)
{
    unsigned cylinder = lba / (32 * 63);
    packet.kind = 0x13;
    packet.ax = (WORD)(0x200 | count);
    packet.es = 0x1200;
    packet.bx = 0x1000;
    packet.ds = offset;
    packet.cx = (WORD)((cylinder << 8) | ((cylinder >> 2) & 0xc0) | (lba % 63 + 1));
    packet.dx = (WORD)(((lba / 63 % 32) << 8) | 0x80);
    serve();
    return !packet.status;
}

static BOOL read_sector(entry serve, unsigned lba)
{
    return transfer(serve, lba, 1, 0);
}

static void verify_volume(entry serve, const WCHAR *root, BOOL small_disk)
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
    WCHAR name[MAX_PATH];
    CHECK(swprintf_s(name, MAX_PATH, L"%ls\\DIR\\DATA.BIN", root) > 0);
    HANDLE lock = CreateFileW(name, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(lock != INVALID_HANDLE_VALUE);
    CHECK(!read_sector(serve, start));
    CHECK(CloseHandle(lock));
    CHECK(transfer(serve, start, 9, 0));
    for (unsigned i = 0; i < sizeof sector; ++i) CHECK(sector[i] == 63 + i / 512);
    CHECK(transfer(serve, start, 9, 8));
    for (unsigned i = 0; i < 512; ++i) CHECK(sector[i] == (i < 13 ? 71 : 0));

    CHECK(read_sector(serve, total - 1));
    for (unsigned i = 0; i < 512; ++i) CHECK(!sector[i]);
    CHECK(!transfer(serve, total - 1, 2, 0));
    CHECK(!transfer(serve, 63, 1, 1));
    packet.ds = 0;
    packet.cx = 0;
    serve();
    CHECK(packet.status);
    packet.cx = 1;
    packet.dx = 0x2080;
    serve();
    CHECK(packet.status);
}

int wmain(int argc, wchar_t **argv)
{
    HMODULE dll = argc == 4 ? LoadLibraryW(argv[1]) : NULL;
    if (!dll) return 1;
    entry begin = (entry)GetProcAddress(dll, "Begin");
    entry serve = (entry)GetProcAddress(dll, "Serve");
    if (!begin || !serve) return 2;
    begin();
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
    if (!WideCharToMultiByte(CP_OEMCP, 0, argv[2], -1, packet.root, sizeof packet.root, NULL, NULL))
        return 5;
    serve();
    CHECK(!packet.status);
    verify_volume(serve, argv[2], !wcscmp(argv[3], L"330"));
    return !FreeLibrary(dll);
}
