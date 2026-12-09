/* Read named CCPU observations from an owned, pinned x86 test stage. */
#define WIN32_LEAN_AND_MEAN
#include "owned-test-worker.h"
#include "ccpu-page-walk.h"
#include <fcntl.h>
#include <io.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GUEST_RAM (128u * 1024u * 1024u)
#define PAGE_BYTES 4096u

typedef struct {
    const char *name;
    uint32_t size;
    uint32_t rva;
} symbol;
enum {
    IP, GR, SR, CR, FLAGS, CPL, BACKING, LENGTH, REQUIRED,
    SAR = REQUIRED, STAR, FIRST_CALL, ENV_CREATED, ENV_LENGTH, VDM_INFO,
    WIDTH, HEIGHT, TIMER_EVENT, HEARTBEAT, HEARTBEAT_ZERO, TICKS_BLOCKED,
    TIMER_ENABLED, TIMERS, SERIAL, EGA, VIDEO_MODE, EMULATED_MODE,
    IDLE_PIF, IDLE_ACTIVITY, IDLE_IRQ, DISPLAY, SYMBOLS
};

static symbol fields[SYMBOLS] = {
    {"_CCPU_IP", 4, 0}, {"_CCPU_GR", 32, 0}, {"_CCPU_SR", 216, 0},
    {"_CCPU_CR", 16, 0}, {"_CCPU_FLAGS", 128, 0}, {"_CCPU_CPL", 4, 0},
    {"_Start_of_M_area", 4, 0}, {"_Length_of_M_area", 4, 0},
    {"_CCPU_SAR", 32, 0}, {"_CCPU_STAR", 16, 0},
    {"_IsFirstCall", 4, 0}, {"_DosEnvCreated", 4, 0}, {"_cchVDMEnv32", 4, 0}, {"_VDMInfo", 160, 0},
    {"_now_width", 4, 0}, {"_now_height", 4, 0},
    {"_TimerEventUSec", 8, 0}, {"_CurrHeartBeat", 8, 0}, {"_LastTimeCounterZero", 8, 0},
    {"_ticks_blocked", 4, 0}, {"_timer_int_enabled", 4, 0}, {"_timers", 128, 0},
    {"_host_com_ptr", 16, 0}, {"_EGA_planes", 4, 0}, {"_Video_mode", 4, 0},
    {"_Currently_emulated_video_mode", 4, 0}, {"_IdleDisabledFromPIF", 4, 0},
    {"_IdleNoActivity", 4, 0}, {"_ienabled", 4, 0}, {"_PCDisplay", 40, 0}
};

typedef union {
    uint32_t words[54];
    BYTE bytes[216];
} field_bytes;
typedef struct {
    uint32_t address, size, walk_count, walks[4];
    BYTE data[96];
} linear_sample;
typedef struct {
    uint32_t offset, size, code;
} ram_gap;
typedef struct {
    BOOL present[SYMBOLS], com_present[4], physical_geometry, physical_text;
    field_bytes values[SYMBOLS];
    uint32_t com[4][4], ega_size, screen_size, log_offset, log_size;
    BYTE bios[0x3e], vram[8000], ega[32000], screen[16000], log[4096];
    linear_sample code, stack, timer, bios_linear;
    BYTE linear_text[8000];
    BOOL paged_text;
    BYTE *ram;
    ram_gap *gaps;
    uint32_t gap_count;
} sample;

typedef struct {
    HANDLE process;
    uint32_t address, length, cr0, cr3;
} guest_memory;
typedef LONG (NTAPI *process_transition)(HANDLE);

