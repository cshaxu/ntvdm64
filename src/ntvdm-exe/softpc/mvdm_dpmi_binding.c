#include "mvdm_dpmi_binding.h"
#include "compat/include/mvdm_cpu_access.h"
#include "compat/include/guest_memory_access.h"

/* Symbols linked from the x86 CPU, SAS and host islands. */
void __cdecl ccpu_capture_debug_context(ULONG *, BOOL *);
void __cdecl ccpu_restore_debug_context(const ULONG *, BOOL);
void __cdecl ccpu_apply_debug_context(const ULONG *);
ULONG __cdecl c_sas_memory_size(void), __cdecl c_sas_dw_at(ULONG);
int __cdecl c_getPG(void), __cdecl c_getVM(void), __cdecl c_getPE(void);
unsigned __cdecl c_getCPL(void);
BOOL __cdecl selector_outside_GDT_LDT(USHORT, ULONG *);
void __cdecl ccpu_read_descriptor_fields(ULONG, ULONG *, ULONG *, USHORT *);
USHORT __cdecl c_getMSW(void), __cdecl c_getIP(void), __cdecl c_sas_w_at(ULONG);
ULONG __cdecl c_getEFLAGS(void), __cdecl c_getCS_BASE(void), __cdecl c_getEIP(void);
BOOL __cdecl host_DelayHwInterrupt(int, int, ULONG);
void __cdecl ica_hw_interrupt_cancel(ULONG, ULONG);
int __cdecl c_sas_twenty_bit_wrapping_enabled(void);
void __cdecl c_sas_fills(ULONG, BYTE, ULONG);
void __cdecl c_sas_storedw(ULONG, ULONG), __cdecl c_sas_storew(ULONG, USHORT);
void __cdecl c_sas_loads(ULONG, BYTE *, ULONG), __cdecl c_sas_stores(ULONG, BYTE *, ULONG);
BYTE *__cdecl c_GetLinAdd(ULONG), *__cdecl c_GetPhyAdd(ULONG);
ULONG __cdecl c_getCR0(void), __cdecl c_getCR3(void), __cdecl c_getGDT_BASE(void);
void __cdecl c_setCR0(ULONG), __cdecl c_setCR3(ULONG), __cdecl c_setGDT_BASE_LIMIT(ULONG, USHORT);
USHORT __cdecl c_getGDT_LIMIT(void), __cdecl c_getDS(void), __cdecl c_getES(void);
LONG __cdecl VdmAllocateVirtualMemory(ULONG *, ULONG, BOOL), __cdecl VdmFreeVirtualMemory(ULONG);
LONG __cdecl VdmAddVirtualMemory(ULONG, ULONG, ULONG *), __cdecl VdmRemoveVirtualMemory(ULONG);
ULONG __cdecl c_getEAX(void), __cdecl c_getEBX(void), __cdecl c_getECX(void);
ULONG __cdecl c_getEDX(void), __cdecl c_getESI(void);
void __cdecl c_setEAX(ULONG), __cdecl c_setEBX(ULONG), __cdecl c_setEDX(ULONG), __cdecl c_setESI(ULONG);
void __cdecl c_setCF(int), __cdecl illegal_bop(void);
void __cdecl host_ica_lock(void), __cdecl host_ica_unlock(void);
WORD __cdecl VDDReserveIrqLine(HANDLE, WORD);
BOOL __cdecl VDDReleaseIrqLine(HANDLE, WORD);
BOOL __cdecl RegisterEOIHook(int, void (*)(int, int)), __cdecl RemoveEOIHook(int, void (*)(int, int));
void __cdecl ica_hw_interrupt(ULONG, ULONG, LONG);
BOOL __cdecl BiosKeyToInputRecord(PKEY_EVENT_RECORD);
void __cdecl c_setIP(USHORT), __cdecl CALLF(ULONG *);

static void __cdecl mapping_failed(DWORD status)
{
    ExitProcess(status == ERROR_SUCCESS ? ERROR_INVALID_ADDRESS : status);
}

static unsigned __cdecl operation(void)
{
    /* Check B2 first. Short BOP encodings do not have four readable bytes. */
    ULONG pc = c_getEIP() + c_getCS_BASE();
    USHORT suffix = c_sas_w_at(pc - 2);
    if (LOBYTE(suffix) != 0xb2 || c_sas_w_at(pc - 4) != 0xc5c4) return 256;
    return HIBYTE(suffix);
}

BOOL ntvdm_dpmi_initialize(void)
{
    static const mvdm_cpu_access providers = {
        ccpu_capture_debug_context, ccpu_restore_debug_context, ccpu_apply_debug_context,
        c_sas_memory_size, c_getPG, c_getVM, c_getCPL, selector_outside_GDT_LDT,
        ccpu_read_descriptor_fields, c_getMSW, c_getEFLAGS, host_DelayHwInterrupt,
        ica_hw_interrupt_cancel, mvdm_guest_location_acquire, mvdm_guest_location_release,
        mvdm_guest_location_copy_to_guest, c_sas_dw_at, c_sas_twenty_bit_wrapping_enabled,
        c_sas_fills, c_sas_storedw, c_sas_storew, c_sas_loads, c_sas_stores,
        c_GetLinAdd, c_GetPhyAdd, c_getCR0, c_getCR3, c_setCR0, c_setCR3,
        c_getGDT_BASE, c_getGDT_LIMIT, c_setGDT_BASE_LIMIT, VdmAllocateVirtualMemory,
        VdmFreeVirtualMemory, VdmAddVirtualMemory, VdmRemoveVirtualMemory,
        c_getEAX, c_getECX, c_getEDX, c_getESI, c_getEBX, c_getPE, c_setEAX,
        c_setEBX, c_setEDX, c_setESI, c_setCF, illegal_bop, operation,
        host_ica_lock, host_ica_unlock, VDDReserveIrqLine, VDDReleaseIrqLine,
        RegisterEOIHook, RemoveEOIHook, ica_hw_interrupt, BiosKeyToInputRecord,
        c_getIP, c_setIP, CALLF, mvdm_softpc_guest_memory_acquire,
        mvdm_softpc_guest_memory_release, mvdm_softpc_guest_memory_copy_from,
        mvdm_softpc_guest_memory_copy_to, mapping_failed, c_getDS, c_getES
    };
    return mvdm_cpu_access_install(&providers);
}
