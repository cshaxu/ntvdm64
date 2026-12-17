/* Check worker composition of the original CPU and Compat DPMI interfaces. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "compat/include/dpmi_services.h"
#include "compat/include/mvdm_cpu_access.h"
#include "ntvdm-exe/softpc/include/mvdm_dpmi_binding.h"

BOOL ThreadSetDebugContext(PULONG input)
{ (void)input; abort(); }
BOOL mvdm_debugger_read_debug_registers(USHORT selector, USHORT offset, PULONG output)
{ (void)selector; (void)offset; (void)output; abort(); }
static const ULONG captured[] = { 0x10, 0x21, 0x32, 0x43, 0x64, 0x75 };
void ccpu_capture_debug_context(ULONG *values, BOOL *pending)
{
    CopyMemory(values, captured, sizeof(captured));
    *pending = TRUE;
}
void ccpu_restore_debug_context(const ULONG *values, BOOL pending)
{ (void)values; (void)pending; abort(); }
void ccpu_apply_debug_context(const ULONG *values)
{ (void)values; abort(); }
ULONG c_sas_memory_size(void) { abort(); }
int c_getPG(void) { abort(); }
int c_getVM(void) { abort(); }
unsigned int c_getCPL(void) { abort(); }
BOOL selector_outside_GDT_LDT(USHORT selector, ULONG *address)
{ (void)selector; (void)address; abort(); }
void ccpu_read_descriptor_fields(ULONG address, ULONG *base, ULONG *limit, USHORT *access)
{ (void)address; (void)base; (void)limit; (void)access; abort(); }
int xtrn2phy(ULONG address, unsigned char access, ULONG *physical)
{ (void)address; (void)access; (void)physical; abort(); }
USHORT c_getMSW(void) { abort(); }
ULONG c_getEFLAGS(void) { abort(); }
BOOL host_DelayHwInterrupt(int irq, int count, ULONG delay)
{ (void)irq; (void)count; (void)delay; abort(); }
void ica_hw_interrupt_cancel(ULONG adapter, ULONG line)
{ (void)adapter; (void)line; abort(); }
int mvdm_softpc_guest_memory_copy_from(uint32_t address, uint8_t *bytes, uint32_t count)
{ (void)address; (void)bytes; (void)count; abort(); }
int mvdm_softpc_guest_memory_acquire(uint32_t address, uint32_t count,
    uint32_t access, guest_memory_lease **lease, uint8_t **bytes)
{ (void)address; (void)count; (void)access; (void)lease; (void)bytes; abort(); }
int mvdm_softpc_guest_memory_release(guest_memory_lease *lease, int commit)
{ (void)lease; (void)commit; abort(); }
static int mode_phase, mode_calls;
void mvdm_softpc_wow_page_domain_leave_protected(void)
{
    mode_phase = 1;
    ++mode_calls;
}
int mvdm_softpc_wow_page_domain_reenter_protected(void)
{
    ++mode_calls;
    return mode_phase;
}
/* These lease operations are not exercised by the debug-only fake CPU. */
int mvdm_guest_location_acquire(const mvdm_guest_location *p, uint32_t n,
    uint32_t access, mvdm_guest_location_lease *lease)
{ (void)p; (void)n; (void)access; (void)lease; return 0; }
int mvdm_guest_location_release(mvdm_guest_location_lease *lease, int commit)
{ (void)lease; (void)commit; return 0; }
int mvdm_guest_location_copy_to_guest(const mvdm_guest_location *p,
    const uint8_t *bytes, uint32_t n)
{ (void)p; (void)bytes; (void)n; return 0; }
/* Page-view operations are outside this debug-only fake CPU. */
ULONG c_sas_dw_at(ULONG address)
{ (void)address; abort(); }
int c_sas_twenty_bit_wrapping_enabled(void)
{ abort(); }
void c_sas_fills(ULONG address, BYTE value, ULONG count)
{ (void)address; (void)value; (void)count; abort(); }
void c_sas_storedw(ULONG address, ULONG value)
{ (void)address; (void)value; abort(); }
void c_sas_storew(ULONG address, USHORT value)
{ (void)address; (void)value; abort(); }
void c_sas_loads(ULONG address, BYTE *bytes, ULONG count)
{ (void)address; (void)bytes; (void)count; abort(); }
void c_sas_stores(ULONG address, BYTE *bytes, ULONG count)
{ (void)address; (void)bytes; (void)count; abort(); }
BYTE * c_GetLinAdd(ULONG address)
{ (void)address; abort(); }
BYTE * c_GetPhyAdd(ULONG address)
{ (void)address; abort(); }
ULONG c_getCR0(void)
{ abort(); }
ULONG c_getCR3(void)
{ abort(); }
void c_setCR0(ULONG value)
{ (void)value; abort(); }
void c_setCR3(ULONG value)
{ (void)value; abort(); }
ULONG c_getGDT_BASE(void)
{ abort(); }
USHORT c_getGDT_LIMIT(void)
{ abort(); }
void c_setGDT_BASE_LIMIT(ULONG base, USHORT limit)
{ (void)base; (void)limit; abort(); }
LONG VdmAllocateVirtualMemory(ULONG *address, ULONG bytes, BOOL commit)
{ (void)address; (void)bytes; (void)commit; abort(); }
LONG VdmFreeVirtualMemory(ULONG address)
{ (void)address; abort(); }
LONG VdmAddVirtualMemory(ULONG host_address, ULONG bytes, ULONG *intel_address)
{ (void)host_address; (void)bytes; (void)intel_address; abort(); }
LONG VdmRemoveVirtualMemory(ULONG address)
{ (void)address; abort(); }
/* BOP register operations are outside this debug-only fake CPU. */
ULONG c_getEAX(void)
{ abort(); }
ULONG c_getECX(void)
{ abort(); }
ULONG c_getEDX(void)
{ abort(); }
ULONG c_getESI(void)
{ abort(); }
ULONG c_getEBX(void)
{ abort(); }
USHORT c_getDS(void)
{ abort(); }
USHORT c_getES(void)
{ abort(); }
int c_getPE(void)
{ abort(); }
void c_setEAX(ULONG value)
{ (void)value; abort(); }
void c_setEBX(ULONG value)
{ (void)value; abort(); }
void c_setEDX(ULONG value)
{ (void)value; abort(); }
void c_setESI(ULONG value)
{ (void)value; abort(); }
void c_setCF(int value)
{ (void)value; abort(); }
void illegal_bop(void) { abort(); }
ULONG c_getCS_BASE(void) { abort(); }
ULONG c_getEIP(void) { abort(); }
USHORT c_sas_w_at(ULONG address) { (void)address; abort(); }
/* VM callbacks are outside this bounded debug unit's behavior. */
void host_ica_lock(void) { abort(); }
void host_ica_unlock(void) { abort(); }
WORD VDDReserveIrqLine(HANDLE owner, WORD irq) { (void)owner; (void)irq; abort(); }
BOOL VDDReleaseIrqLine(HANDLE owner, WORD irq) { (void)owner; (void)irq; abort(); }
BOOL RegisterEOIHook(int irq, void (*hook)(int,int)) { (void)irq; (void)hook; abort(); }
BOOL RemoveEOIHook(int irq, void (*hook)(int,int)) { (void)irq; (void)hook; abort(); }
void ica_hw_interrupt(ULONG adapter, ULONG line, LONG count) { (void)adapter; (void)line; (void)count; abort(); }
BOOL BiosKeyToInputRecord(PKEY_EVENT_RECORD key) { (void)key; abort(); }
USHORT c_getIP(void) { abort(); }
void c_setIP(USHORT ip) { (void)ip; abort(); }
void CALLF(unsigned long target[2]) { (void)target; abort(); }
int mvdm_softpc_guest_memory_copy_to(uint32_t address, const uint8_t *bytes, uint32_t count)
{ (void)address; (void)bytes; (void)count; abort(); }