static BOOL read_symbols(const wchar_t *map, DWORD module_size, BOOL save_ram)
{
    FILE *file;
    char line[1024], section[64], name[256];
    unsigned long preferred = 0, address;
    unsigned index;
    if (_wfopen_s(&file, map, L"r")) return FALSE;
    while (fgets(line, sizeof(line), file)) {
        if (sscanf_s(line, " Preferred load address is %lx", &preferred) == 1) continue;
        if (!preferred || sscanf_s(line, "%63s %255s %lx", section, (unsigned)sizeof(section),
                name, (unsigned)sizeof(name), &address) != 3 || !strchr(section, ':')) continue;
        for (index = 0; index < SYMBOLS; ++index) {
            if (strcmp(name, fields[index].name)) continue;
            if (address <= preferred || address - preferred > module_size ||
                fields[index].size > module_size - (address - preferred)) {
                fclose(file);
                return FALSE;
            }
            if (fields[index].rva && fields[index].rva != address - preferred) {
                fclose(file);
                return FALSE;
            }
            fields[index].rva = address - preferred;
            break;
        }
    }
    fclose(file);
    for (index = 0; index < REQUIRED; ++index)
        if (!fields[index].rva) return FALSE;
    return !save_ram || (fields[SAR].rva && fields[STAR].rva);
}

static int physical(void *context, uint32_t address, void *buffer, uint32_t count)
{
    const guest_memory *memory = context;
    return address <= memory->length && count <= memory->length - address &&
        test_read_process(memory->process, (uintptr_t)memory->address + address, buffer, count);
}

static BOOL linear(guest_memory *memory, uint32_t address, BYTE *buffer, uint32_t count,
    uint32_t *walks, uint32_t *walk_count)
{
    uint32_t offset = 0;
    if (!count || count - 1 > UINT32_MAX - address) return FALSE;
    while (offset < count) {
        uint32_t at = address + offset, location, pde, pte;
        uint32_t size = PAGE_BYTES - (at & (PAGE_BYTES - 1));
        if (!ccpu_page_address(physical, memory, memory->cr0, memory->cr3, at, &location, &pde, &pte)) return FALSE;
        if (walks && (memory->cr0 & 0x80000000u)) {
            walks[*walk_count] = pde;
            walks[*walk_count + 1] = pte;
            *walk_count += 2;
        }
        if (size > count - offset) size = count - offset;
        if (!physical(memory, location, buffer + offset, size)) return FALSE;
        offset += size;
    }
    return TRUE;
}

static void capture_linear(guest_memory *memory, linear_sample *item, uint32_t address, uint32_t count)
{
    item->address = address;
    if (linear(memory, address, item->data, count, item->walks, &item->walk_count)) item->size = count;
}

static void capture_log(guest_memory *memory, sample *out)
{
    static const char marker[] = "T436-GUESTLOG-v1";
    const uint32_t limit = memory->length < 0xa0000 ? memory->length : 0xa0000;
    const size_t stamp = sizeof(marker) - 1;
    BYTE *low = malloc(limit);
    size_t i, length;
    if (low && physical(memory, 0, low, limit)) {
        for (i = 0; i + stamp + 2 <= limit; ++i) {
            if (memcmp(low + i, marker, stamp)) continue;
            length = low[i + stamp] | ((size_t)low[i + stamp + 1] << 8);
            if (length <= sizeof(out->log) && length <= limit - i - stamp - 2) {
                out->log_offset = (uint32_t)i;
                out->log_size = (uint32_t)length;
                memcpy(out->log, low + i + stamp + 2, length);
            }
            break;
        }
    }
    free(low);
}

