/* Test-only sampler for the Win95 logo and handoff on an owned NTVDM stage. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "owned-test-worker.h"
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { SC, DISPLAY, EGA, PAINT, DAC, BACKING, RAM_LENGTH, SYMBOLS };
enum { INFO, PIXELS, SCREEN_WIDTH, SCREEN_HEIGHT, PITCH, CHAIN4, SEQ4, ACTUAL_PITCH, COLOUR256, LAYOUT };
enum { ACTIVE, TIMER, FRAMES, STOPPED, HANDOFFS, DRIVER_FIELDS };
enum { BASE, WIDTH, HEIGHT, DEPTH, STRIDE, SC_WIDTH, SC_HEIGHT, PAINT_PTR, DISPLAY_PITCH,
       DISPLAY_CHAIN4, DISPLAY_SEQ4, EGA_PITCH, EGA_COLOUR256, DRIVER, TIMER_OWNED = DRIVER + DRIVER_FIELDS,
       VIDEO_OWNED, RESULT_WORDS };

typedef struct request {
    uint32_t rva[SYMBOLS];
    uint32_t layout[LAYOUT];
    uint32_t driver[DRIVER_FIELDS];
    BYTE signature[14];
} request;


static unsigned word(const BYTE *data)
{
    return (unsigned)data[0] | ((unsigned)data[1] << 8);
}

static BOOL sample(HANDLE process, const MODULEENTRY32W *module, const request *input)
{
    const uintptr_t base = (uintptr_t)module->modBaseAddr;
    uintptr_t symbols[SYMBOLS];
    uint32_t reply[RESULT_WORDS] = {0};
    uint32_t info, pixels, palette_ptr, backing, ram_length;
    BITMAPINFOHEADER dib;
    BYTE palette[768], *frame = NULL, *guest = NULL;
    DWORD row_count, stride;
    size_t size, offset, index, driver = 0;
    BOOL ok = FALSE;

    for (index = 0; index < SYMBOLS; ++index) {
        if (input->rva[index] >= module->modBaseSize) return FALSE;
        symbols[index] = base + input->rva[index];
    }
    for (index = 0; index < LAYOUT; ++index)
        if (input->layout[index] > 1024) return FALSE;

    if (!test_read_process(process, symbols[SC] + input->layout[INFO], &info, sizeof(info)) ||
        !test_read_process(process, symbols[SC] + input->layout[PIXELS], &pixels, sizeof(pixels)) ||
        !test_read_process(process, info, &dib, sizeof(dib)) ||
        dib.biWidth <= 0 || dib.biWidth >= 4096 || dib.biHeight <= -4096 || dib.biHeight >= 4096 ||
        dib.biHeight == 0 || (dib.biBitCount != 1 && dib.biBitCount != 4 && dib.biBitCount != 8 &&
        dib.biBitCount != 16 && dib.biBitCount != 24 && dib.biBitCount != 32)) return FALSE;
    row_count = (DWORD)(dib.biHeight < 0 ? -dib.biHeight : dib.biHeight);
    stride = ((DWORD)dib.biWidth * dib.biBitCount + 31) / 32 * 4;
    size = (size_t)stride * row_count;
    frame = malloc(size);
    guest = malloc(0x100000);
    if (!frame || !guest ||
        !test_read_process(process, pixels, frame, size) ||
        !test_read_process(process, symbols[DAC], &palette_ptr, sizeof(palette_ptr)) ||
        !test_read_process(process, palette_ptr, palette, sizeof(palette)) ||
        !test_read_process(process, symbols[BACKING], &backing, sizeof(backing)) ||
        !test_read_process(process, symbols[RAM_LENGTH], &ram_length, sizeof(ram_length)) ||
        ram_length < 0x100000 || !test_read_process(process, backing, guest, 0x100000)) goto done;

    for (offset = 0; offset + 18 <= 0x100000; offset += 16) {
        if (memcmp(guest + offset + 4, input->signature, sizeof(input->signature))) continue;
        if (driver || !offset) goto done;
        driver = offset;
    }
    if (!driver) goto done;
    for (index = 0; index < DRIVER_FIELDS; ++index) {
        const size_t at = driver + input->driver[index];
        const size_t bytes = index <= TIMER ? 1 : 2;
        if (at >= 0x100000 || bytes > 0x100000 - at) goto done;
        reply[DRIVER + index] = bytes == 1 ? guest[at] : word(guest + at);
    }
    reply[TIMER_OWNED] = word(guest + 0x1c * 4 + 2) == driver / 16;
    reply[VIDEO_OWNED] = word(guest + 0x10 * 4 + 2) == driver / 16;

    if (!test_read_process(process, symbols[SC] + input->layout[SCREEN_WIDTH], &reply[SC_WIDTH], 4) ||
        !test_read_process(process, symbols[SC] + input->layout[SCREEN_HEIGHT], &reply[SC_HEIGHT], 4) ||
        !test_read_process(process, symbols[PAINT], &reply[PAINT_PTR], 4) ||
        !test_read_process(process, symbols[DISPLAY] + input->layout[PITCH], &reply[DISPLAY_PITCH], 4) ||
        !test_read_process(process, symbols[DISPLAY] + input->layout[CHAIN4], &reply[DISPLAY_CHAIN4], 4) ||
        !test_read_process(process, symbols[DISPLAY] + input->layout[SEQ4], &reply[DISPLAY_SEQ4], 4) ||
        !test_read_process(process, symbols[EGA] + input->layout[ACTUAL_PITCH], &reply[EGA_PITCH], 4) ||
        !test_read_process(process, symbols[EGA] + input->layout[COLOUR256], &reply[EGA_COLOUR256], 4)) goto done;
    reply[BASE] = (uint32_t)base;
    reply[WIDTH] = (uint32_t)dib.biWidth;
    reply[HEIGHT] = (uint32_t)dib.biHeight;
    reply[DEPTH] = dib.biBitCount;
    reply[STRIDE] = stride;
    ok = fwrite(reply, sizeof(reply), 1, stdout) == 1 &&
        fwrite(palette, sizeof(palette), 1, stdout) == 1 &&
        fwrite(frame, size, 1, stdout) == 1 && fflush(stdout) == 0;
done:
    free(guest);
    free(frame);
    return ok;
}

int wmain(int argc, wchar_t **argv)
{
    HANDLE process;
    DWORD pid;
    wchar_t *end;
    MODULEENTRY32W module = { sizeof(module) };
    request input;
    FILE *parameters;
    BOOL valid;
    if (argc != 4 || !test_worker_path(argv[2]) || sizeof(input) != 100 ||
        _wfopen_s(&parameters, argv[3], L"rb")) return 64;
    valid = fread(&input, sizeof(input), 1, parameters) == 1 && fgetc(parameters) == EOF;
    fclose(parameters);
    pid = wcstoul(argv[1], &end, 10);
    if (!valid || !pid || *end || memcmp(input.signature + 6, "W95COMP$", 8) ||
        _setmode(_fileno(stdout), _O_BINARY) < 0) return 64;
    process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!process) return 65;
    valid = test_worker_module(process, pid, argv[2], 0, &module) && sample(process, &module, &input);
    CloseHandle(process);
    return valid ? 0 : 66;
}
