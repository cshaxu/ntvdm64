/* Each case rebuilds its guest mappings. The process owns one SAS and TLS frame stack. */
#pragma once
#include "ntvdm-exe/session/session.h"

extern void sas_init(PHY_ADDR), c_cpu_init(void), c_cpu_reset(void), c_setCR2(IU32);
extern NTSTATUS VdmAllocateVirtualMemory(PULONG, ULONG, BOOL);
extern void host_simulate(void), c_sas_fills(IU32, IU8, IU32), c_setIP(IU16);
extern ISM32 c_getCF(void);
extern IU16 c_getIP(void);
extern IU32 c_getCR2(void);

static int vector, error_code, captured_cf;
static IU16 fault_ip, stop_ip;
static IU32 fault_address;

BOOL host_exint_hook(IS32 number, IS32 error)
{
    vector = number;
    error_code = error;
    captured_cf = (int)c_getCF();
    fault_ip = c_getIP();
    fault_address = c_getCR2();
    /* Let CCPU finish exception handling and return via the normal stop BOP. */
    c_setIP(stop_ip);
    return TRUE;
}

static int run_matrix(int argc, char **argv, int fields, ULONG pages,
                      int (*run_case)(char **, ULONG))
{
    ntvdm_exe_session owner;
    ULONG allocation = 0;
    LARGE_INTEGER frequency, begin, end;
    int i, j, result;
    if (argc < 2 || (argc - 1) % fields) return 2;
    ntvdm_exe_session_initialize(&owner, 41);
    if (!ntvdm_exe_session_activate(&owner) || !ntvdm_exe_session_thread_bind(&owner)) return 2;
    sas_init(0x200000);
    c_cpu_init();
    if (VdmAllocateVirtualMemory(&allocation, pages * 4096u, TRUE) != 0) return 2;
    QueryPerformanceFrequency(&frequency);
    for (i = 1; i < argc; i += fields) {
        QueryPerformanceCounter(&begin);
        if (i > 1) c_cpu_reset();
        c_setCR2(0);
        vector = -1;
        error_code = captured_cf = 0;
        fault_ip = 0;
        fault_address = 0;
        c_sas_fills(allocation, 0, pages * 4096u);
        result = run_case(argv + i, allocation);
        if (result) return result;
        QueryPerformanceCounter(&end);
        fputs("matrix", stderr);
        for (j = 0; j < fields; ++j) fprintf(stderr, " %s", argv[i+j]);
        fprintf(stderr, " us=%lld\n", (end.QuadPart - begin.QuadPart) * 1000000 / frequency.QuadPart);
    }
    return 0;
}