static BOOL capture(HANDLE process, uintptr_t base, sample *out, BOOL save_ram)
{
    unsigned index;
    uint32_t pointer, *regs = out->values[GR].words, *segments = out->values[SR].words;
    guest_memory memory = {0};
    memory.process = process;
    for (index = 0; index < SYMBOLS; ++index) {
        if (((index == SAR || index == STAR) && !save_ram) || !fields[index].rva) continue;
        out->present[index] = test_read_process(process, base + fields[index].rva,
            out->values[index].bytes, fields[index].size);
        if (!out->present[index] && (index < REQUIRED || index == SAR || index == STAR)) return FALSE;
    }
    memory.address = out->values[BACKING].words[0];
    memory.length = out->values[LENGTH].words[0];
    memory.cr0 = out->values[CR].words[0];
    memory.cr3 = out->values[CR].words[3];
    if (!memory.address || !memory.length || memory.length > MAX_GUEST_RAM) return FALSE;
    out->physical_geometry = physical(&memory, 0x449, out->bios, sizeof(out->bios));
    out->physical_text = physical(&memory, 0xb8000, out->vram, sizeof(out->vram));
    capture_linear(&memory, &out->bios_linear, 0x449, sizeof(out->bios));
    out->paged_text = linear(&memory, 0xb8000, out->linear_text, sizeof(out->linear_text), NULL, NULL);
    capture_linear(&memory, &out->code, segments[16] + out->values[IP].words[0], 96);
    capture_linear(&memory, &out->stack, segments[25] + (segments[24] ? regs[4] : regs[4] & 65535u), 96);
    if (memory.cr0 & 0x80000000u) capture_linear(&memory, &out->timer, 0x800224cc, 32);
    capture_log(&memory, out);

    if (out->present[SERIAL]) {
        for (index = 0; index < 4; ++index) {
            pointer = out->values[SERIAL].words[index];
            out->com_present[index] = test_read_process(process, pointer, out->com[index], sizeof(out->com[index]));
        }
    }
    if (out->present[EGA] && test_read_process(process, out->values[EGA].words[0], out->ega, sizeof(out->ega)))
        out->ega_size = sizeof(out->ega);
    if (out->present[DISPLAY]) {
        uint32_t size = out->values[DISPLAY].words[8];
        if (size > sizeof(out->screen)) size = sizeof(out->screen);
        if (size && test_read_process(process, out->values[DISPLAY].words[7], out->screen, size)) out->screen_size = size;
    }

    if (save_ram) {
        uint32_t offset;
        out->ram = malloc(memory.length);
        out->gaps = calloc((memory.length + PAGE_BYTES - 1) / PAGE_BYTES, sizeof(*out->gaps));
        if (!out->ram || !out->gaps) return FALSE;
        for (offset = 0; offset < memory.length; offset += PAGE_BYTES) {
            uint32_t size = memory.length - offset;
            if (size > PAGE_BYTES) size = PAGE_BYTES;
            if (!physical(&memory, offset, out->ram + offset, size)) {
                ram_gap *gap = &out->gaps[out->gap_count++];
                DWORD error = GetLastError();
                *gap = (ram_gap){offset, size, error};
                memset(out->ram + offset, 0, size);
            }
        }
    }
    return TRUE;
}

static void field(const char *name, const void *data, uint32_t size)
{
    printf("%s %lu\n", name, (unsigned long)size);
    if (size) fwrite(data, 1, size, stdout);
    putchar('\n');
}

static void linear_field(const char *name, const linear_sample *item)
{
    field(name, item, (uint32_t)(offsetof(linear_sample, data) + item->size));
}

