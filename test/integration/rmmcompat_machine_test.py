"""Execute the authored adapter instructions with mocked VMM services.

Arguments: NASM -f bin -DRMM_TEST output, verified original RMM.PDR.
Requires Unicorn; original media is only read to supply a caller signature.
"""
import hashlib
import struct
import sys
from pathlib import Path

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR
from unicorn.x86_const import *

code = Path(sys.argv[1]).read_bytes()
rmm = Path(sys.argv[2]).read_bytes()
assert hashlib.sha256(rmm).hexdigest() == '209f29406247807c4193bfc443661a003b69f9391c11bb0b4e4f8a60aefbe2b0'
control, entry, view, pending, owner, old = struct.unpack('<6I', code[-24:])
u = Uc(UC_ARCH_X86, UC_MODE_32)
u.mem_map(0, 0x200000)
u.mem_write(0, code)
caller, frame, stack, stop, chain = 0x40000, 0x60000, 0x80000, 0x90000, 0x90010
signature = rmm[0x2693:0x26c9]
u.mem_write(caller, signature)

def put(addr, value):
    u.mem_write(addr, struct.pack('<I', value))

def get(addr):
    return struct.unpack('<I', u.mem_read(addr, 4))[0]

def interrupt(uc, number, data):
    assert number == 0x20
    ip = uc.reg_read(UC_X86_REG_EIP)
    service = get(ip)
    if service == 0x100a8:
        sp = uc.reg_read(UC_X86_REG_ESP)
        assert get(sp) == 2560 and get(sp+4) == 4
        uc.reg_write(UC_X86_REG_EAX, 0x50000)
    elif service == 0x10090:
        assert uc.reg_read(UC_X86_REG_EAX) == 0x10084
        assert uc.reg_read(UC_X86_REG_ESI) == entry
        uc.reg_write(UC_X86_REG_ESI, chain)
    else:
        raise AssertionError(hex(service))
    uc.reg_write(UC_X86_REG_EFLAGS, 2)
    uc.reg_write(UC_X86_REG_EIP, ip+4)

landed = []
def visit(uc, address, size, data):
    if address in (stop, chain, caller, caller+37, caller+1, 0x40ff0):
        landed.append(address)
        uc.emu_stop()

u.hook_add(UC_HOOK_INTR, interrupt)
u.hook_add(UC_HOOK_CODE, visit)

def run(address, ret, ax, client_ax=0, vm=0x70000):
    landed.clear()
    u.mem_write(frame, bytes(80))
    put(frame+28, client_ax)
    put(stack, ret)
    for reg, value in ((UC_X86_REG_EAX, ax), (UC_X86_REG_EBX, vm),
                       (UC_X86_REG_EBP, frame), (UC_X86_REG_ESP, stack),
                       (UC_X86_REG_ECX, 0x12345678), (UC_X86_REG_EDX, 0x87654321)):
        u.reg_write(reg, value)
    u.emu_start(address, 0x1fffff, count=10000)
    assert len(landed) == 1
    assert u.reg_read(UC_X86_REG_ECX) == 0x12345678
    assert u.reg_read(UC_X86_REG_EDX) == 0x87654321
    return landed[0]

assert run(control, stop, 0) == stop
assert get(view) == 0x50000 and get(old) == chain
assert u.mem_read(0x500c0, 26*88) == bytes(26*88)
assert get(0x50026) == 0x50000080 and get(0x50056) == 0x500000c0
assert run(entry, caller+37, 0x21, 0x5200) == chain  # no learned caller
assert run(entry, caller, 0x2f, 0x0802) == chain
assert run(entry, caller+1, 0x2f, 0x0803) == chain
assert run(entry, 0x40ff0, 0x2f, 0x0803) == chain  # page boundary
assert run(entry, caller, 0x2f, 0x0803) == caller
assert get(0x50008) == 1 and get(pending) == caller+37
assert u.mem_read(frame+60, 2) == b'\x00\x50'
assert get(frame) == 0x20 and get(frame+28) == 0
assert run(entry, caller+37, 0x21, 0x5200, vm=0x71000) == chain
assert run(entry, caller+1, 0x21, 0x5200) == chain
assert run(entry, caller+37, 0x21, 0x5200) == caller+37
assert u.mem_read(frame+56, 2) == b'\x00\x50' and get(frame+16) == 0x40
assert get(0x5000c) == 1 and get(pending) == 0
assert run(entry, caller+37, 0x21, 0x5200) == chain  # consumed context
assert u.mem_read(caller, len(signature)) == signature
print('PASS real adapter instructions: view bounds, caller/VM filtering, chaining, one-shot pairing, original code preservation')
