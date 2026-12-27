#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

static unsigned char surface[64000];
static unsigned reads, writes;
static lib_status transfer(void *owner, lib_u32 address, lib_u8 bytes, lib_bool write, lib_u8 *data)
{
    unsigned offset = address - 0xa0000;
    if (offset >= sizeof(surface) || bytes > sizeof(surface)-offset) return LIB_STATUS_INVALID_ARGUMENT;
    if (write) {
        memcpy(surface+offset,data,bytes);
        writes += bytes;
    } else {
        memcpy(data,surface+offset,bytes);
        reads += bytes;
    }
    return LIB_STATUS_OK;
}

int main(void)
{
    /* Mode 13h data loop from windows/p124/vga.asm, excluding BIOS and DOS. */
    const unsigned char code[] = {
        0xfa,0xbc,0x00,0x09,0x68,0x00,0xa0,0x07,0xfc,0xbd,2,0,
        0x31,0xff,0xb9,0x00,0x7d,0xb8,0xa5,0x5a,0xab,0xe2,0xfd,0x4d,0x75,0xf2,
        0x31,0xff,0xb9,0x00,0x7d,0xf3,0xaf,0x75,0x05,0xc6,0x06,0x00,0x06,42,0xf4};
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(
        0xa0000, (x86_core_base_machine_address_decode){0}, NULL, NULL);
    if (!map) return 1;
    unsigned char *ram = (unsigned char *)x86_core_base_machine_memory_map_storage(map).backing;
    memcpy(ram+0x100,code,sizeof code);
    x86_core_base_machine_memory_freeze_mappings(map);
    x86_core_base_plan plan = {.memory=map,.ip=0x100,.ticks_per_second=10000000,
        .owner=surface,.devices={.memory=transfer}};
    x86_core_base_executor *cpu = NULL;
    lib_status status = x86_core_base_executor_create(&plan,&cpu);
    x86_core_base_run_result result = {0};
    LARGE_INTEGER start, end, hz;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&start);
    unsigned calls = 0;
    while (status == LIB_STATUS_OK && calls < 300000) {
        status = x86_core_base_executor_run(cpu,10000,&result);
        ++calls;
        if (result.reason == X86_CORE_BASE_EXIT_HALT_MASKED) break;
    }
    QueryPerformanceCounter(&end);
    printf("status=%d reason=%d calls=%u written=%u read=%u receipt=%u ms=%.3f\n",
        status,result.reason,calls,writes,reads,ram[0x600],1000.0*(end.QuadPart-start.QuadPart)/hz.QuadPart);
    int bad = status != LIB_STATUS_OK || result.reason != X86_CORE_BASE_EXIT_HALT_MASKED ||
        writes != 128000 || reads != 64000 || ram[0x600] != 42;
    if (cpu && x86_core_base_executor_destroy(cpu) != LIB_STATUS_OK) return 1;
    x86_core_base_machine_memory_map_destroy(map);
    return bad;
}
