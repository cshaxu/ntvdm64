#include "machine.h"

enum { CONTROL, BROADCAST, VM_OFFSET, MOUSE_SEGMENT, SYMBOLS };
enum { VM = 0x40000, FRAME = 0x40100, V86 = 0x50000, VM_FIELD = 0x80 };

typedef struct {
    unsigned allocation, retirement, instance;
    unsigned busy, requests, unmasked, released, acknowledged, cleared;
    uint32_t irq, eoi, target;
    uint32_t refresh_pending, action, phase, saved_ax;
} niddb_services;

static void niddb(uc_engine *cpu, uint64_t address, uint32_t size, void *context)
{
    niddb_services *services = context;
    static const uint8_t instruction[] = {0xc4, 0xc4, 0xb1};
    uint8_t opcode[sizeof(instruction)];
    (void)size;
    if (address < 6) return;
    UC(uc_mem_read(cpu, address, opcode, sizeof(opcode)));
    if (opcode[0] == 0xcd && opcode[1] == 0x20) {
        uint32_t service = machine_get(cpu, (uint32_t)address + 2);
        uint32_t flags = machine_reg(cpu, UC_X86_REG_EFLAGS);
        static const unsigned sequence[] = {0x8d, 0x82, 0x48, 0x85, 0x86, 0x8e};
        if (service == 0x30001) {
            uint32_t descriptor = machine_reg(cpu, UC_X86_REG_EDI);
            CHECK(machine_get(cpu, descriptor) == 9);
            services->requests++;
            services->irq = machine_get(cpu, descriptor + 4);
            services->eoi = machine_get(cpu, descriptor + 12);
            machine_set(cpu, UC_X86_REG_EAX, 0x9123);
            machine_set(cpu, UC_X86_REG_EFLAGS, (flags & ~1u) | services->busy);
        } else if (service == 0x10003) {
            machine_set(cpu, UC_X86_REG_EBX, V86);
        } else if ((service >> 16) == 3) {
            CHECK(machine_reg(cpu, UC_X86_REG_EAX) == 0x9123);
            switch (service) {
            case 0x30009: ++services->unmasked; break;
            case 0x30002: services->target = machine_reg(cpu, UC_X86_REG_EBX); break;
            case 0x30004: ++services->acknowledged; break;
            case 0x30003: ++services->cleared; break;
            case 0x30011: ++services->released; break;
            default: CHECK(0);
            }
        } else if (service == 0x10004) {
            flags &= ~0x40u;
            if (machine_reg(cpu, UC_X86_REG_EBX) == V86) flags |= 0x40;
            machine_set(cpu, UC_X86_REG_EFLAGS, flags);
        } else if (service == 0x1000f) {
            CHECK(machine_reg(cpu, UC_X86_REG_EBX) == VM);
            services->refresh_pending = machine_reg(cpu, UC_X86_REG_ESI);
        } else {
            CHECK(services->phase < sizeof(sequence) / sizeof(sequence[0]));
            CHECK(service == 0x10000 + sequence[services->phase++]);
            if (service == 0x1008d) services->saved_ax = machine_get(cpu, FRAME + 28);
            if (service == 0x10048) {
                CHECK((machine_reg(cpu, UC_X86_REG_ECX) & 0xffff) == 0x2345);
                CHECK(!machine_reg(cpu, UC_X86_REG_EDX));
                services->action = machine_word(cpu, FRAME + 28);
            }
            if (service == 0x1008e) {
                machine_put(cpu, FRAME + 28, services->saved_ax);
                services->phase = 0;
            }
        }
        machine_set(cpu, UC_X86_REG_EIP, (uint32_t)address + 6);
        return;
    }
    if (memcmp(opcode, instruction, sizeof(instruction))) return;
    switch (machine_reg(cpu, UC_X86_REG_EAX)) {
    case 0x17: break;
    case 9: ++services->allocation; break;
    case 11: ++services->retirement; break;
    default: CHECK(0);
    }
    machine_set(cpu, UC_X86_REG_EAX, services->instance);
    machine_set(cpu, UC_X86_REG_EIP, (uint32_t)address + sizeof(instruction));
}

