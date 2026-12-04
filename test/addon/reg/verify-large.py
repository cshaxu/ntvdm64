"""Check bounded-page output and no-op copying above the old 16 MiB limit."""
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
count = struct.unpack_from('<H', data, 16)[0]
for index in range(count, count + 256):
    block = bytearray(65536)
    struct.pack_into('<4sIIHHI', block, 0, b'RGDB', len(block), len(block) - 32, 0, index, 32)
    data.extend(block)
struct.pack_into('<H', data, 16, count + 256)
if struct.unpack_from('<I', data, 18)[0] & 4:
    struct.pack_into('<I', data, 12, 0)
    checksum = sum(struct.unpack_from('<8I', data)) & 0xffffffff
    struct.pack_into('<I', data, 12, (-checksum) & 0xffffffff)
assert len(data) > 16 * 1024 * 1024
source = out / 'large.dat'
source.write_bytes(data)
page = subprocess.run([exe, 'list', str(source), '0', '2'], capture_output=True)
assert page.returncode == 0, page.stderr
lines = page.stdout.decode('ascii').splitlines()
assert len(lines) == 4 and lines[-1] == 'NEXT\t2'
batch = out / 'empty.tsv'
batch.write_text('HIVE\t' + hashlib.sha256(data).hexdigest() + '\n', encoding='ascii')
candidate = out / 'copy.dat'
result = subprocess.run([exe, 'batch', str(source), str(candidate), str(batch)], capture_output=True)
assert result.returncode == 0, result.stderr
assert hashlib.sha256(candidate.read_bytes()).digest() == hashlib.sha256(data).digest()
print('PASS', len(data), 'byte CREG, bounded two-row page and exact no-op copy')
