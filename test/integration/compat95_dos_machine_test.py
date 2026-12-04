"""Execute the real unified SYS instructions; mock only the DOS lookup APIs.

Usage: python compat95_dos_machine_test.py compat95.sys compat95.lst
"""
from pathlib import Path
import json
import re
import struct
import sys

sys.path = [p for p in sys.path
            if Path(p or ".").resolve() != Path(__file__).resolve().parent]
sys.path.insert(0, str(Path("build/krnlexec/python").resolve()))
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_INTR
from unicorn.x86_const import *

blob = Path(sys.argv[1]).read_bytes()
symbols = {}
pending = []
for line in Path(sys.argv[2]).read_text().splitlines():
    source = line[40:].strip()
    label = re.match(r"([A-Za-z_][\w]*):?(?:\s+(?:db|dw|dd|times)\b|:$)", source)
    if label:
        pending.append(label[1])
    address = re.match(r"\s*\d+\s+([0-9A-F]{8})\s", line)
    if address:
        for name in pending:
            symbols[name] = int(address[1], 16)
        pending.clear()

bios = bytearray([0x55] * 512)
struct.pack_into("<HH", bios, 0x24, 0x90, 0x70)
struct.pack_into("<HH", bios, 0x90, 0xa2, 0x70)
struct.pack_into("<5H8s", bios, 0xa2, 0xb4, 0x70, 0xa8c0, 0x1ec, 0x211, b"LPT3    ")
struct.pack_into("<5H8s", bios, 0xb4, 0xc6, 0x70, 0x8000, 0x1ec, 0x21e, b"COM2    ")
struct.pack_into("<HH", bios, 0xc6, 0, 0x1000)
rows = []
cases = ("good", "open-lpt3", "open-com2", "wrong-name", "wrong-attribute",
         "wrong-strategy", "cycle", "missing-predecessor", "duplicate-ios",
         "duplicate-compat", "unbounded-sft", "invalid-root")
