#include "vm_fixture.h"
#include "compat/guest-memory/mvdm_cpu_access_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned char compat_vm_test_guest_memory[256];
/* Conversion itself is exercised by keycode_object_contract_fixture using
 * the actual original object. This substitute checks the ingress boundary. */
static BOOL compat_vm_test_bios_key(PKEY_EVENT_RECORD key)
{
    if (key->wVirtualScanCode == 0x3b && !key->uChar.AsciiChar) {
        key->wVirtualKeyCode = VK_F1; key->wRepeatCount = 1;
        key->dwControlKeyState = 0; return TRUE;
    }
    if ((key->wVirtualScanCode != 0x1e && key->wVirtualScanCode != 0) || key->uChar.AsciiChar != 'a') return FALSE;
    key->wVirtualScanCode = 0x1e;
    key->wRepeatCount = 1; key->wVirtualKeyCode = 'A';
    key->uChar.UnicodeChar = L'a'; key->dwControlKeyState = 0;
    return TRUE;
}
static int compat_vm_test_copy_from(uint32_t address, uint8_t *bytes, uint32_t count)
{
    if (address > sizeof(compat_vm_test_guest_memory) || count > sizeof(compat_vm_test_guest_memory) - address) return 0;
    memcpy(bytes, compat_vm_test_guest_memory + address, count); return 1;
}
static int compat_vm_test_copy_to(uint32_t address, const uint8_t *bytes, uint32_t count)
{
    if (address > sizeof(compat_vm_test_guest_memory) || count > sizeof(compat_vm_test_guest_memory) - address) return 0;
    memcpy(compat_vm_test_guest_memory + address, bytes, count); return 1;
}

/* Unit boundary substitutes only: these do not prove real PIC/guest delivery. */
static void (*compat_vm_test_eoi)(int, int);
HANDLE compat_vm_test_owner;
HANDLE compat_vm_test_application_published;
static CRITICAL_SECTION compat_vm_test_ica;
int compat_vm_test_depth;
static LONG compat_vm_test_assertions;
#define COMPAT_VM_TEST_CHECK(x) do { InterlockedIncrement(&compat_vm_test_assertions); if (!(x)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
void compat_vm_test_lock(void) { EnterCriticalSection(&compat_vm_test_ica); ++compat_vm_test_depth; }
HANDLE compat_vm_test_completion_gate, compat_vm_test_completion_thread;
void compat_vm_test_unlock(void)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth > 0);
    HANDLE gate = --compat_vm_test_depth == 0 ? compat_vm_test_completion_gate : NULL;
    if (gate) compat_vm_test_completion_gate = NULL;
    LeaveCriticalSection(&compat_vm_test_ica);
    /* Run a pending completion at the first point a competing thread can enter. */
    if (gate) {
        COMPAT_VM_TEST_CHECK(SetEvent(gate));
        COMPAT_VM_TEST_CHECK(WaitForSingleObject(compat_vm_test_completion_thread, INFINITE) == WAIT_OBJECT_0);
    }
}
static WORD compat_vm_test_reserve(HANDLE h, WORD irq)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 0xffff && h);
    if (compat_vm_test_owner) return 0xffff;
    compat_vm_test_owner = h;
    return 15;
}
static BOOL compat_vm_test_release(HANDLE h, WORD irq)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && compat_vm_test_owner == h && irq == 15);
    compat_vm_test_owner = NULL;
    return TRUE;
}
static BOOL compat_vm_test_register_eoi(int irq, void (*proc)(int, int))
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 15);
    if (compat_vm_test_eoi) return FALSE;
    compat_vm_test_eoi = proc;
    return TRUE;
}
static BOOL compat_vm_test_remove_eoi(int irq, void (*proc)(int, int))
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && irq == 15 && compat_vm_test_eoi == proc);
    compat_vm_test_eoi = NULL;
    return TRUE;
}
static void compat_vm_test_raise(ULONG adapter, ULONG line, LONG count)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && compat_vm_test_owner && adapter == 1 && line == 7 && count == 1);
    if (compat_vm_test_application_published) SetEvent(compat_vm_test_application_published);
}
static void compat_vm_test_cancel(ULONG adapter, ULONG line)
{
    COMPAT_VM_TEST_CHECK(compat_vm_test_depth && adapter == 1 && line == 7);
    compat_vm_test_eoi(15, -1);
}

compat_guest_memory_cpu_access compat_vm_test_cpu;

void compat_vm_test_start(void)
{
    compat_vm_test_cpu.ica_lock = compat_vm_test_lock;
    compat_vm_test_cpu.ica_unlock = compat_vm_test_unlock;
    compat_vm_test_cpu.reserve_irq = compat_vm_test_reserve;
    compat_vm_test_cpu.release_irq = compat_vm_test_release;
    compat_vm_test_cpu.register_eoi = compat_vm_test_register_eoi;
    compat_vm_test_cpu.remove_eoi = compat_vm_test_remove_eoi;
    compat_vm_test_cpu.raise_interrupt = compat_vm_test_raise;
    compat_vm_test_cpu.cancel_interrupt = compat_vm_test_cancel;
    compat_vm_test_cpu.bios_key = compat_vm_test_bios_key;
    compat_vm_test_cpu.copy_memory_from = compat_vm_test_copy_from;
    compat_vm_test_cpu.copy_memory_to = compat_vm_test_copy_to;
    InitializeCriticalSection(&compat_vm_test_ica);
}

void compat_vm_test_stop(void)
{
    COMPAT_VM_TEST_CHECK(!compat_vm_test_depth && !compat_vm_test_owner);
    DeleteCriticalSection(&compat_vm_test_ica);
}

void compat_vm_test_acknowledge(void)
{
    compat_vm_test_eoi(15, 0);
}

const compat_guest_memory_cpu_access *compat_guest_memory_cpu_access_current(void)
{
    return &compat_vm_test_cpu;
}
