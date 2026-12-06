"""Check which registry value types WINPATH transforms."""
import argparse
import hashlib
import pathlib
import shutil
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

# The installation's registered guest root need not equal its host directory.
root_hive = out / 'SYSTEM.DAT'
shutil.copyfile(source, root_hive)
before = hashlib.sha256(root_hive.read_bytes()).hexdigest()
cursor = 0
expected = None
while True:
    page = run(reg, 'list', root_hive, cursor, 256).splitlines()
    for line in page[1:-1]:
        row = line.split('\t')
        if (bytes.fromhex(row[3]).lower() == b'software\\microsoft\\windows\\currentversion'
                and bytes.fromhex(row[4]).lower() == b'systemroot'):
            expected = bytes.fromhex(row[5]).rstrip(b'\0')
    following = page[-1].split('\t')[1]
    if following == 'END':
        break
    cursor = int(following)
assert expected is not None
discovery = subprocess.run([str(winpath), 'discover', '95', str(out)], capture_output=True)
assert discovery.returncode == 0 and discovery.stdout.strip() == b'OLD_ROOT=' + expected
assert hashlib.sha256(root_hive.read_bytes()).hexdigest() == before
missing = subprocess.run([str(winpath), 'discover', '95', str(out / 'absent')], capture_output=True)
assert missing.returncode != 0
print('PASS Win95 registered-root discovery is read-only and rejects a missing hive')
