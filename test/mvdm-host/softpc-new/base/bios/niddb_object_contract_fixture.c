/* Exercise the original virtual.obj through its public host entry points.
 * CPU registers and the BIOS virtualising byte are controlled boundaries.
 * No freed allocation is dereferenced. This is not a guest runtime test.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef MVDM_NIDDB_EXPECT_POINTER_BYTES
#define MVDM_NIDDB_EXPECT_POINTER_BYTES 4
#endif
typedef char mvdm_host_bios_test_niddb_pointer_abi_check[
    sizeof(void *) == MVDM_NIDDB_EXPECT_POINTER_BYTES ? 1 : -1];

extern void **NIDDB_Allocate_Instance_Data(int, void (*)(void **), void (*)(void));
extern void NIDDB_Deallocate_Instance_Data(void **);
extern void virtual_device_trap(void);
extern void virtual_swap_instance(void);
extern int NIDDB_is_active(void);

static uint32_t mvdm_host_bios_test_eax_value, mvdm_host_bios_test_ebx_value;
static uint16_t mvdm_host_bios_test_cx_value;
static unsigned mvdm_host_bios_test_registrations;
static uint8_t mvdm_host_bios_test_current_virtual_byte;
static int mvdm_host_bios_test_errors;
static void **mvdm_host_bios_test_registered_instance;
static uintptr_t mvdm_host_bios_test_expected_termination;
static unsigned mvdm_host_bios_test_termination_count;

static void mvdm_host_bios_test_termination_callback(void)
{
    if ((uintptr_t)*mvdm_host_bios_test_registered_instance != mvdm_host_bios_test_expected_termination) ++mvdm_host_bios_test_errors;
    ++mvdm_host_bios_test_termination_count;
}

uint32_t c_getEAX(void) { return mvdm_host_bios_test_eax_value; }
uint32_t c_getEBX(void) { return mvdm_host_bios_test_ebx_value; }
uint16_t c_getBX(void) { return (uint16_t)mvdm_host_bios_test_ebx_value; }
uint16_t c_getCX(void) { return mvdm_host_bios_test_cx_value; }
uint16_t c_getDX(void) { return 0; }
void c_setEAX(uint32_t value) { mvdm_host_bios_test_eax_value = value; }
void c_setEDX(uint32_t value) { (void)value; }
void c_setCF(uint32_t value) { if (value) ++mvdm_host_bios_test_errors; }
uint8_t c_sas_hw_at(uint32_t address) { (void)address; return mvdm_host_bios_test_current_virtual_byte; }
int c_SasRegisterVirtualSelectors(uint16_t a, uint16_t b) {
    if (a != 0x0c || b != 0x14) ++mvdm_host_bios_test_errors;
    ++mvdm_host_bios_test_registrations;
    return 1;
}
void host_error(int code, int action, const char *text, ...)
{ (void)code; (void)action; (void)text; ++mvdm_host_bios_test_errors; }
void ClearInstanceDataMarking(void) { }

static uint32_t mvdm_host_bios_test_control(uint32_t command, uint32_t handle)
{
    mvdm_host_bios_test_eax_value = command;
    mvdm_host_bios_test_ebx_value = handle;
    virtual_device_trap();
    return mvdm_host_bios_test_eax_value;
}

static uintptr_t mvdm_host_bios_test_reuse_instances[3];
static unsigned mvdm_host_bios_test_reuse_seen;

static void mvdm_host_bios_test_reuse_termination_callback(void)
{
    uintptr_t actual = (uintptr_t)*mvdm_host_bios_test_registered_instance;
    unsigned i;
    for (i = 0; i != 3 && mvdm_host_bios_test_reuse_instances[i] != actual; ++i) {}
    if (i == 3 || (mvdm_host_bios_test_reuse_seen & (1u << i))) ++mvdm_host_bios_test_errors;
    else mvdm_host_bios_test_reuse_seen |= 1u << i;
}

static int mvdm_host_bios_test_verify_three_vm_reuse(void)
{
    void **instance = NIDDB_Allocate_Instance_Data(16, NULL,
        mvdm_host_bios_test_reuse_termination_callback);
    uintptr_t snapshot, active, replacement;
    uint32_t ids[3], replacement_id;
    if (!instance || !*instance) return 2;
    mvdm_host_bios_test_registered_instance = instance;
    snapshot = (uintptr_t)*instance;
    ids[0] = mvdm_host_bios_test_control(3, 100); mvdm_host_bios_test_reuse_instances[0] = (uintptr_t)*instance;
    ids[1] = mvdm_host_bios_test_control(9, 200); mvdm_host_bios_test_reuse_instances[1] = (uintptr_t)*instance;
    ids[2] = mvdm_host_bios_test_control(9, 300); mvdm_host_bios_test_reuse_instances[2] = (uintptr_t)*instance;
    if (mvdm_host_bios_test_errors || ids[0] == ids[1] || ids[0] == ids[2] || ids[1] == ids[2]) return 2;
    mvdm_host_bios_test_current_virtual_byte = (uint8_t)ids[1];
    virtual_swap_instance();
    active = (uintptr_t)*instance;
    if (active != mvdm_host_bios_test_reuse_instances[1]) return 2;
    mvdm_host_bios_test_reuse_seen = 0;
    mvdm_host_bios_test_control(11, 100);
    if (mvdm_host_bios_test_errors || mvdm_host_bios_test_reuse_seen != 1u) return 2;
    /* Device access selects the guest VM through the original BOP boundary. */
    virtual_swap_instance();
    if ((uintptr_t)*instance != active) {
        puts("FAIL: device boundary did not select the surviving active instance");
        return 1;
    }
    replacement_id = mvdm_host_bios_test_control(9, 400);
    replacement = (uintptr_t)*instance;
    if (mvdm_host_bios_test_errors || replacement_id != ids[0] || !replacement || replacement == active) return 2;
    mvdm_host_bios_test_current_virtual_byte = (uint8_t)ids[1];
    virtual_swap_instance();
    if ((uintptr_t)*instance != active) return 2;
    mvdm_host_bios_test_current_virtual_byte = (uint8_t)replacement_id;
    virtual_swap_instance();
    if ((uintptr_t)*instance != replacement) return 2;
    mvdm_host_bios_test_reuse_instances[0] = replacement;
    mvdm_host_bios_test_reuse_seen = 0;
    mvdm_host_bios_test_control(5, 100);
    if (mvdm_host_bios_test_errors || mvdm_host_bios_test_reuse_seen != 7u || (uintptr_t)*instance != snapshot ||
            NIDDB_is_active()) return 2;
    NIDDB_Deallocate_Instance_Data(instance);
    puts("NIDDB_THREE_VM_REUSE active=1 reused=1 callbacks=3 cleanup=1");
    return 0;
}

