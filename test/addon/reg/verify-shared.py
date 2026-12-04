"""Independent small SHCC with shared strings and no free nodes."""
import argparse
import hashlib
import pathlib
import struct
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--reg', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
reg = str(pathlib.Path(args.reg).resolve())


def run(*args, good=True):
    p = subprocess.run([reg, *map(str, args)], capture_output=True)
    assert (p.returncode == 0) == good, (args, p.stdout, p.stderr)
    return p.stdout.decode('ascii')


def listing(path):
    lines = run('list', path, 0, 10).splitlines()
    assert lines[-1] == 'NEXT\tEND'
    return [s.split('\t') for s in lines[1:-1]]


nodes = [(0, 2, 0, 0), (4, 0, 0, 0), (3, 0, 4, 6),
         (0, 0, 5, 6), (5, 1, 1, 2), (6, 1, 1, 5), (1, 2, 6, 8)]
heap = b'\x09\0a\x0b\0b\x0d\0common'
header = struct.pack('<8sIIIIIHH', b'SHCC3.10', 32, 32, len(nodes),
                     32 + 8 * len(nodes), len(heap), 1, 0)
source = out / 'source.dat'
source.write_bytes(header + b''.join(struct.pack('<4H', *node) for node in nodes) + heap)
before = source.read_bytes()
first = listing(source)
assert [(bytes.fromhex(r[3]), bytes.fromhex(r[5])) for r in first] == [(b'a', b'common'), (b'b', b'common')]


def update(src, dst, row, value):
    changes = dst.with_suffix('.tsv')
    changes.write_text('HIVE\t' + hashlib.sha256(src.read_bytes()).hexdigest() +
                       '\nSET\t' + row[1] + '\t' + row[2] + '\t' + row[2] + '\t' + row[5] +
                       '\t' + value.hex() + '\n', encoding='ascii')
    run('batch', src, dst, changes)


split = out / 'split.dat'
update(source, split, first[0], b'changed')
changed = listing(split)
assert [bytes.fromhex(r[5]) for r in changed] == [b'changed', b'common']
assert struct.unpack_from('<I', split.read_bytes(), 16)[0] == 8  # node table grew
merged = out / 'merged.dat'
update(split, merged, changed[1], b'changed')
assert [bytes.fromhex(r[5]) for r in listing(merged)] == [b'changed', b'changed']
data = merged.read_bytes()
assert struct.unpack_from('<H', data, 30)[0] == 6  # unreferenced string became free
cleared = out / 'cleared.dat'
update(merged, cleared, listing(merged)[0], b'')
assert [(bytes.fromhex(r[3]), bytes.fromhex(r[5])) for r in listing(cleared)] == [(b'b', b'changed')]
assert source.read_bytes() == before
root_fixture = out / 'root.dat'
root_bytes = bytearray(before)
struct.pack_into('<H', root_bytes, 32 + 6, 6)
struct.pack_into('<H', root_bytes, 32 + 6 * 8 + 2, 3)
root_fixture.write_bytes(root_bytes)
root_rows = listing(root_fixture)
assert root_rows[0][1] == '0' and root_rows[0][3] == ''
root_edited = out / 'root-edited.dat'
update(root_fixture, root_edited, root_rows[0], b'root only')
assert [bytes.fromhex(r[5]) for r in listing(root_edited)] == [b'root only', b'common', b'common']
large = out / 'large.dat'
large_nodes = list(nodes)
large_nodes[6] = (1, 2, 60000, 8)
large_heap = b'\x09\0a\x0b\0b\x0d\0' + b'a' * 60000
large.write_bytes(struct.pack('<8sIIIIIHH', b'SHCC3.10', 32, 32, len(nodes),
                              32 + 8 * len(nodes), len(large_heap), 1, 0) +
                  b''.join(struct.pack('<4H', *node) for node in large_nodes) + large_heap)
large_rows = listing(large)
large_script = out / 'large.tsv'
large_script.write_text('HIVE\t' + hashlib.sha256(large.read_bytes()).hexdigest() + '\n' +
                        ''.join('SET\t' + row[1] + '\t' + row[2] + '\t' + row[2] + '\t' +
                                row[5] + '\t' + value.hex() + '\n'
                                for row, value in zip(large_rows, [b'x' * 4000, b'y' * 4000])),
                        encoding='ascii')
compact = out / 'compact.dat'
run('batch', large, compact, large_script)
assert [bytes.fromhex(r[5]) for r in listing(compact)] == [b'x' * 4000, b'y' * 4000]
assert compact.stat().st_size < 9000
broken = out / 'bad-owner.dat'
bad = bytearray(before)
bad[32 + len(nodes) * 8] ^= 2
broken.write_bytes(bad)
run('list', broken, 0, 1, good=False)
print('PASS SHCC shared values, node-table growth, string reuse, free chain and owner validation')
