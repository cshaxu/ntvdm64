#include <windows.h>
#include <stdlib.h>
#include <string.h>

static struct { WORD kind, ax, bx, cx, dx, ds, es, status; char root[128]; } packet;
static BYTE sector[512];
WORD WINAPI getDS(void) { return 0x1200; }
WORD WINAPI getSI(void) { return 0x100; }
BYTE *__cdecl MGetVdmPointer(ULONG address, ULONG bytes, BYTE protected_mode)
{
    if (protected_mode) abort();
    if (address == 0x12000100 && bytes == 16) return (BYTE *)&packet;
    if (address == 0x12000110 && bytes == 128) return (BYTE *)packet.root;
    if (address == 0x12001000 && bytes == sizeof sector) return sector;
    abort();
}

typedef void (WINAPI *entry)(void);
static BOOL read_sector(entry serve, unsigned lba)
{
    packet.kind = 0x13;
    packet.ax = 0x201;
    packet.es = 0x1200;
    packet.bx = 0x1000;
    packet.ds = 0;
    packet.cx = (WORD)(lba % 63 + 1);
    packet.dx = (WORD)((lba / 63 << 8) | 0x80);
    serve();
    return !packet.status;
}

int wmain(int argc, wchar_t **argv)
{
    HMODULE dll = argc == 3 ? LoadLibraryW(argv[1]) : NULL;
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
    if (packet.status || packet.ds != 316 || packet.es != 348) return 6;
    /* DOS 6.22's second loader uses the OEM version to interpret the BPB. */
    if (!read_sector(serve, 63) || memcmp(sector + 3, "MSDOS6.2", 8) ||
        sector[13] != 64 || sector[22] != 126 || sector[510] != 0x55 || sector[511] != 0xaa)
        return 7;
    if (!read_sector(serve, 316) || memcmp(sector + 32, "MSDOS   SYS", 11) ||
        sector[58] != 4 || sector[59] != 0)
        return 8;
    if (!read_sector(serve, 348 + 2 * 64) || sector[9] != 6 || sector[10] != 22) return 9;
    return !FreeLibrary(dll);
}
