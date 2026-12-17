#include "machine.h"

enum { API, VM_OFFSET, EXECUTABLE, GENERATION_LOW, GENERATION_HIGH, SEMAPHORE, WAITING,
       IRQ_ERROR, IRQ_DESCRIPTOR, IRQ_SERIAL_LOW, IRQ_SERIAL_HIGH, IRQ_COUNT, SCREEN_APPLIED, ACK, SYMBOLS };
enum { VM = 0x40000, STATE = 0x80, CLIENT = 0x41000, SEMAPHORE_HANDLE = 0x1234 };
enum { CLIENT_ESI = 4, CLIENT_EBX = 16, CLIENT_EDX = 20, CLIENT_ECX = 24, CLIENT_EAX = 28, CLIENT_FLAGS = 44 };

typedef struct {
    uint32_t waiting, executable;
    unsigned signals, waits, updates;
    int retire;
} Services;

static void driver_service(uc_engine *cpu, uint32_t vector, void *context)
{
    Services *services = context;
    uint32_t return_ip = machine_reg(cpu, UC_X86_REG_EIP);
    const uint32_t service = machine_get(cpu, return_ip);
    CHECK(vector == 0x20);
    if (service == 0x00170002) {
        CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0 && machine_reg(cpu, UC_X86_REG_ECX) == 0x041a);
        CHECK(machine_reg(cpu, UC_X86_REG_ESI) == 0 && machine_reg(cpu, UC_X86_REG_EDX) == 0);
        ++services->updates;
        machine_set(cpu, UC_X86_REG_EAX, 1);
        machine_set(cpu, UC_X86_REG_EIP, return_ip + 4);
        return;
    }
    CHECK(machine_reg(cpu, UC_X86_REG_EAX) == SEMAPHORE_HANDLE);
    if (service == 0x00010027) {
        CHECK(machine_get(cpu, services->waiting) == 1);
        CHECK(machine_reg(cpu, UC_X86_REG_ECX) == 0);
        if (services->retire) machine_put(cpu, services->executable, 0);
        ++services->waits;
    } else {
        CHECK(service == 0x00010028);
        ++services->signals;
    }
    machine_set(cpu, UC_X86_REG_EIP, return_ip + 4);
}

static void api_call(uc_engine *cpu, uint32_t entry, unsigned op, unsigned flags)
{
    machine_put(cpu, CLIENT + CLIENT_EAX, op);
    machine_put(cpu, CLIENT + CLIENT_FLAGS, flags);
    machine_call32(cpu, entry);
    CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM);
    CHECK(machine_reg(cpu, UC_X86_REG_EBP) == CLIENT);
}

void run_mltitask(machine_bytes payload)
{
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x100000);
    Services services = {0};
    uc_hook hook;
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < VM && offsets[API] < payload.size && offsets[VM_OFFSET] + 4 <= payload.size);
    for (unsigned i = EXECUTABLE; i <= WAITING; ++i) CHECK(offsets[i] <= 60);
    for (unsigned i = IRQ_ERROR; i < SYMBOLS; ++i) CHECK(offsets[i] + 4 <= payload.size);
    services.waiting = VM + STATE + offsets[WAITING];
    services.executable = VM + STATE + offsets[EXECUTABLE];
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    UC(uc_hook_add(cpu, &hook, UC_HOOK_INTR, (void *)(uintptr_t)driver_service, &services, 1, 0));
    /* Start after mouse restoration and stop at the real acknowledgement. */
    const uint32_t frame = 0xe0000;
    machine_put(cpu, frame + 28 + 16, VM);
    for (unsigned error = 0; error <= 1; ++error) {
        machine_set(cpu, UC_X86_REG_ESP, frame);
        machine_set(cpu, UC_X86_REG_EBX, 0);
        machine_set(cpu, UC_X86_REG_EAX, error);
        UC(uc_emu_start(cpu, offsets[SCREEN_APPLIED], offsets[ACK], 2000000, 100));
        CHECK(machine_reg(cpu, UC_X86_REG_EIP) == offsets[ACK] && services.updates == 1);
        CHECK(machine_reg(cpu, UC_X86_REG_ESP) == frame && machine_reg(cpu, UC_X86_REG_EAX) == error);
    }
    machine_set(cpu, UC_X86_REG_EBX, VM);
    machine_set(cpu, UC_X86_REG_EBP, CLIENT);
    api_call(cpu, offsets[API], 0, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_EAX) == 1 && machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203);
    machine_put(cpu, offsets[VM_OFFSET], STATE);
    machine_put(cpu, VM + STATE + offsets[EXECUTABLE], 1);
    machine_put(cpu, VM + STATE + offsets[GENERATION_LOW], 0x12345678);
    machine_put(cpu, VM + STATE + offsets[GENERATION_HIGH], 0x87654321);
    machine_put(cpu, VM + STATE + offsets[SEMAPHORE], SEMAPHORE_HANDLE);
    api_call(cpu, offsets[API], 0, 0x203);
    CHECK(machine_get(cpu, CLIENT + CLIENT_EAX) == 0x4e544d56 && machine_get(cpu, CLIENT + CLIENT_EBX) == VM);
    CHECK(machine_get(cpu, CLIENT + CLIENT_EDX) == 0x12345678 && machine_get(cpu, CLIENT + CLIENT_ESI) == 0x87654321);
    CHECK(machine_get(cpu, CLIENT + CLIENT_ECX) == 1 && machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x202);
    machine_put(cpu, CLIENT + CLIENT_ESI, 0x87654320);
    api_call(cpu, offsets[API], 3, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203 && !services.signals);
    machine_put(cpu, CLIENT + CLIENT_ESI, 0x87654321);
    api_call(cpu, offsets[API], 6, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203);
    api_call(cpu, offsets[API], 8, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203);
    api_call(cpu, offsets[API], 3, 0x203);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x202 && services.signals == 1);
    machine_put(cpu, services.waiting, 1);
    api_call(cpu, offsets[API], 2, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203 && !services.waits);
    machine_put(cpu, services.waiting, 0);
    api_call(cpu, offsets[API], 2, 0x203);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x202 && services.waits == 1);
    CHECK(!machine_get(cpu, services.waiting));
    services.retire = 1;
    api_call(cpu, offsets[API], 2, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203 && services.waits == 2);
    CHECK(!machine_get(cpu, services.waiting) && !machine_get(cpu, services.executable));
    machine_put(cpu, services.executable, 1);
    machine_put(cpu, offsets[IRQ_ERROR], 6);
    api_call(cpu, offsets[API], 5, 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x203);
    machine_put(cpu, offsets[IRQ_ERROR], 0);
    machine_put_word(cpu, offsets[IRQ_DESCRIPTOR], 3);
    machine_put(cpu, offsets[IRQ_SERIAL_LOW], 42);
    machine_put(cpu, offsets[IRQ_SERIAL_HIGH], 1);
    machine_put(cpu, offsets[IRQ_COUNT], 9);
    api_call(cpu, offsets[API], 5, 0x203);
    CHECK(machine_get(cpu, CLIENT + CLIENT_FLAGS) == 0x202);
    CHECK(machine_get(cpu, CLIENT + CLIENT_EBX) == 3 && machine_get(cpu, CLIENT + CLIENT_EDX) == 42);
    CHECK(machine_get(cpu, CLIENT + CLIENT_ESI) == 1 && machine_get(cpu, CLIENT + CLIENT_ECX) == 9);
    UC(uc_close(cpu));
    puts("PASS MLTITASK admission, generation validation, waits and notification status");
}
