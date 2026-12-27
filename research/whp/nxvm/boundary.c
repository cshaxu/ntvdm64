#include <stdio.h>
#include <string.h>
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

static int run(const char *label, const unsigned char *instruction, size_t length, int expected)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(
        4096, (x86_core_base_machine_address_decode){0, LIB_UINT32_MAX, 0x100000}, NULL, NULL);
    if (!map) return 900;
    x86_core_base_plan plan = {.memory = map, .ip = 0x100, .ticks_per_second = 25000000};
    unsigned char *ram = (unsigned char *)x86_core_base_machine_memory_map_storage(map).backing;
    /* INT 6 writes a distinct receipt and halts. Ordinary execution writes 42. */
    static const unsigned char setup[] = {0xfa,0xbc,0x00,0x09};
    static const unsigned char done[] = {0xc6,0x06,0x00,0x06,42,0xf4};
    static const unsigned char fault[] = {0xc6,0x06,0x00,0x06,6,0xf4};
    ram[6*4+1] = 2;
    memcpy(ram+0x100,setup,sizeof setup);
    memcpy(ram+0x104,instruction,length);
    memcpy(ram+0x104+length,done,sizeof done);
    memcpy(ram+0x200,fault,sizeof fault);
    x86_core_base_machine_memory_freeze_mappings(map);
    x86_core_base_executor *cpu = NULL;
    x86_core_base_run_result out = {0};
    lib_status status = x86_core_base_executor_create(&plan, &cpu);
    int runs = 0;
    if (status != LIB_STATUS_OK) {
        DWORD err = GetLastError();
        if (cpu && x86_core_base_executor_destroy(cpu) != LIB_STATUS_OK) return 901;
        x86_core_base_machine_memory_map_destroy(map);
        fprintf(stderr,"create failed, status=%d win32=%lu\n",status,err);
        return 1;
    }
    while (status == LIB_STATUS_OK && runs < 8) {
        status = x86_core_base_executor_run(cpu, 10000, &out);
        ++runs;
        if (out.reason == X86_CORE_BASE_EXIT_HALT_MASKED) break;
    }
    printf("%s status=%d exits=%d last=%d receipt=%u\n",label,status,runs,out.reason,ram[0x600]);
    int bad = status != LIB_STATUS_OK || runs != 1 || out.reason != X86_CORE_BASE_EXIT_HALT_MASKED || ram[0x600] != expected;
    if (cpu && x86_core_base_executor_destroy(cpu) != LIB_STATUS_OK) return 901;
    x86_core_base_machine_memory_map_destroy(map);
    return bad;
}

#ifdef OBSERVER
/* Read-only input to a separate reset-state VP. Never write back to SAS. */
void observe_entry(const unsigned char *sas, unsigned short cs, unsigned short ip,
                   unsigned *status, unsigned *reason, unsigned *position, unsigned *fault)
{
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(
        0x100000, (x86_core_base_machine_address_decode){0}, NULL, NULL);
    if (!map) { *status = 900; return; }
    unsigned char *ram = (unsigned char *)x86_core_base_machine_memory_map_storage(map).backing;
    memcpy(ram,sas,0xa0000);
    memcpy(ram+0xc0000,sas+0xc0000,0x40000);
    if (fault) {
        /* In the disposable copy only, pop the exception IP and CS into scratch RAM. */
        const unsigned char record[] = {0xfa,0x0e,0x1f,0x58,0xa3,0x00,0x06,
            0x58,0xa3,0x02,0x06,0xf4};
        memset(ram+24,0,4);
        ram[27] = 0xe0;
        memcpy(ram+0xe0000,record,sizeof record);
        memset(ram+0xe0600,0,4);
    }
    x86_core_base_machine_memory_freeze_mappings(map);
    x86_core_base_plan plan = {.memory=map,.cs=cs,.cs_base=(unsigned)cs<<4,.ip=ip,.ticks_per_second=10000000};
    x86_core_base_executor *cpu = NULL;
    *status = x86_core_base_executor_create(&plan,&cpu);
    if (*status == LIB_STATUS_OK) {
        x86_core_base_run_result out = {0};
        for (int i = 0; i < 8; ++i) {
            *status = x86_core_base_executor_run(cpu,10000,&out);
            if (*status || out.reason != X86_CORE_BASE_EXIT_CANCELLED) break;
        }
        if (*status == LIB_STATUS_OK) *reason = out.reason;
        if (fault) memcpy(fault,ram+0xe0600,4);
        x86_core_base_cpu_state state;
        if (*status == LIB_STATUS_OK && x86_core_base_executor_capture_state(cpu,&state) == LIB_STATUS_OK)
            *position = (state.cs << 16) | (state.eip & 0xffff);
    }
    if (cpu && x86_core_base_executor_destroy(cpu) != LIB_STATUS_OK) { *status = 901; return; }
    x86_core_base_machine_memory_map_destroy(map);
}

int observe_bop(const unsigned char *op, unsigned size)
{
    return run("captured-BOP",op,size,6);
}
#else
int main(void)
{
    const unsigned char nop[] = {0x90}, ud[] = {0x0f,0x0b}, bop[] = {0xc4,0xc4,0x50};
    int result = run("NOP",nop,sizeof nop,42);
    result |= run("UD2",ud,sizeof ud,6);
    result |= run("MVDM-BOP",bop,sizeof bop,6);
    return result;
}
#endif