static void write_sample(sample *out, uint32_t base, uint32_t frozen)
{
    unsigned index;
    uint32_t meta[] = {base, frozen};
    field("meta", meta, sizeof(meta));
    for (index = 0; index < SYMBOLS; ++index) {
        if (!out->present[index] || index == BACKING || index == LENGTH || index == SERIAL) continue;
        if (index == VDM_INFO) {
            const BYTE *data = out->values[index].bytes;
            uint32_t sizes[9] = {0};
            static const unsigned offsets[] = {48, 124, 132, 140, 144, 146, 148, 150, 152};
            unsigned item;
            for (item = 0; item < _countof(offsets); ++item)
                memcpy(&sizes[item], data + offsets[item], item < 4 ? 4 : 2);
            field(fields[index].name, sizes, sizeof(sizes));
        } else field(fields[index].name, out->values[index].bytes, fields[index].size);
    }
    for (index = 0; index < 4; ++index) {
        char name[] = "serial0";
        name[6] = (char)('0' + index);
        if (out->com_present[index]) field(name, &out->com[index][1], 3 * sizeof(uint32_t));
    }
    field("bios", out->bios, out->physical_geometry ? sizeof(out->bios) : 0);
    field("text", out->vram, out->physical_text ? sizeof(out->vram) : 0);
    field("pagedText", out->linear_text, out->paged_text ? sizeof(out->linear_text) : 0);
    field("egaText", out->ega, out->ega_size);
    field("screenText", out->screen, out->screen_size);
    if (out->log_size) {
        field("logOffset", &out->log_offset, sizeof(out->log_offset));
        field("guestLog", out->log, out->log_size);
    }
    linear_field("linearBios", &out->bios_linear);
    linear_field("code", &out->code);
    linear_field("stack", &out->stack);
    if (out->values[CR].words[0] & 0x80000000u) linear_field("timer", &out->timer);
    if (out->ram) {
        field("ramGaps", out->gaps, out->gap_count * sizeof(*out->gaps));
        field("ram", out->ram, out->values[LENGTH].words[0]);
    }
}

int wmain(int argc, wchar_t **argv)
{
    MODULEENTRY32W module = {0};
    HANDLE process;
    DWORD pid;
    uint64_t created;
    wchar_t *end;
    BOOL freeze, save_ram, suspended = FALSE, ok = FALSE;
    sample *out;
    process_transition suspend_process = NULL, resume_process = NULL;
    if (argc != 7 || !test_worker_path(argv[2]) || _setmode(_fileno(stdout), _O_BINARY) < 0) return 64;
    pid = wcstoul(argv[1], &end, 10);
    if (!pid || *end || wcslen(argv[3]) != 16 || wcsspn(argv[3], L"0123456789abcdefABCDEF") != 16) return 64;
    created = _wcstoui64(argv[3], NULL, 16);
    if (!created || (wcscmp(argv[5], L"0") && wcscmp(argv[5], L"1")) ||
        (wcscmp(argv[6], L"0") && wcscmp(argv[6], L"1"))) return 64;
    freeze = argv[5][0] == L'1';
    save_ram = argv[6][0] == L'1';
    if (freeze) {
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        suspend_process = (process_transition)(void *)GetProcAddress(ntdll, "NtSuspendProcess");
        resume_process = (process_transition)(void *)GetProcAddress(ntdll, "NtResumeProcess");
        if (!suspend_process || !resume_process) return 65;
    }
    process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ |
        (freeze ? PROCESS_SUSPEND_RESUME : 0), FALSE, pid);
    if (!process) return 66;
    out = calloc(1, sizeof(*out));
    if (!out) fputs("snapshot allocation failed\n", stderr);
    else if (!test_worker_module(process, pid, argv[2], created, &module))
        fputs("owned worker identity unavailable\n", stderr);
    else if (!read_symbols(argv[4], module.modBaseSize, save_ram))
        fputs("required link MAP symbols unavailable\n", stderr);
    else {
        if (freeze) suspended = suspend_process(process) >= 0;
        if (!freeze || suspended) ok = capture(process, (uintptr_t)module.modBaseAddr, out, save_ram);
        if (!ok) fputs("named CCPU state unavailable\n", stderr);
        if (suspended && resume_process(process) < 0) {
            ok = FALSE;
            if (resume_process(process) < 0) fputs("owned worker resume failed\n", stderr);
        }
        if (ok) {
            write_sample(out, (uint32_t)(uintptr_t)module.modBaseAddr, freeze);
            ok = fflush(stdout) == 0 && !ferror(stdout);
        }
    }
    if (out) {
        free(out->ram);
        free(out->gaps);
        free(out);
    }
    CloseHandle(process);
    return ok ? 0 : 67;
}
