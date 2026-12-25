#include <stdint.h>
#include <stdio.h>
#include <setjmp.h>
#include <windows.h>

typedef uint32_t IU32;
typedef uint16_t IU16;
typedef int32_t IS32;
typedef int IBOOL;
#define GLOBAL
#define LOCAL static
#define VOID void
#define ICA_SLAVE 1
#define CPU_AT_NPX_INT 5
#define EXTERNAL 1
#define GET_NE() mvdm_host_ccpu386_test_numeric_error
#define GET_IF() mvdm_host_ccpu386_test_interrupts_enabled
#define GET_EIP() mvdm_host_ccpu386_test_instruction_pointer

static int mvdm_host_ccpu386_test_numeric_error, mvdm_host_ccpu386_test_interrupts_enabled, mvdm_host_ccpu386_test_acknowledged, mvdm_host_ccpu386_test_handled;
static unsigned mvdm_host_ccpu386_test_raised, mvdm_host_ccpu386_test_acknowledgements, mvdm_host_ccpu386_test_hooks, mvdm_host_ccpu386_test_guest_interrupts, mvdm_host_ccpu386_test_faults, mvdm_host_ccpu386_test_failures;
static unsigned mvdm_host_ccpu386_test_delivered_vector;
static int EXT, NpxException;
static IU32 NpxFIP, CCPU_save_EIP, mvdm_host_ccpu386_test_instruction_pointer;
static jmp_buf mvdm_host_ccpu386_test_fault_return;
#define MVDM_HOST_CCPU386_TEST_CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "line %u: %s\n", __LINE__, #condition); ++mvdm_host_ccpu386_test_failures; } } while (0)

static void ica_hw_interrupt(int controller, int level, int count)
{
    MVDM_HOST_CCPU386_TEST_CHECK(controller == ICA_SLAVE && level == CPU_AT_NPX_INT && count == 1);
    ++mvdm_host_ccpu386_test_raised;
}
static IS32 ica_intack(IU32 *address)
{
    ++mvdm_host_ccpu386_test_acknowledgements;
    *address = 0;
    return mvdm_host_ccpu386_test_acknowledged;
}
BOOL host_hwint_hook(IS32 vector)
{
    ++mvdm_host_ccpu386_test_hooks;
    MVDM_HOST_CCPU386_TEST_CHECK(vector == mvdm_host_ccpu386_test_acknowledged && EXT == EXTERNAL);
    if (mvdm_host_ccpu386_test_handled) mvdm_host_ccpu386_test_instruction_pointer = 0x2222;
    return mvdm_host_ccpu386_test_handled;
}
static void do_intrupt(IU16 vector, int software, int error, IU16 code)
{
    MVDM_HOST_CCPU386_TEST_CHECK(!software && !error && code == 0 && EXT == EXTERNAL);
    ++mvdm_host_ccpu386_test_guest_interrupts;
    mvdm_host_ccpu386_test_delivered_vector = vector;
    mvdm_host_ccpu386_test_instruction_pointer = 0x3333;
}
static void Int16(void)
{
    ++mvdm_host_ccpu386_test_faults;
    longjmp(mvdm_host_ccpu386_test_fault_return, 1); /* Actual CPU exception delivery does not return. */
}

/* Current zfrsrvd.c bodies, extracted by the shared fixed-source projector. */
#include "npx-dispatch.inc"

