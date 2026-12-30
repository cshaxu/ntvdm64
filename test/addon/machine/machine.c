#include "machine.h"
#include "../vector_input.h"
#include "compat/runtime/storage_interface.h"

machine_bytes machine_read(const wchar_t *path)
{
    machine_bytes blob;
    DWORD size;
    CHECK(compat_runtime_win32_read_all(path, 32 * 1024 * 1024, &blob.data, &size) && size);
    blob.size = size;
    return blob;
}

const uint8_t *machine_slice(machine_bytes image, size_t offset, size_t size)
{
    CHECK(offset <= image.size && size <= image.size - offset);
    return image.data + offset;
}

uc_engine *machine_open(uc_mode mode, size_t ram)
{
    uc_engine *cpu;
    UC(uc_open(UC_ARCH_X86, mode, &cpu));
    UC(uc_mem_map(cpu, 0, ram, UC_PROT_ALL));
    return cpu;
}

uint32_t machine_reg(uc_engine *cpu, int reg)
{
    uint32_t value = 0;
    UC(uc_reg_read(cpu, reg, &value));
    return value;
}

void machine_set(uc_engine *cpu, int reg, uint32_t value)
{
    UC(uc_reg_write(cpu, reg, &value));
}

uint32_t machine_get(uc_engine *cpu, uint64_t address)
{
    uint32_t value;
    UC(uc_mem_read(cpu, address, &value, sizeof(value)));
    return value;
}

void machine_put(uc_engine *cpu, uint64_t address, uint32_t value)
{
    UC(uc_mem_write(cpu, address, &value, sizeof(value)));
}

uint16_t machine_word(uc_engine *cpu, uint64_t address)
{
    uint16_t value;
    UC(uc_mem_read(cpu, address, &value, sizeof(value)));
    return value;
}

void machine_put_word(uc_engine *cpu, uint64_t address, uint16_t value)
{
    UC(uc_mem_write(cpu, address, &value, sizeof(value)));
}

void machine_equal(uc_engine *cpu, uint64_t address, const void *expected, size_t size)
{
    uint8_t *bytes = malloc(size);
    CHECK(bytes);
    UC(uc_mem_read(cpu, address, bytes, size));
    CHECK(!memcmp(bytes, expected, size));
    free(bytes);
}

/* A Unicorn timeout starts a watchdog thread per call. Bound each run by
   instructions, check its elapsed time and keep the process deadline outside. */
void machine_execute(uc_engine *cpu, uint64_t entry, uint64_t stop, unsigned seconds, size_t instructions)
{
    LARGE_INTEGER start, end, frequency;
    CHECK(instructions && QueryPerformanceFrequency(&frequency));
    CHECK(QueryPerformanceCounter(&start));
    UC(uc_emu_start(cpu, entry, stop, 0, instructions));
    CHECK(QueryPerformanceCounter(&end));
    CHECK(end.QuadPart - start.QuadPart <= seconds * frequency.QuadPart);
}

void machine_call32(uc_engine *cpu, uint32_t entry)
{
    const uint32_t stack = 0xefff0, stop = 0xf0000;
    machine_put(cpu, stack, stop);
    machine_set(cpu, UC_X86_REG_ESP, stack);
    machine_execute(cpu, entry, stop, 2, 100000);
    CHECK(machine_reg(cpu, UC_X86_REG_EIP) == stop);
    CHECK(machine_reg(cpu, UC_X86_REG_ESP) == stack + 4);
}

