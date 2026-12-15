#include "machine.h"
#include <wchar.h>

machine_bytes machine_read(const wchar_t *path)
{
    FILE *file;
    long size;
    machine_bytes blob;
    CHECK(!_wfopen_s(&file, path, L"rb"));
    CHECK(!fseek(file, 0, SEEK_END));
    size = ftell(file);
    CHECK(size > 0 && size <= 32 * 1024 * 1024 && !fseek(file, 0, SEEK_SET));
    blob.size = (size_t)size;
    blob.data = malloc(blob.size);
    CHECK(blob.data && fread(blob.data, 1, blob.size, file) == blob.size);
    fclose(file);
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

void machine_call32(uc_engine *cpu, uint32_t entry)
{
    const uint32_t stack = 0xefff0, stop = 0xf0000;
    machine_put(cpu, stack, stop);
    machine_set(cpu, UC_X86_REG_ESP, stack);
    UC(uc_emu_start(cpu, entry, stop, 2000000, 100000));
    CHECK(machine_reg(cpu, UC_X86_REG_EIP) == stop);
    CHECK(machine_reg(cpu, UC_X86_REG_ESP) == stack + 4);
}

int wmain(int argc, wchar_t **argv)
{
    machine_bytes payload, original = {0};
    CHECK(argc >= 3);
    CHECK((argc == 4 && (!wcscmp(argv[1], L"rmm") || !wcscmp(argv[1], L"pdb"))) ||
        (argc == 3 && (!wcscmp(argv[1], L"ios") || !wcscmp(argv[1], L"mouse") ||
            !wcscmp(argv[1], L"fatcmp95") || !wcscmp(argv[1], L"sftcon") ||
            !wcscmp(argv[1], L"insignia") || !wcscmp(argv[1], L"mltitask") ||
            !wcscmp(argv[1], L"tmrcmp") || !wcscmp(argv[1], L"lfncmp") || !wcscmp(argv[1], L"pehook") || !wcscmp(argv[1], L"nlsset") ||
            !wcscmp(argv[1], L"rmm-unit") || !wcscmp(argv[1], L"pdb-unit") || !wcscmp(argv[1], L"core-unit") ||
            !wcscmp(argv[1], L"krnl-unit") || !wcscmp(argv[1], L"jft") || !wcscmp(argv[1], L"lfnjft"))) ||
        (argc == 5 && !wcscmp(argv[1], L"compat")) ||
        (argc >= 15 && !wcscmp(argv[1], L"krnl")));
    payload = machine_read(argv[2]);
    if (!wcscmp(argv[1], L"krnl")) run_krnl(payload, argc - 3, argv + 3);
    else if (argc == 5) {
        machine_bytes ntio = machine_read(argv[4]);
        original = machine_read(argv[3]);
        run_compat(payload, original, ntio);
        free(ntio.data);
    } else if (argc == 4) {
        original = machine_read(argv[3]);
        if (!wcscmp(argv[1], L"rmm")) run_rmm(payload, original);
        else if (!wcscmp(argv[1], L"pdb")) run_pdb(payload, original);
    } else if (!wcscmp(argv[1], L"mouse")) run_mouse(payload);
    else if (!wcscmp(argv[1], L"fatcmp95") || !wcscmp(argv[1], L"sftcon"))
        run_dos_device(payload, !wcscmp(argv[1], L"fatcmp95"));
    else if (!wcscmp(argv[1], L"insignia")) run_insignia(payload);
    else if (!wcscmp(argv[1], L"mltitask")) run_mltitask(payload);
    else if (!wcscmp(argv[1], L"tmrcmp")) run_tmrcmp(payload);
    else if (!wcscmp(argv[1], L"lfncmp")) run_lfncmp(payload);
    else if (!wcscmp(argv[1], L"jft")) run_jft(payload);
    else if (!wcscmp(argv[1], L"lfnjft")) run_jft_vxd(payload);
    else if (!wcscmp(argv[1], L"nlsset")) run_nlsset(payload);
    else if (!wcscmp(argv[1], L"pehook")) run_pehook(payload);
    else if (!wcscmp(argv[1], L"rmm-unit")) run_rmm_unit(payload);
    else if (!wcscmp(argv[1], L"pdb-unit")) run_pdb_unit(payload, 0);
    else if (!wcscmp(argv[1], L"core-unit")) run_pdb_unit(payload, 1);
    else if (!wcscmp(argv[1], L"krnl-unit")) run_krnl_unit(payload);
    else run_ios(payload);
    free(original.data);
    free(payload.data);
    return 0;
}
