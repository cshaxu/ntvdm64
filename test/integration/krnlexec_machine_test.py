"""Execute the assembled driver's actual instructions under Unicorn.

DOS file/interrupt services are mocked. This supplements, not replaces, a
real NTDOS session. No guest input is modified on disk.
"""
import argparse
import hashlib
import json
import re
import struct
from functools import partial
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE, UC_HOOK_INTR
from unicorn.x86_const import *


def symbols(source_path, listing_path):
    source = source_path.read_text().splitlines()
    listing = listing_path.read_text().splitlines()
    addresses = {}
    for line in listing:
        m = re.match(r'\s*(\d+)\s+([0-9A-F]{8})\s', line)
        if m:
            addresses.setdefault(int(m[1]), int(m[2], 16))
    result = {}
    for line, text in enumerate(source, 1):
        m = re.match(r'([A-Za-z_]\w*)(?::|\s+(?:d[bwdq]|times)\s)', text)
        if m:
            following = [n for n in addresses if n >= line]
            if following:
                result[m[1]] = addresses[min(following)]
    return result


class Machine:
    def __init__(self, data=b'', duplicate=False, corrupt=False, *, driver, ntdos, symbol_map):
        self.u = Uc(UC_ARCH_X86, UC_MODE_16)
        self.u.mem_map(0, 0x200000)
        self.sy = symbol_map
        self.u.mem_write(0x20000, driver)
        self.u.mem_write(0x90000, b'\xcf')
        self.u.mem_write(0x2ff00, b'\xf4')
        self.data, self.pos, self.opened = data, 0, False
        self.execs = []
        self.reject_exec = False
        self.break_exec = False
        self.short_read = False
        self.break_state = 1
        self.psp = 0x6000
        self.discard_exec_stack = False
        self.put('old21', struct.pack('<HH', 0x100, 0x7000))
        self.put('dosdata', struct.pack('<H', 0x7000))
        self.put('flagoff', struct.pack('<H', 0x13cc))
        self.put('path', struct.pack('<HH', 0, 0x3000))
        self.u.mem_write(0x30000, b'C:\\WINDOWS\\SYSTEM\\renamed.exe\0')
        self.vector(0x21, 0x7000, 0x100)
        self.vector(0x23, 0x9000, 0)
        self.vector(0x2f, 0x9000, 0)
        self.u.mem_write(0x70100, bytes.fromhex('eb03e800002eff2e2000'))
        self.u.mem_write(0x70020, struct.pack('<HH', 0x100, 0x8000))
        raw = bytearray(ntdos)
        if corrupt:
            raw[0x32ac] ^= 1
        self.u.mem_write(0x80000, bytes(raw))
        if duplicate:
            self.u.mem_write(0x8e000, bytes(raw[0x32ac:0x32ac+64]))
        self.u.hook_add(UC_HOOK_CODE, self.code)
        self.u.hook_add(UC_HOOK_INTR, self.interrupt)

    def put(self, name, value):
        self.u.mem_write(0x20000+self.sy[name], value)

    def value(self, name, count=1):
        return int.from_bytes(self.u.mem_read(0x20000+self.sy[name], count), 'little')

    def vector(self, number, segment, offset):
        self.u.mem_write(number*4, struct.pack('<HH', offset, segment))

    def push(self, value):
        sp = (self.u.reg_read(UC_X86_REG_SP)-2) & 0xffff
        self.u.reg_write(UC_X86_REG_SP, sp)
        self.u.mem_write(self.u.reg_read(UC_X86_REG_SS)*16+sp, struct.pack('<H', value & 0xffff))

    def interrupt(self, u, number, _):
        ax = u.reg_read(UC_X86_REG_AX)
        if number == 0x2f:
            if ax == 0x1203:
                u.reg_write(UC_X86_REG_DS, 0x7000)
                return
            if ax == 0x4300:
                u.reg_write(UC_X86_REG_AX, 0)
                return
        self.push(u.reg_read(UC_X86_REG_EFLAGS))
        self.push(u.reg_read(UC_X86_REG_CS))
        self.push(u.reg_read(UC_X86_REG_IP))
        off, seg = struct.unpack('<HH', u.mem_read(number*4, 4))
        u.reg_write(UC_X86_REG_EFLAGS, u.reg_read(UC_X86_REG_EFLAGS) & ~0x300)
        u.reg_write(UC_X86_REG_CS, seg)
        u.reg_write(UC_X86_REG_IP, off)

    def code(self, u, address, size, _):
        if address == 0x2ff00:
            u.emu_stop()
            return
        if address != 0x70100:
            return
        ax = u.reg_read(UC_X86_REG_AX)
        ah = ax >> 8
        error = False
        if ax == 0x3300:
            u.reg_write(UC_X86_REG_DX, self.break_state)
        elif ax == 0x3301:
            self.break_state = u.reg_read(UC_X86_REG_DX) & 255
        elif ah == 0x35:
            off, seg = struct.unpack('<HH', u.mem_read((ax & 255)*4, 4))
            u.reg_write(UC_X86_REG_BX, off)
            u.reg_write(UC_X86_REG_ES, seg)
        elif ah == 0x25:
            self.vector(ax & 255, u.reg_read(UC_X86_REG_DS), u.reg_read(UC_X86_REG_DX))
        elif ah == 0x51:
            u.reg_write(UC_X86_REG_BX, self.psp)
        elif ah == 0x3d:
            assert not self.opened
            self.opened = True
            self.pos = 0
            u.reg_write(UC_X86_REG_AX, 5)
        elif ah == 0x42:
            off = u.reg_read(UC_X86_REG_CX)*65536+u.reg_read(UC_X86_REG_DX)
            self.pos = (len(self.data) if ax & 255 == 2 else 0)+off
            u.reg_write(UC_X86_REG_AX, self.pos & 65535)
            u.reg_write(UC_X86_REG_DX, self.pos >> 16)
        elif ah == 0x3f:
            count = u.reg_read(UC_X86_REG_CX)
            if self.short_read:
                count = max(0, count-1)
            block = self.data[self.pos:self.pos+count]
            if block:
                u.mem_write(u.reg_read(UC_X86_REG_DS)*16+u.reg_read(UC_X86_REG_DX), block)
            self.pos += len(block)
            u.reg_write(UC_X86_REG_AX, len(block))
        elif ah == 0x3e:
            assert self.opened
            self.opened = False
        elif ax == 0x4b00:
            flag = u.mem_read(0x713cc, 1)[0]
            self.execs.append(flag)
            loc = u.reg_read(UC_X86_REG_SS)*16+u.reg_read(UC_X86_REG_SP)
            destination = struct.unpack('<HH', u.mem_read(loc, 4))
            assert destination == (0xff00, 0x2000), 'EXEC replaced original PDB_Exit/INT22 target'
            if self.break_exec:
                # Simulate DOS dispatch invoking INT23 before consuming flag.
                self.push(u.reg_read(UC_X86_REG_EFLAGS))
                self.push(0x9000)
                self.push(0)
                off, seg = struct.unpack('<HH', u.mem_read(0x23*4, 4))
                u.reg_write(UC_X86_REG_CS, seg)
                u.reg_write(UC_X86_REG_IP, off)
                return
            # NTDOS consumes the classification before file/environment errors.
            u.mem_write(0x713cc, b'\0')
            if not self.reject_exec:
                u.mem_write(self.psp*16+0x0e, bytes(u.mem_read(0x23*4, 4)))
            if self.discard_exec_stack:
                # VMM teardown can return through INT22 without retaining the
                # extra stack data a wrapping INT21 hook would have required.
                u.mem_write(loc, b'\0'*16)
                u.reg_write(UC_X86_REG_SS, 0x5000)
                u.reg_write(UC_X86_REG_SP, 0x800)
                u.reg_write(UC_X86_REG_CS, destination[1])
                u.reg_write(UC_X86_REG_IP, destination[0])
                return
            error = self.reject_exec
            u.reg_write(UC_X86_REG_AX, 2 if error else 0)
        else:
            raise AssertionError(f'unexpected DOS call {ax:04x}')
        # Update the flags in the IRET frame, just as DOS does.
        loc = u.reg_read(UC_X86_REG_SS)*16+u.reg_read(UC_X86_REG_SP)+4
        flags = int.from_bytes(u.mem_read(loc, 2), 'little')
        u.mem_write(loc, struct.pack('<H', (flags & ~1) | int(error)))
        u.reg_write(UC_X86_REG_CS, 0x9000)
        u.reg_write(UC_X86_REG_IP, 0)

    def run(self, label, far=False, interrupt=False, ax=0x4b00):
        for reg, value in [(UC_X86_REG_CS,0x2000),(UC_X86_REG_DS,0x2000),
                           (UC_X86_REG_ES,0x3000),(UC_X86_REG_SS,0x4000),
                           (UC_X86_REG_SP,0xff00),(UC_X86_REG_EFLAGS,0x202)]:
            self.u.reg_write(reg,value)
        if interrupt:
            self.u.reg_write(UC_X86_REG_AX,ax)
            self.u.reg_write(UC_X86_REG_DS,0x3000)
            self.u.reg_write(UC_X86_REG_DX,0)
            self.push(0x202)
        if far or interrupt:
            self.push(0x2000)
        self.push(0xff00)
        self.u.reg_write(UC_X86_REG_IP,self.sy[label])
        self.u.emu_start(0x20000+self.sy[label],0,count=2000000)
        assert self.u.reg_read(UC_X86_REG_CS)==0x2000 and self.u.reg_read(UC_X86_REG_IP)==0xff00, 'instruction budget or wrong return'
        assert not self.opened, 'leaked file handle'
        assert self.break_state == 1, 'break policy not restored'