static void mvdm_host_ccpu386_test_run_case(const char *name, int enabled, int vector, int owned, int ne)
{
    unsigned before = mvdm_host_ccpu386_test_failures;
    mvdm_host_ccpu386_test_interrupts_enabled = enabled;
    mvdm_host_ccpu386_test_acknowledged = vector;
    mvdm_host_ccpu386_test_handled = owned;
    mvdm_host_ccpu386_test_numeric_error = ne;
    mvdm_host_ccpu386_test_raised = mvdm_host_ccpu386_test_acknowledgements = mvdm_host_ccpu386_test_hooks = mvdm_host_ccpu386_test_guest_interrupts = mvdm_host_ccpu386_test_faults = 0;
    EXT = 0;
    NpxException = TRUE;
    NpxFIP = 0x1234;
    CCPU_save_EIP = mvdm_host_ccpu386_test_instruction_pointer = 0x1111;
    DoNpxException();
    MVDM_HOST_CCPU386_TEST_CHECK(!NpxException && NpxIntrNeeded);
    NpxFIP = 0x5678;
    if (!setjmp(mvdm_host_ccpu386_test_fault_return)) TakeNpxExceptionInt();
    MVDM_HOST_CCPU386_TEST_CHECK(!NpxIntrNeeded && NpxFIP == 0x1234);
#ifdef SPC486
    if (ne) {
        MVDM_HOST_CCPU386_TEST_CHECK(mvdm_host_ccpu386_test_faults == 1 && !mvdm_host_ccpu386_test_raised && !mvdm_host_ccpu386_test_acknowledgements && !mvdm_host_ccpu386_test_hooks && !mvdm_host_ccpu386_test_guest_interrupts);
        MVDM_HOST_CCPU386_TEST_CHECK(CCPU_save_EIP == 0x1111);
    } else
#endif
    {
        MVDM_HOST_CCPU386_TEST_CHECK(mvdm_host_ccpu386_test_raised == 1 && mvdm_host_ccpu386_test_faults == 0);
        MVDM_HOST_CCPU386_TEST_CHECK(mvdm_host_ccpu386_test_acknowledgements == (unsigned)enabled);
        if (!enabled || vector == -1) {
            MVDM_HOST_CCPU386_TEST_CHECK(!mvdm_host_ccpu386_test_hooks && !mvdm_host_ccpu386_test_guest_interrupts && CCPU_save_EIP == 0x1111 && EXT == 0);
        } else {
            MVDM_HOST_CCPU386_TEST_CHECK(mvdm_host_ccpu386_test_hooks == 1 && mvdm_host_ccpu386_test_guest_interrupts == (unsigned)!owned);
            MVDM_HOST_CCPU386_TEST_CHECK(CCPU_save_EIP == (owned ? 0x2222u : 0x3333u));
            if (!owned) MVDM_HOST_CCPU386_TEST_CHECK(mvdm_host_ccpu386_test_delivered_vector == (unsigned)vector);
        }
    }
    fprintf(stdout, "%s: %s ack=%u hook=%u guest=%u fault=%u\n",
        name, mvdm_host_ccpu386_test_failures == before ? "PASS" : "FAIL", mvdm_host_ccpu386_test_acknowledgements, mvdm_host_ccpu386_test_hooks, mvdm_host_ccpu386_test_guest_interrupts, mvdm_host_ccpu386_test_faults);
}

int main(void)
{
    mvdm_host_ccpu386_test_run_case("IF clear leaves IRQ pending", 0, 0x75, 0, 0);
    mvdm_host_ccpu386_test_run_case("masked IRQ has no vector", 1, -1, 0, 0);
    mvdm_host_ccpu386_test_run_case("host owns acknowledged IRQ", 1, 0x75, 1, 0);
    mvdm_host_ccpu386_test_run_case("guest owns acknowledged IRQ", 1, 0x75, 0, 0);
    mvdm_host_ccpu386_test_run_case("lowest vector reaches guest", 1, 0, 0, 0);
    mvdm_host_ccpu386_test_run_case("highest vector reaches guest", 1, 255, 0, 0);
    mvdm_host_ccpu386_test_run_case("highest vector reaches host", 1, 255, 1, 0);
#ifdef SPC486
    mvdm_host_ccpu386_test_run_case("NE selects numeric fault", 1, 0x75, 1, 1);
#endif
    printf("CCPU_NPX_DISPATCH failures=%u\n", mvdm_host_ccpu386_test_failures);
    return mvdm_host_ccpu386_test_failures ? 1 : 0;
}