int main(void)
{
    void **instance = NIDDB_Allocate_Instance_Data(16, NULL, mvdm_host_bios_test_termination_callback);
    uint32_t system_id, child_id;
    uintptr_t snapshot_address, system_address, child_address;
    mvdm_host_bios_test_control(1, 0x0c);
    mvdm_host_bios_test_cx_value = 0x14;
    mvdm_host_bios_test_control(1, 0);
    if (mvdm_host_bios_test_registrations) return 2;
    mvdm_host_bios_test_control(1, 0x0c);
    if (mvdm_host_bios_test_registrations != 1 || mvdm_host_bios_test_errors) return 2;
    mvdm_host_bios_test_cx_value = 0;
    if (!instance || !*instance) return 2;
    mvdm_host_bios_test_registered_instance = instance;
    snapshot_address = (uintptr_t)*instance;
    ((unsigned char *)*instance)[0] = 0x11;
    system_id = mvdm_host_bios_test_control(3, 100);
    system_address = (uintptr_t)*instance;
    if (((unsigned char *)*instance)[0] != 0x11) return 2;
    ((unsigned char *)*instance)[0] = 0x22;
    child_id = mvdm_host_bios_test_control(9, 200);
    child_address = (uintptr_t)*instance;
    if (mvdm_host_bios_test_errors || system_id == child_id || system_address == child_address) return 2;
    if (((unsigned char *)*instance)[0] != 0x11) return 2;
    ((unsigned char *)*instance)[0] = 0x33;
    mvdm_host_bios_test_current_virtual_byte = (uint8_t)system_id;
    virtual_swap_instance();
    if ((uintptr_t)*instance != system_address || ((unsigned char *)*instance)[0] != 0x22) return 2;
    mvdm_host_bios_test_expected_termination = child_address;
    mvdm_host_bios_test_control(11, 200);
    if (mvdm_host_bios_test_errors || mvdm_host_bios_test_termination_count != 1) return 2;
    virtual_swap_instance();
    if ((uintptr_t)*instance != system_address) {
        printf("FAIL: device boundary selected retired instance\n");
        mvdm_host_bios_test_control(5, 100);
        NIDDB_Deallocate_Instance_Data(instance);
        return 1;
    }
    child_id = mvdm_host_bios_test_control(9, 201);
    child_address = (uintptr_t)*instance;
    if (child_address == system_address || mvdm_host_bios_test_errors) return 2;
    if (((unsigned char *)*instance)[0] != 0x11) return 2;
    mvdm_host_bios_test_expected_termination = child_address;
    mvdm_host_bios_test_control(11, 201);
    if (mvdm_host_bios_test_errors || mvdm_host_bios_test_termination_count != 2) return 2;
    virtual_swap_instance();
    if ((uintptr_t)*instance != system_address || ((unsigned char *)*instance)[0] != 0x22) {
        puts("FAIL: device boundary did not select surviving system instance");
        return 1;
    }
    mvdm_host_bios_test_expected_termination = system_address;
    mvdm_host_bios_test_control(11, 100);
    if (mvdm_host_bios_test_errors || mvdm_host_bios_test_termination_count != 3) return 2;
    if (!NIDDB_is_active()) return 1;
    mvdm_host_bios_test_control(5, 100); /* Original System_Exit restores the snapshot. */
    if ((uintptr_t)*instance != snapshot_address || ((unsigned char *)*instance)[0] != 0x11) {
        puts("FAIL: System_Exit did not restore snapshot pointers");
        return 1;
    }
    if (NIDDB_is_active() || (uintptr_t)*instance != snapshot_address) return 1;
    NIDDB_Deallocate_Instance_Data(instance);
    printf("NIDDB_OBJECT_CONTRACT checks=15 failures=0 callbacks=%u\n", mvdm_host_bios_test_termination_count);
    if (mvdm_host_bios_test_errors) return 2;
    return mvdm_host_bios_test_verify_three_vm_reuse();
}