static void check_delivery(uc_engine *cpu, niddb_services *s, uint32_t target)
{
    uint32_t caller = machine_reg(cpu, UC_X86_REG_EBX);
    unsigned count = s->cleared;
    s->target = 0;
    machine_set(cpu, UC_X86_REG_EBX, target == VM ? V86 : VM);
    machine_set(cpu, UC_X86_REG_EAX, 0x9123);
    machine_call32(cpu, s->irq);
    CHECK(s->target == target && !(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    machine_set(cpu, UC_X86_REG_EBX, target);
    machine_call32(cpu, s->eoi);
    CHECK(s->acknowledged == count + 1 && s->cleared == count + 1);
    machine_set(cpu, UC_X86_REG_EBX, caller);
}

void run_insignia(machine_bytes payload)
{
    uint32_t offsets[SYMBOLS];
    uc_engine *cpu = machine_open(UC_MODE_32, 0x100000);
    niddb_services services = {0, 0, 7};
    uc_hook code;
    memcpy(offsets, machine_slice(payload, payload.size - sizeof(offsets), sizeof(offsets)), sizeof(offsets));
    CHECK(payload.size < VM);
    for (unsigned i = 0; i < SYMBOLS; ++i) CHECK(offsets[i] + 4 <= payload.size);
    UC(uc_mem_write(cpu, 0, payload.data, payload.size));
    machine_put(cpu, offsets[VM_OFFSET], VM_FIELD);
    machine_put_word(cpu, offsets[MOUSE_SEGMENT], 0x2345);
    machine_put(cpu, VM + 4, V86);
    machine_set(cpu, UC_X86_REG_EBP, FRAME);
    machine_set(cpu, UC_X86_REG_EBX, VM);
    UC(uc_hook_add(cpu, &code, UC_HOOK_CODE, (void *)(uintptr_t)niddb, &services, 1, payload.size - 1));

    machine_put_word(cpu, FRAME + 28, 0x1607);
    uint8_t unrelated[64] = {0};
    unrelated[28] = 7; unrelated[29] = 0x16;
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    machine_equal(cpu, FRAME, unrelated, sizeof(unrelated));
    /* A windowed VM starts with drawing off. Only display ownership matters. */
    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    machine_set(cpu, UC_X86_REG_EAX, 9);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.refresh_pending && services.requests == 1 && services.unmasked == 1);
    machine_call32(cpu, services.refresh_pending);
    CHECK(services.action == 2 && !services.phase);
    check_delivery(cpu, &services, V86);
    machine_set(cpu, UC_X86_REG_EAX, 9);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.requests == 1);
    services.refresh_pending = 0;
    machine_set(cpu, UC_X86_REG_EAX, 15);
    machine_set(cpu, UC_X86_REG_EDX, 13);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!services.refresh_pending);
    machine_set(cpu, UC_X86_REG_EDX, 10);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.refresh_pending);
    machine_call32(cpu, services.refresh_pending);
    CHECK(services.action == 3 && !services.phase);
    check_delivery(cpu, &services, VM);
    services.refresh_pending = 0;
    machine_set(cpu, UC_X86_REG_EBX, V86); /* system VM */
    machine_set(cpu, UC_X86_REG_EAX, 15);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.refresh_pending);
    machine_set(cpu, UC_X86_REG_EBX, VM);
    machine_call32(cpu, services.refresh_pending);
    CHECK(services.action == 2 && !services.phase);
    machine_set(cpu, UC_X86_REG_EAX, 11);
    machine_call32(cpu, offsets[CONTROL]);
    services.action = 0;
    machine_call32(cpu, services.refresh_pending);
    CHECK(!services.action && !services.phase);
    check_delivery(cpu, &services, V86);
    machine_set(cpu, UC_X86_REG_EAX, 5);
    machine_call32(cpu, offsets[CONTROL]);
    machine_set(cpu, UC_X86_REG_EAX, 0x17);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.released == 1);
    services.busy = 1;
    machine_set(cpu, UC_X86_REG_EAX, 9);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(services.requests == 2 && services.unmasked == 1 && services.released == 1);
    services.refresh_pending = 0;
    machine_equal(cpu, FRAME, unrelated, sizeof(unrelated));
    machine_put_word(cpu, FRAME + 16, 0x000c);
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 24) == 1);
    machine_call32(cpu, offsets[BROADCAST]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_word(cpu, FRAME + 60) == 0x2345 && !machine_word(cpu, FRAME + 28));

    machine_set(cpu, UC_X86_REG_EAX, 9);
    machine_call32(cpu, offsets[CONTROL]);
    machine_set(cpu, UC_X86_REG_EAX, 15);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!services.refresh_pending);
    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1));
    CHECK(machine_get(cpu, VM + VM_FIELD) == 1 && (machine_word(cpu, V86 + 0x4ac) & 255) == 7);
    machine_set(cpu, UC_X86_REG_EAX, 11);
    machine_call32(cpu, offsets[CONTROL]);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(!machine_get(cpu, VM + VM_FIELD) && services.retirement == 2);
    services.instance = 80;
    machine_set(cpu, UC_X86_REG_EAX, 7);
    machine_call32(cpu, offsets[CONTROL]);
    CHECK(machine_reg(cpu, UC_X86_REG_EFLAGS) & 1);
    CHECK(!machine_get(cpu, VM + VM_FIELD) && (machine_word(cpu, V86 + 0x4ac) & 255) == 7);
    CHECK(services.requests == 2);
    CHECK(services.allocation == 3 && services.retirement == 2);
    UC(uc_close(cpu));
    puts("PASS INSIGNIA mouse query and VM registration lifetime");
}
