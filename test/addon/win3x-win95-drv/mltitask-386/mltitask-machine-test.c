#include "machine.h"

enum { API, VM_OFFSET, EXECUTABLE, GENERATION_LOW, GENERATION_HIGH, SEMAPHORE, WAITING,
       IRQ_ERROR, IRQ_DESCRIPTOR, IRQ_SERIAL_LOW, IRQ_SERIAL_HIGH, IRQ_COUNT, SCREEN_APPLIED, ACK,
       CONTROL, IRQ, WORK, KEY, MOUSE, HANDLE_IRQ, CP, SAVED, SHOWS, MASK, ADDRESS, APPLY, PACKED, SYMBOLS };
enum { VM = 0x40000, STATE = 0x80, CLIENT = 0x41000, SEMAPHORE_HANDLE = 0x1234 };
enum { CLIENT_ESI = 4, CLIENT_EBX = 16, CLIENT_EDX = 20, CLIENT_ECX = 24, CLIENT_EAX = 28, CLIENT_FLAGS = 44 };

typedef struct {
    uint32_t waiting, executable;
    unsigned signals, waits, updates;
    int retire, reject;
    unsigned generation, retired, destroyed, drains, eoi, masked, ack, keys, hides, shows, exchanges;
    uint8_t client[108];
} Services;

static void notify(uc_engine *cpu, Services *s, unsigned op)
{
    uint32_t dx = machine_reg(cpu, UC_X86_REG_EDX), si = machine_reg(cpu, UC_X86_REG_ESI);
    unsigned rc = 0;
    switch (op) {
    case 4: case 5:
        CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM && si == 0);
        if (op == 4) { ++s->generation; CHECK(dx == s->generation); if (s->reject) rc = 6; }
        else { CHECK(dx == s->generation); ++s->retired; }
        break;
    case 2:
        machine_set(cpu, UC_X86_REG_EDX, 42);
        machine_set(cpu, UC_X86_REG_ESI, 1);
        break;
    case 6:
        CHECK(dx == 42 && si == 1);
        ++s->drains;
        if (s->drains > 2) rc = s->drains == 3 ? 259 : 6;
        else {
            machine_set(cpu, UC_X86_REG_EBX, VM);
            machine_set(cpu, UC_X86_REG_EDX, s->drains);
            machine_set(cpu, UC_X86_REG_ESI, 0);
        }
        break;
    case 9: case 10:
        CHECK(si == 28 && machine_get(cpu, dx) == 12 && machine_get(cpu, dx+4) == 34);
        if (op == 9) { machine_put(cpu, dx+20, 1); rc = 122; }
        else { CHECK(machine_get(cpu, dx+24) == 13); ++s->ack; }
        break;
    case 12:
        CHECK(si == 12 && machine_get(cpu, dx) == 2 && machine_get(cpu, dx+8) == 437);
        if (s->keys++) rc = 259;
        else { machine_set(cpu, UC_X86_REG_EBX, 0xe00d); machine_set(cpu, UC_X86_REG_EDX, 1); }
        break;
    default: CHECK(0);
    }
    machine_set(cpu, UC_X86_REG_EAX, rc);
}

