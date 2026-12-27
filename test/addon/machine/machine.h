/* Shared host-side plumbing for the authored Win95 instruction fixtures. */
#ifndef NTVDM_WIN95_MACHINE_H
#define NTVDM_WIN95_MACHINE_H
#include <unicorn/unicorn.h>
#include <unicorn/x86.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *data;
    size_t size;
} machine_bytes;

#define CHECK(test) do { \
    if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #test); exit(1); } \
} while (0)
#define UC(call) do { \
    uc_err status_ = (call); \
    if (status_ != UC_ERR_OK) { fprintf(stderr, "%s:%d: %s: %s\n", __func__, __LINE__, #call, uc_strerror(status_)); exit(1); } \
} while (0)

machine_bytes machine_read(const wchar_t *path);
const uint8_t *machine_slice(machine_bytes image, size_t offset, size_t size);
uc_engine *machine_open(uc_mode mode, size_t ram);
uint32_t machine_reg(uc_engine *cpu, int reg);
void machine_set(uc_engine *cpu, int reg, uint32_t value);
uint32_t machine_get(uc_engine *cpu, uint64_t address);
void machine_put(uc_engine *cpu, uint64_t address, uint32_t value);
uint16_t machine_word(uc_engine *cpu, uint64_t address);
void machine_put_word(uc_engine *cpu, uint64_t address, uint16_t value);
void machine_equal(uc_engine *cpu, uint64_t address, const void *expected, size_t size);
void run_rmm(machine_bytes payload, machine_bytes original);
void run_ios(machine_bytes payload);
void run_mouse(machine_bytes payload);
void run_dos_device(machine_bytes payload, int fatcmp95);
void machine_call32(uc_engine *cpu, uint32_t entry);
void machine_execute(uc_engine *cpu, uint64_t entry, uint64_t stop, unsigned seconds, size_t instructions);
void run_insignia(machine_bytes payload);
void run_mltitask(machine_bytes payload);
void run_tmrcmp(machine_bytes payload);
void run_lfncmp(machine_bytes payload);
void run_jft(machine_bytes payload);
void run_jft_vxd(machine_bytes payload);
void run_nlsset(machine_bytes payload);
void run_vdmboot(machine_bytes payload);
void run_pehook(machine_bytes payload);
void run_rmm_unit(machine_bytes payload);
void run_pdb_unit(machine_bytes payload, int merged);
void run_krnl_unit(machine_bytes payload);
void run_compat(machine_bytes payload, machine_bytes offsets, machine_bytes ntio);
void run_krnl(machine_bytes payload, int argc, wchar_t **argv);
void run_pdb(machine_bytes payload, machine_bytes original);
#endif