static void run_case(int argc, wchar_t **argv)
{
    machine_bytes payload, original = {0};
    CHECK(argc >= 3);
    CHECK((argc == 4 && (!wcscmp(argv[1], L"rmm") || !wcscmp(argv[1], L"pdb"))) ||
        (argc == 3 && (!wcscmp(argv[1], L"ios") || !wcscmp(argv[1], L"mouse") ||
            !wcscmp(argv[1], L"w9xfat") || !wcscmp(argv[1], L"sftcon") ||
            !wcscmp(argv[1], L"vdmboot") ||
            !wcscmp(argv[1], L"insignia") || !wcscmp(argv[1], L"mltitask") ||
            !wcscmp(argv[1], L"tmrcmp") || !wcscmp(argv[1], L"lfncmp") || !wcscmp(argv[1], L"pehook") || !wcscmp(argv[1], L"nlsset") ||
            !wcscmp(argv[1], L"rmm-unit") || !wcscmp(argv[1], L"pdb-unit") || !wcscmp(argv[1], L"core-unit") ||
            !wcscmp(argv[1], L"krnl-unit") || !wcscmp(argv[1], L"jft") || !wcscmp(argv[1], L"lfnjft"))) ||
        (argc == 3 && !wcscmp(argv[1], L"compat")) ||
        (argc >= 15 && !wcscmp(argv[1], L"krnl")));
    payload = machine_read(argv[2]);
    if (!wcscmp(argv[1], L"krnl")) run_krnl(payload, argc - 3, argv + 3);
    else if (!wcscmp(argv[1], L"compat")) {
        machine_bytes ntio;
        original.data = addon_read_vector(4096, &original.size);
        ntio.data = addon_read_vector(32 * 1024 * 1024, &ntio.size);
        run_compat(payload, original, ntio);
        lib_release(ntio.data);
    } else if (argc == 4) {
        original = machine_read(argv[3]);
        if (!wcscmp(argv[1], L"rmm")) run_rmm(payload, original);
        else if (!wcscmp(argv[1], L"pdb")) run_pdb(payload, original);
    } else if (!wcscmp(argv[1], L"mouse")) run_mouse(payload);
    else if (!wcscmp(argv[1], L"w9xfat") || !wcscmp(argv[1], L"sftcon"))
        run_dos_device(payload, !wcscmp(argv[1], L"w9xfat"));
    else if (!wcscmp(argv[1], L"insignia")) run_insignia(payload);
    else if (!wcscmp(argv[1], L"mltitask")) run_mltitask(payload);
    else if (!wcscmp(argv[1], L"tmrcmp")) run_tmrcmp(payload);
    else if (!wcscmp(argv[1], L"lfncmp")) run_lfncmp(payload);
    else if (!wcscmp(argv[1], L"jft")) run_jft(payload);
    else if (!wcscmp(argv[1], L"lfnjft")) run_jft_vxd(payload);
    else if (!wcscmp(argv[1], L"nlsset")) run_nlsset(payload);
    else if (!wcscmp(argv[1], L"vdmboot")) run_vdmboot(payload);
    else if (!wcscmp(argv[1], L"pehook")) run_pehook(payload);
    else if (!wcscmp(argv[1], L"rmm-unit")) run_rmm_unit(payload);
    else if (!wcscmp(argv[1], L"pdb-unit")) run_pdb_unit(payload, 0);
    else if (!wcscmp(argv[1], L"core-unit")) run_pdb_unit(payload, 1);
    else if (!wcscmp(argv[1], L"krnl-unit")) run_krnl_unit(payload);
    else run_ios(payload);
    lib_release(original.data);
    lib_release(payload.data);
}

int wmain(int argc, wchar_t **argv)
{
    if (argc > 1 && !wcscmp(argv[1], L"--batch")) {
        LARGE_INTEGER frequency, start, end;
        CHECK(argc >= 4 && argc % 2 == 0 && QueryPerformanceFrequency(&frequency));
        for (int i = 2; i < argc; i += 2) {
            /* Each case opens a new guest. Only the host executable and SDK are shared. */
            wchar_t *args[] = {argv[0], argv[i], argv[i + 1], NULL};
            CHECK(QueryPerformanceCounter(&start));
            run_case(3, args);
            CHECK(QueryPerformanceCounter(&end));
            printf("\t%lld\n", (end.QuadPart - start.QuadPart) * 1000 / frequency.QuadPart);
        }
    } else run_case(argc, argv);
    return 0;
}