static void driver_service(uc_engine *cpu, uint32_t vector, void *context)
{
    Services *services = context;
    uint32_t return_ip = machine_reg(cpu, UC_X86_REG_EIP);
    const uint32_t service = machine_get(cpu, return_ip);
    if (vector == 0x21) {
        notify(cpu, services, service >> 8 & 255);
        machine_set(cpu, UC_X86_REG_EIP, return_ip + 2);
        return;
    }
    CHECK(vector == 0x20);
    machine_set(cpu, UC_X86_REG_EIP, return_ip + 4);
    switch (service) {
    case 0x10025:
        CHECK(machine_reg(cpu, UC_X86_REG_ECX) == 0);
        machine_set(cpu, UC_X86_REG_EAX, SEMAPHORE_HANDLE);
        machine_set(cpu, UC_X86_REG_EFLAGS, 2);
        return;
    case 0x10026: CHECK(machine_reg(cpu, UC_X86_REG_EAX) == SEMAPHORE_HANDLE); ++services->destroyed; return;
    case 0x10003: machine_set(cpu, UC_X86_REG_EBX, VM); return;
    case 0x30004: case 0x30008:
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 77);
        if (service == 0x30004) ++services->eoi; else ++services->masked;
        return;
    case 0x1008d: UC(uc_mem_read(cpu, CLIENT, services->client, sizeof(services->client))); return;
    case 0x1008e: UC(uc_mem_write(cpu, CLIENT, services->client, sizeof(services->client))); return;
    case 0x10082: case 0x10086: return;
    case 0x10084:
        if (machine_reg(cpu, UC_X86_REG_EAX) == 0x10) {
            CHECK(machine_word(cpu, CLIENT + CLIENT_EAX) == 0xf00);
            machine_put_word(cpu, CLIENT + CLIENT_EAX, 0x13);
            return;
        }
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x33);
        if (machine_word(cpu, CLIENT + CLIENT_EAX) == 2) ++services->hides;
        else if (machine_word(cpu, CLIENT + CLIENT_EAX) == 1) ++services->shows;
        else {
            CHECK(machine_word(cpu, CLIENT + CLIENT_EAX) == 0x14);
            CHECK(machine_word(cpu, CLIENT + CLIENT_ECX) == 7 && machine_word(cpu, CLIENT + 56) == 0xabcd);
            CHECK(machine_word(cpu, CLIENT + CLIENT_EDX) == 0x1234);
            ++services->exchanges;
        }
        return;
    }
    if (service == 0x00170002) {
        CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0 && machine_reg(cpu, UC_X86_REG_ECX) == 0x041a);
        CHECK(machine_reg(cpu, UC_X86_REG_ESI) == 0 && machine_reg(cpu, UC_X86_REG_EDX) == 0);
        ++services->updates;
        machine_set(cpu, UC_X86_REG_EAX, 1);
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
    for (unsigned i = IRQ_ERROR; i < CP; ++i) CHECK(offsets[i] + 4 <= payload.size);
    for (unsigned i = CP; i < APPLY; ++i) CHECK(offsets[i] <= 60);
    CHECK(offsets[APPLY] < payload.size && offsets[PACKED] < payload.size);
    services.waiting = VM + STATE + offsets[WAITING];
    services.executable = VM + STATE + offsets[EXECUTABLE];
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    /* Unicorn lacks CCPU BOPs. Trap only the C4 C5 B2 prefix in emulated memory. */
    for (size_t i = 0; i + 4 <= payload.size; ++i)
        if (!memcmp(payload.data + i, "\xc4\xc5\xb2", 3)) machine_put_word(cpu, i, 0x21cd);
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
    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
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
    machine_put(cpu, services.executable, 0);
    const unsigned events[] = {7, 0x0b, 0x0c, 7};
    for (unsigned i = 0; i < 4; ++i) {
        machine_set(cpu, UC_X86_REG_EAX, events[i]);
        machine_call32(cpu, offsets[CONTROL]);
        CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    }
    CHECK(services.generation == 2 && services.retired == 1 && services.destroyed == 1);
    machine_put(cpu, offsets[HANDLE_IRQ], 77);
    services.signals = 0;
    machine_call32(cpu, offsets[IRQ]);
    CHECK(services.drains == 3 && services.signals == 1 && services.eoi == 1 && !services.masked);
    machine_call32(cpu, offsets[IRQ]);
    CHECK(services.masked == 1 && services.eoi == 2 && machine_get(cpu, offsets[IRQ_ERROR]) == 6);
    machine_set(cpu, UC_X86_REG_EDX, 12);
    machine_set(cpu, UC_X86_REG_ESI, 34);
    machine_call32(cpu, offsets[WORK]);
    CHECK(services.ack == 1 && machine_reg(cpu, UC_X86_REG_ECX) == 1 && services.updates == 1);
    machine_put(cpu, VM + STATE + offsets[CP], 437);
    for (int peek = 1; peek >= -1; --peek) {
        machine_put(cpu, CLIENT + CLIENT_EAX, peek > 0 ? 0x100 : 0);
        machine_call32(cpu, offsets[KEY]);
        CHECK((machine_reg(cpu, UC_X86_REG_EFLAGS) & 1) == (peek < 0 ? 1u : 0u));
        if (peek >= 0) CHECK(machine_word(cpu, CLIENT + CLIENT_EAX) == 0x1c0d && services.keys == 1);
    }
    machine_put_word(cpu, VM + STATE + offsets[SAVED], 1);
    machine_put(cpu, VM + STATE + offsets[SHOWS], 2);
    machine_put_word(cpu, VM + STATE + offsets[MASK], 7);
    machine_put(cpu, VM + STATE + offsets[ADDRESS], 0xabcd1234);
    machine_call32(cpu, offsets[MOUSE]);
    machine_call32(cpu, offsets[MOUSE]);
    CHECK(services.hides == 2 && services.exchanges == 1 && machine_get(cpu, CLIENT + CLIENT_EAX) == 0);
    services.reject = 1;
    for (unsigned i = 1; i < 4; ++i) {
        machine_set(cpu, UC_X86_REG_EAX, events[i]);
        machine_call32(cpu, offsets[CONTROL]);
    }
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    CHECK(!machine_get(cpu, services.executable) && !machine_get(cpu, VM + STATE + offsets[SEMAPHORE]));
    CHECK(services.generation == 3 && services.destroyed == 3);
    /* The VIDEO trailer wins over a conflicting base page before any BIOS call. */
    enum { PAGE = 0x50000, VIDEO = PAGE+36+4, STYLE = VIDEO+1056, CELLS = STYLE+16420 };
    machine_put(cpu, PAGE, 2);
    machine_put(cpu, PAGE+4, 1);
    machine_put(cpu, PAGE+32, 16);
    machine_put(cpu, VIDEO, 0x31564d56);
    machine_put(cpu, VIDEO+4, 1);
    machine_put(cpu, VIDEO+8, 2);
    machine_put(cpu, VIDEO+12, 1);
    machine_put(cpu, VIDEO+1052, 1);
    machine_put(cpu, STYLE, 16);
    for (unsigned stride = 4; stride <= 6; stride += 2) {
        machine_put(cpu, PAGE+36, 0xdeadbeef);
        machine_put(cpu, VIDEO+16, stride);
        machine_put(cpu, VIDEO+24, 16420+stride);
        machine_put(cpu, CELLS, 0x0741);
        machine_put_word(cpu, CELLS+stride/2, 0x0742);
        machine_set(cpu, UC_X86_REG_EDX, PAGE);
        machine_set(cpu, UC_X86_REG_ESI, CELLS+stride-PAGE);
        machine_call32(cpu, offsets[APPLY]);
        CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 50); /* rejected BIOS mode */
        machine_set(cpu, UC_X86_REG_EDI, PAGE);
        machine_set(cpu, UC_X86_REG_ESI, VIDEO);
        machine_call32(cpu, offsets[PACKED]);
        uint32_t cells = machine_reg(cpu, UC_X86_REG_EAX);
        CHECK(cells == (stride == 4 ? (uint32_t)CELLS : PAGE+36u));
        CHECK(machine_get(cpu, cells) == 0x07420741);
        if (stride == 4) CHECK(machine_get(cpu, PAGE+36) == 0xdeadbeef);
    }
    CHECK(services.hides == 4 && services.shows == 2);
    UC(uc_close(cpu));
    puts("PASS MLTITASK admission, generation validation, waits and notification status");
}
