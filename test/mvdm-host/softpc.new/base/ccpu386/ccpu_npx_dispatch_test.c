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
#define GET_NE() numeric_error
#define GET_IF() interrupts_enabled
#define GET_EIP() instruction_pointer

static int numeric_error, interrupts_enabled, acknowledged, handled;
static unsigned raised, acknowledgements, hooks, guest_interrupts, faults, failures;
static unsigned delivered_vector;
static int EXT, NpxException;
static IU32 NpxFIP, CCPU_save_EIP, instruction_pointer;
static jmp_buf fault_return;
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "line %u: %s\n", __LINE__, #condition); ++failures; } } while (0)

static void ica_hw_interrupt(int controller, int level, int count)
{
    CHECK(controller == ICA_SLAVE && level == CPU_AT_NPX_INT && count == 1);
    ++raised;
}
static IS32 ica_intack(IU32 *address)
{
    ++acknowledgements;
    *address = 0;
    return acknowledged;
}
BOOL host_hwint_hook(IS32 vector)
{
    ++hooks;
    CHECK(vector == acknowledged && EXT == EXTERNAL);
    if (handled) instruction_pointer = 0x2222;
    return handled;
}
static void do_intrupt(IU16 vector, int software, int error, IU16 code)
{
    CHECK(!software && !error && code == 0 && EXT == EXTERNAL);
    ++guest_interrupts;
    delivered_vector = vector;
    instruction_pointer = 0x3333;
}
static void Int16(void)
{
    ++faults;
    longjmp(fault_return, 1); /* Actual CPU exception delivery does not return. */
}

/* Current zfrsrvd.c bodies, extracted by the shared fixed-source projector. */
#include "npx-dispatch.inc"

static void run_case(const char *name, int enabled, int vector, int owned, int ne)
{
    unsigned before = failures;
    interrupts_enabled = enabled;
    acknowledged = vector;
    handled = owned;
    numeric_error = ne;
    raised = acknowledgements = hooks = guest_interrupts = faults = 0;
    EXT = 0;
    NpxException = TRUE;
    NpxFIP = 0x1234;
    CCPU_save_EIP = instruction_pointer = 0x1111;
    DoNpxException();
    CHECK(!NpxException && NpxIntrNeeded);
    NpxFIP = 0x5678;
    if (!setjmp(fault_return)) TakeNpxExceptionInt();
    CHECK(!NpxIntrNeeded && NpxFIP == 0x1234);
#ifdef SPC486
    if (ne) {
        CHECK(faults == 1 && !raised && !acknowledgements && !hooks && !guest_interrupts);
        CHECK(CCPU_save_EIP == 0x1111);
    } else
#endif
    {
        CHECK(raised == 1 && faults == 0);
        CHECK(acknowledgements == (unsigned)enabled);
        if (!enabled || vector == -1) {
            CHECK(!hooks && !guest_interrupts && CCPU_save_EIP == 0x1111 && EXT == 0);
        } else {
            CHECK(hooks == 1 && guest_interrupts == (unsigned)!owned);
            CHECK(CCPU_save_EIP == (owned ? 0x2222u : 0x3333u));
            if (!owned) CHECK(delivered_vector == (unsigned)vector);
        }
    }
    fprintf(stdout, "%s: %s ack=%u hook=%u guest=%u fault=%u\n",
        name, failures == before ? "PASS" : "FAIL", acknowledgements, hooks, guest_interrupts, faults);
}

int main(void)
{
    run_case("IF clear leaves IRQ pending", 0, 0x75, 0, 0);
    run_case("masked IRQ has no vector", 1, -1, 0, 0);
    run_case("host owns acknowledged IRQ", 1, 0x75, 1, 0);
    run_case("guest owns acknowledged IRQ", 1, 0x75, 0, 0);
    run_case("lowest vector reaches guest", 1, 0, 0, 0);
    run_case("highest vector reaches guest", 1, 255, 0, 0);
    run_case("highest vector reaches host", 1, 255, 1, 0);
#ifdef SPC486
    run_case("NE selects numeric fault", 1, 0x75, 1, 1);
#endif
    printf("CCPU_NPX_DISPATCH failures=%u\n", failures);
    return failures ? 1 : 0;
}