def fingerprint(path):
    return {'path': str(path.resolve()), 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--driver', type=Path, required=True)
    parser.add_argument('--listing', type=Path, required=True,
                        help='NASM listing from the same build as --driver')
    parser.add_argument('--source', type=Path, default=ROOT / 'src/addon/krnlexec-sys/krnlexec.asm')
    parser.add_argument('--ntdos', type=Path, required=True)
    parser.add_argument('--kernel', type=Path, action='append', required=True)
    parser.add_argument('--non-kernel', type=Path, action='append', required=True)
    args = parser.parse_args()
    if len(args.kernel) < 6 or len(args.non_kernel) < 3:
        parser.error('supply at least six kernel and three ordinary NE launch samples')
    if len({p.resolve() for p in args.kernel + args.non_kernel}) != len(args.kernel + args.non_kernel):
        parser.error('sample paths must be distinct')
    results=[]
    inputs=[]
    machine = partial(Machine, driver=args.driver.read_bytes(), ntdos=args.ntdos.read_bytes(),
                      symbol_map=symbols(args.source, args.listing))
    for path in args.kernel:
        data=bytearray(path.read_bytes())
        # Restore only the pointer in this in-memory test input.
        struct.pack_into('<I',data,60,1024)
        inputs.append((str(path),bytes(data)))
    for name,data in inputs:
        m=machine(data);m.run('inspect');assert m.value('matched')==1,name
        m=machine(data);m.run('exec_hook',interrupt=True)
        assert m.execs==[1] and m.u.mem_read(0x713cc,1)==b'\0'
        assert m.u.reg_read(UC_X86_REG_EFLAGS)&0x200
        m.run('exec_hook', interrupt=True, ax=0x3500)
        assert m.u.mem_read(0x23*4,4)==struct.pack('<HH',0,0x9000)
        assert m.u.mem_read(m.psp*16+0x0e,4)==struct.pack('<HH',0,0x9000)
        assert not m.value('armed')
        results.append({'input':name,'recognized':True,'execFlag':1})
    base=inputs[0][1]
    mutations={'truncated':base[:70]}
    for label,offset,value in [('module',0x461,ord('X')),('stub',0x200,0x90),
                               ('align',0x204,3),('exports',0x42c,0),
                               ('imports',0x41e,1),('hidden',0x3d,0)]:
        data=bytearray(base);data[offset]=value;mutations[label]=bytes(data)
    for name,data in mutations.items():
        m=machine(data);m.run('inspect');assert not m.value('matched'),name
        results.append({'negative':name,'rejected':True})
    for path in args.non_kernel:
        m=machine(path.read_bytes());m.run('inspect');assert not m.value('matched'),path
        results.append({'input':str(path),'recognized':False})
    for case in ['short-read','exec-rejected','ctrl-c']:
        m=machine(base)
        if case=='short-read':
            m.short_read=True;m.run('inspect');assert not m.value('matched')
        else:
            m.reject_exec=case=='exec-rejected';m.break_exec=case=='ctrl-c'
            m.run('exec_hook',interrupt=True)
            if m.reject_exec:assert m.u.reg_read(UC_X86_REG_EFLAGS)&1
            m.run('exec_hook', interrupt=True, ax=0x3500)
            assert m.u.mem_read(0x713cc,1)==b'\0' and not m.value('armed')
        results.append({'case':case,'pass':True})
    m=machine(base);m.discard_exec_stack=True
    m.run('exec_hook',interrupt=True)
    m.run('exec_hook',interrupt=True,ax=0x3500)
    assert not m.value('armed')
    assert m.u.mem_read(0x23*4,4)==struct.pack('<HH',0,0x9000)
    results.append({'case':'nonlocal-exec-return','pass':True})
    m=machine(base)
    m.u.mem_write(0x713cc,b'\1')
    m.run('exec_hook',interrupt=True)
    assert not m.value('armed')
    assert m.u.mem_read(0x23*4,4)==struct.pack('<HH',0,0x9000)
    results.append({'case':'preclassified-no-hook-ownership','pass':True})
    m=machine(base);m.run('exec_hook',interrupt=True)
    # A later owner is not removed, but our saved PSP hook is still retired.
    m.vector(0x23,0x9100,0x20)
    m.run('exec_hook',interrupt=True,ax=0x3500)
    assert m.u.mem_read(0x23*4,4)==struct.pack('<HH',0x20,0x9100)
    assert m.u.mem_read(m.psp*16+0x0e,4)==struct.pack('<HH',0,0x9000)
    results.append({'case':'preserve-new-vector-owner','pass':True})
    m=machine(base);m.run('exec_hook',interrupt=True)
    m.u.mem_write(m.psp*16+0x0e,struct.pack('<HH',0x30,0x9200))
    m.run('exec_hook',interrupt=True,ax=0x3500)
    assert m.u.mem_read(m.psp*16+0x0e,4)==struct.pack('<HH',0x30,0x9200)
    results.append({'case':'preserve-unrelated-psp-vector','pass':True})
    for case in ['unique','duplicate','corrupt']:
        m=machine(duplicate=case=='duplicate',corrupt=case=='corrupt')
        m.put('request',struct.pack('<HH',0x100,0x3000))
        m.u.mem_write(0x30100,b'\0'*32)
        m.run('interrupt',far=True)
        status=int.from_bytes(m.u.mem_read(0x30103,2),'little')
        assert status==(0x100 if case=='unique' else 0x810c),(case,hex(status))
        results.append({'locator':case,'status':hex(status)})
    provenance = {
        'driver': fingerprint(args.driver), 'source': fingerprint(args.source),
        'listing': fingerprint(args.listing), 'ntdos': fingerprint(args.ntdos),
        'kernels': [fingerprint(path) for path in args.kernel],
        'nonKernels': [fingerprint(path) for path in args.non_kernel],
    }
    print(json.dumps({'kind':'mock DOS services; actual assembled x86 instructions',
                      'inputs':provenance,'results':results},indent=2))


if __name__=='__main__':
    main()
