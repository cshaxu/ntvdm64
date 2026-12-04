"""Check which registry value types WINPATH transforms."""
import argparse
import hashlib
import pathlib
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--bin', required=True)
parser.add_argument('--system', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
binpath = pathlib.Path(args.bin).resolve()
reg, winpath = binpath / 'reg.exe', binpath / 'winpath.exe'
source = pathlib.Path(args.system)


def run(*args):
    p = subprocess.run([str(args[0]), *map(str, args[1:])], capture_output=True)
    assert p.returncode == 0, (args, p.stdout, p.stderr)
    return p.stdout.decode('ascii')


def first_rows(file):
    return [line.split('\t') for line in run(reg, 'list', file, 0, 3).splitlines()[1:-1]]


rows = first_rows(source)
values = [
    (7, b'O:\\OLD\\one\0O:\\OLD\\two\0\0'),
    (2, b'O:\\OLD\\three\0'),
    (3, b'O:\\OLD\\opaque\0'),
]
batch = out / 'create.tsv'
batch.write_text('HIVE\t' + hashlib.sha256(source.read_bytes()).hexdigest() + '\n' +
                 ''.join('SET\t' + row[1] + '\t' + row[2] + '\t' + str(kind) + '\t' +
                         row[5] + '\t' + value.hex() + '\n'
                         for row, (kind, value) in zip(rows, values)), encoding='ascii')
hive, migrated = out / 'fixture.dat', out / 'migrated.dat'
run(reg, 'batch', source, hive, batch)
run(winpath, 'replace-equal', hive, migrated, 'O:\\OLD', 'Q:\\NEW')
actual = first_rows(migrated)
assert [int(row[2]) for row in actual] == [7, 2, 3]
assert [bytes.fromhex(row[5]) for row in actual] == [
    b'Q:\\NEW\\one\0Q:\\NEW\\two\0\0',
    b'Q:\\NEW\\three\0',
    b'O:\\OLD\\opaque\0',
]
print('PASS WINPATH REG_MULTI_SZ and REG_EXPAND_SZ paths; binary data remains opaque')