for case in cases:
    u = Uc(UC_ARCH_X86, UC_MODE_16)
    u.mem_map(0, 0x110000)
    u.mem_write(0x20000, blob)
    u.mem_write(0x700, bytes(bios))
    # Real-shaped devmark and header for deferred HIMEM RMD discovery.
    u.mem_write(0xfff0, b"D" + struct.pack("<HH", 0x1000, 0x40) + bytes(3) + b"HIMEM   ")
    u.mem_write(0x10000, struct.pack("<5H8s", 0xffff, 0xffff, 0x8000, 0, 0, b"HIMEM   "))
    def put(p, v):
        u.mem_write(p, struct.pack("<H", v))
    def word(p):
        return struct.unpack("<H", u.mem_read(p, 2))[0]
    def far(p):
        return struct.unpack("<I", u.mem_read(p, 4))[0]
    for vector in (0x13, 0x19, 0x25, 0x26, 0x2f, 0x16):
        u.mem_write(vector * 4, struct.pack("<I", 0xf0001000))
    for r, v in ((UC_X86_REG_CS, 0x2000), (UC_X86_REG_DS, 0x2000),
                 (UC_X86_REG_ES, 0x3000), (UC_X86_REG_BX, 0x100),
                 (UC_X86_REG_SS, 0x5000), (UC_X86_REG_SP, 0x8000),
                 (UC_X86_REG_EFLAGS, 0x202)):
        u.reg_write(r, v)
    u.mem_write(0x20000 + symbols["request"], struct.pack("<HH", 0x100, 0x3000))
    u.mem_write(0x30100, bytes(32))
    u.mem_write(0x30112, struct.pack("<HH", 0x400, 0x3000))
    u.mem_write(0x30400, b"/ROOT=relative\0" if case == "invalid-root" else b"\0")
    put(0x58000, 0xff0)
    put(0x58002, 0x3000)
    if case == "wrong-name":
        u.mem_write(0x7ac, b"BAD!")
    if case == "wrong-attribute":
        put(0x7a6, 0x8000)
    if case == "wrong-strategy":
        put(0x7ba, 0x999)
    if case == "cycle":
        u.mem_write(0x724, struct.pack("<HH", 0x24, 0x70))
    if case == "missing-predecessor":
        put(0x724, 0xffff)
    if case.startswith("open-"):
        put(0x40200, 1)
        put(0x40205, 0x80)
        u.mem_write(0x40207, struct.pack("<HH", 0xa2 if case == "open-lpt3" else 0xb4, 0x70))
    before = bytes(u.mem_read(0x700, 512))
    ivt = bytes(u.mem_read(0, 0x400))
    services = []
    def interrupt(uc, n, _):
        ax = uc.reg_read(UC_X86_REG_AX)
        services.append((n, ax))
        flags = uc.reg_read(UC_X86_REG_EFLAGS) & ~1
        if n == 0x2f and ax == 0xe7a3:
            if case == "duplicate-ios":
                uc.reg_write(UC_X86_REG_AX, 0x4956)
        elif n == 0x2f and ax == 0xe798:
            if case == "duplicate-compat":
                uc.reg_write(UC_X86_REG_AX, 0)
        elif n == 0x2f and ax == 0x4310:
            uc.reg_write(UC_X86_REG_ES, 0xf000)
            uc.reg_write(UC_X86_REG_BX, 0x2000)
        elif n == 0x2f and ax == 0x1216:
            if uc.reg_read(UC_X86_REG_BX) == 0 or case == "unbounded-sft":
                uc.reg_write(UC_X86_REG_ES, 0x4000)
                uc.reg_write(UC_X86_REG_DI, 0x200)
            else:
                flags |= 1
        elif n == 0x21 and ax == 0x5200:
            uc.reg_write(UC_X86_REG_ES, 0x70)
            uc.reg_write(UC_X86_REG_BX, 2)
        else:
            raise AssertionError((n, hex(ax)))
        uc.reg_write(UC_X86_REG_EFLAGS, flags)
    u.hook_add(UC_HOOK_INTR, interrupt)
    u.emu_start(0x20000 + word(0x20008), 0x30ff0, count=30000)
    assert u.reg_read(UC_X86_REG_CS) == 0x3000, "Init did not return"
    status = word(0x30103)
    after = bytes(u.mem_read(0x700, 512))
    if case != "good":
        assert status == 0x810c and before == after and ivt == bytes(u.mem_read(0, 0x400)), case
        assert word(0x3010e) == 0, case
    else:
        assert status == 0x100
        end = word(0x3010e)
        assert symbols["ios_prepare"] >= end, "Preflight must be discardable"
        hook = (b"\x9c\x2e\xff\x0e" + struct.pack("<H", symbols["k_counter"])
                + b"\x75\x01\x90\x9d\xca\x02\x00")
        assert blob[symbols["k_return_hook"]:symbols["k_return_hook"] + len(hook)] == hook
        for name in ("multiplex", "d_read_vector", "d_swap", "d_int19",
                     "lpt_strategy", "lpt_interrupt", "com_interrupt",
                     "k_int16_entry", "collect_rmd"):
            assert symbols[name] < end, name
        ptr = far(0x790)
        assert ptr >> 16 == 0x2000
        h = bytes(u.mem_read(0x20000 + (ptr & 0xffff), 36))
        assert h[10:18] == b"LPT3    " and h[28:36] == b"COM2    "
        assert h[18:22] == struct.pack("<HH", 0xc6, 0x70)
        assert all(a == b for j, (a, b) in enumerate(zip(before, after))
                   if j not in (*range(0x90, 0x94), *range(0xb0, 0xb8)))
        vector = 0x20000000 + symbols["d_int13"]
        assert far(0x7b0) == far(0x7b4) == vector == far(0x13 * 4)
        assert (0x2f, 0xe7a4) not in services
        # A new exchange must affect the callback and reboot, not shadow fields.
        def invoke(name, interrupt_frame=True, stop=0x30ff0):
            u.reg_write(UC_X86_REG_CS, 0x2000)
            u.reg_write(UC_X86_REG_SP, 0x8000)
            put(0x58000, 0xff0)
            put(0x58002, 0x3000)
            put(0x58004, 0x202)
            u.emu_start(0x20000 + symbols[name], stop, count=2000)
            assert u.reg_read(UC_X86_REG_CS) * 16 + u.reg_read(UC_X86_REG_IP) == stop
            if stop == 0x30ff0:
                assert u.reg_read(UC_X86_REG_SP) == 0x8000 + (6 if interrupt_frame else 4)
        u.reg_write(UC_X86_REG_DS, 0x3100)
        u.reg_write(UC_X86_REG_DX, 0x100)
        u.reg_write(UC_X86_REG_ES, 0x3200)
        u.reg_write(UC_X86_REG_BX, 0x200)
        invoke("d_swap")
        assert far(0x7b4) == 0x31000100 and far(0x7b0) == 0x32000200
        assert u.reg_read(UC_X86_REG_DS) == u.reg_read(UC_X86_REG_ES) == 0x2000
        assert u.reg_read(UC_X86_REG_DX) == u.reg_read(UC_X86_REG_BX) == symbols["d_int13"]
        regs = {UC_X86_REG_EAX: 0x12345678, UC_X86_REG_EBX: 0x23456789,
                UC_X86_REG_ECX: 0x34567890, UC_X86_REG_EDX: 0x456789ab,
                UC_X86_REG_ESI: 0x56789abc, UC_X86_REG_EDI: 0x6789abcd,
                UC_X86_REG_EBP: 0x789abcde, UC_X86_REG_ESP: 0x8000,
                UC_X86_REG_DS: 0x4444, UC_X86_REG_ES: 0x3333,
                UC_X86_REG_FS: 0x5555, UC_X86_REG_GS: 0x6666,
                UC_X86_REG_EFLAGS: 0xa47}
        for r, v in regs.items():
            u.reg_write(r, v)
        stack = bytes(u.mem_read(0x58000, 16))
        invoke("d_read_vector", stop=0x31100)
        assert all(u.reg_read(r) == v for r, v in regs.items()), "FAR transfer changed registers"
        assert bytes(u.mem_read(0x58000, 16)) == stack
        for name, target in (("lpt_strategy", 0x8ec), ("lpt_interrupt", 0x911),
                             ("com_interrupt", 0x91e)):
            invoke(name, stop=target)
            assert all(u.reg_read(r) == v for r, v in regs.items()), name
        # BIOS handler returns via IRET; callback returns via RETF with DS=CS.
        u.mem_write(0x31100, bytes.fromhex("b4 42 cf"))
        u.mem_write(0x80, b"1234567890abcdef")
        u.reg_write(UC_X86_REG_DS, 0x2000)
        invoke("a_bios_a20_callback", False)
        assert u.reg_read(UC_X86_REG_AH) == 0x42 and u.reg_read(UC_X86_REG_DS) == 0x2000
        # Deferred RMD follows the migrated real chain, not a cached old chain.
        assert u.mem_read(0x20000 + symbols["rmd_ready"], 1) == b"\0"
        u.reg_write(UC_X86_REG_AX, 0x1690)
        u.reg_write(UC_X86_REG_BX, 0)
        u.reg_write(UC_X86_REG_ES, 0)
        invoke("multiplex")
        assert u.mem_read(0x20000 + symbols["rmd_ready"], 1) == b"\1"
        assert word(0x20000 + symbols["r_count"]) == 1
        assert far(0x20000 + symbols["r_himem_header"]) == 0x10000000
        invoke("d_int19", stop=0xf1000)
        assert far(0x13 * 4) == 0x32000200
        final_ivt = bytes(u.mem_read(0, 0x400))
        u.mem_write(0x30102, b"\xff")
        invoke("interrupt", False)
        assert word(0x30103) == 0x8103
        assert bytes(u.mem_read(0, 0x400)) == final_ivt
    rows.append({"case": case, "status": hex(status)})
print(json.dumps({"result": "pass", "scope": "real instructions, synthetic DOS data",
                  "cases": rows}, indent=2))
