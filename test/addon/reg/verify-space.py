"""A full-size CREG block can reuse its existing trailing free entry."""
import argparse
import hashlib
import pathlib
import struct
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--reg', required=True)
parser.add_argument('--system', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
exe = str(pathlib.Path(args.reg).resolve())
data = bytearray(pathlib.Path(args.system).read_bytes())
u16 = lambda offset: struct.unpack_from('<H', data, offset)[0]
u32 = lambda offset: struct.unpack_from('<I', data, offset)[0]
block = u32(8)
oldsize = u32(block + 4)
end = block + oldsize
entry = block + 32
last = None
while entry < end and u32(entry):
    last = entry
    entry += u32(entry)
assert entry == end and u16(last + 4) == 0xffff and oldsize < 65536
growth = 65536 - oldsize
struct.pack_into('<I', data, last, u32(last) + growth)
data[end:end] = b'\0' * growth
struct.pack_into('<I', data, block + 4, 65536)
struct.pack_into('<I', data, block + 8, u32(block + 8) + growth)
if u32(block + 12) & 4:
    struct.pack_into('<I', data, block + 28, 0)
    total = sum(struct.unpack_from('<%dI' % (65536 // 4), data, block)) & 0xffffffff
    struct.pack_into('<I', data, block + 28, -total & 0xffffffff)
source = out / 'full-block.dat'
source.write_bytes(data)
p = subprocess.run([exe, 'list', str(source), '0', '1'], capture_output=True)
assert p.returncode == 0, p.stderr
row = p.stdout.decode('ascii').splitlines()[1].split('\t')
replacement = b'new-value-' + b'x' * 1024
script = out / 'edit.tsv'
script.write_text('HIVE\t' + hashlib.sha256(data).hexdigest() +
                  '\nSET\t' + row[1] + '\t' + row[2] + '\t' + row[2] +
                  '\t' + row[5] + '\t' + replacement.hex() + '\n', encoding='ascii')
candidate = out / 'new.dat'
p = subprocess.run([exe, 'batch', str(source), str(candidate), str(script)], capture_output=True)
assert p.returncode == 0, p.stderr
result = candidate.read_bytes()
assert len(result) == len(data)
assert struct.unpack_from('<I', result, block + 4)[0] == 65536
p = subprocess.run([exe, 'list', str(candidate), '0', '1'], capture_output=True)
assert p.returncode == 0, p.stderr
assert bytes.fromhex(p.stdout.decode('ascii').splitlines()[1].split('\t')[5]) == replacement
script.write_text('HIVE\t' + hashlib.sha256(data).hexdigest() +
                  '\nSET\t' + row[1] + '\t' + row[2] + '\t' + row[2] +
                  '\t' + row[5] + '\t\n', encoding='ascii')
smaller = out / 'smaller.dat'
p = subprocess.run([exe, 'batch', str(source), str(smaller), str(script)], capture_output=True)
assert p.returncode == 0, p.stderr
new = smaller.read_bytes()
at = block + 32
free = None
while at < block + 65536:
    length = struct.unpack_from('<I', new, at)[0]
    if not length:
        break
    if struct.unpack_from('<H', new, at + 4)[0] == 0xffff:
        free = (at, length)
    at += length
assert free and free[0] + free[1] == block + 65536
assert struct.unpack_from('<I', new, block + 8)[0] == free[1]
print('PASS CREG full-size block reuses and extends its trailing free entry')