#define CHECK(x) do { if (!(x)) { printf("FAIL line=%d\n", __LINE__); return 1; } } while (0)
/* Exercise the original allocating descriptor path with no native LDT changes. */
static LDT_ENTRY descriptors[4];
PLDT_ENTRY Ldt = descriptors;
static unsigned publications;
static LONG publication_status;
LONG __cdecl NtVdmControl(int service, PVOID data)
{
    (void)service;
    if (!data) abort();
    ++publications;
    return publication_status;
}
extern BOOL DpmiGetDebugRegisters(PULONG);
extern BOOL DpmiSetX86Descriptor(USHORT, USHORT);

int main(void)
{
    ULONG debug[7] = {0, 0, 0, 0, 0, 0, 0xfeed};
    compat_dpmi_services other;
    mvdm_cpu_access other_cpu;
    const mvdm_cpu_access *cpu;
    const compat_dpmi_services *dpmi;
    CHECK(!mvdm_cpu_access_install(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(!compat_dpmi_install(NULL) && GetLastError() == ERROR_INVALID_PARAMETER);
    CHECK(ntvdm_dpmi_initialize());
    CHECK(ntvdm_dpmi_initialize());

    cpu = mvdm_cpu_access_current();
    dpmi = compat_dpmi_current_services();
    CHECK(cpu->capture_debug == ccpu_capture_debug_context);
    CHECK(cpu->restore_debug == ccpu_restore_debug_context);
    CHECK(cpu->apply_debug == ccpu_apply_debug_context);
    CHECK(cpu->descriptor_fields == ccpu_read_descriptor_fields);
    CHECK(cpu->copy_memory_from == mvdm_softpc_guest_memory_copy_from);
    CHECK(cpu->fatal_mapping_error && cpu->copy_memory_to == mvdm_softpc_guest_memory_copy_to);
    CHECK(cpu->ds == c_getDS && cpu->es == c_getES);
    CHECK(dpmi->set_debug_context == ThreadSetDebugContext);
    CHECK(dpmi->read_debug_registers == mvdm_debugger_read_debug_registers);
    CHECK(dpmi->leave_protected == mvdm_softpc_wow_page_domain_leave_protected);
    CHECK(dpmi->reenter_protected == mvdm_softpc_wow_page_domain_reenter_protected);
    other_cpu = *mvdm_cpu_access_current();
    CHECK(!mvdm_cpu_access_install(&other_cpu) && GetLastError() == ERROR_ALREADY_INITIALIZED);
    other = *compat_dpmi_current_services();
    CHECK(!compat_dpmi_install(&other) && GetLastError() == ERROR_ALREADY_INITIALIZED);
    CHECK(cpu == mvdm_cpu_access_current() && dpmi == compat_dpmi_current_services());
    CHECK(!dpmi->reenter_protected());
    dpmi->leave_protected();
    CHECK(dpmi->reenter_protected() == 1 && mode_calls == 3);
    CHECK(DpmiGetDebugRegisters(debug));
    CHECK(!memcmp(debug, captured, sizeof(captured)) && debug[6] == 0xfeed);
    publication_status = -1;
    CHECK(!DpmiSetX86Descriptor(8, 3) && publications == 1);
    publication_status = 0;
    CHECK(DpmiSetX86Descriptor(8, 3) && publications == 2);
    puts("NTVDM_DPMI_BINDING_PASS");
    return 0;
}
