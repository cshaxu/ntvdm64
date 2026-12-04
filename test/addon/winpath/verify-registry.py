"""Test WINPATH's use of REG pagination/batches on isolated SHCC copies."""
import argparse
import hashlib
import pathlib
import shutil
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--bin', required=True)
parser.add_argument('--regdat', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
binary = pathlib.Path(args.bin).resolve()
reg, winpath = binary / 'reg.exe', binary / 'winpath.exe'


def call(*args):
    p = subprocess.run([str(args[0]), *map(str, args[1:])], capture_output=True)
    assert p.returncode == 0, (args, p.stdout, p.stderr)
    return p.stdout.decode('ascii')


def rows(file, codepage=1252):
    text = call(reg, 'list', file, 0, 256, '--codepage', codepage).splitlines()
    assert text[-1] == 'NEXT\tEND'
    return [line.split('\t') for line in text[1:-1]]


for version in ('30', '31', '32'):
    root = out / ('w' + version)
    root.mkdir()
    (root / 'marker.bin').write_bytes(b'marker')
    (root / 'PROGMAN.INI').write_bytes(b'[Groups]\r\nGroup1=C:\\OLD\\marker.bin\r\n')
    (root / 'SYSTEM.INI').write_bytes(b'[boot]\r\nshell=C:\\OLD\\TEST.EXE\r\n')
    source = root / 'source.dat'
    shutil.copyfile(args.regdat, source)
    original_rows = rows(source)
    selected = original_rows[0]
    before_value = bytes.fromhex(selected[5])
    test_value = b'C:\\OLD\\PROGRAM.EXE /x'
    script = root / 'changes.txt'
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    script.write_text('HIVE\t' + digest + '\nSET\t' + selected[1] + '\t' +
                      selected[2] + '\t' + selected[2] + '\t' + before_value.hex() + '\t' + test_value.hex() + '\n',
                      encoding='ascii')
    hive = root / 'REG.DAT'
    call(reg, 'batch', source, hive, script)
    source.unlink()
    script.unlink()
    original = {p.name: p.read_bytes() for p in root.iterdir()}
    call(winpath, 'apply', version, root, '--codepage', '1252')
    after = rows(hive)
    key = selected[3:5]
    values = [bytes.fromhex(row[5]) for row in after if row[3:5] == key]
    assert values == [str(root).encode('ascii') + b'\\PROGRAM.EXE /x'], values
    if version == '30':
        mismatch = subprocess.run([str(winpath), 'undo', '31', str(root)], capture_output=True)
        assert mismatch.returncode != 0 and (root / '.WINPATH' / 'JOURNAL').is_file()
    call(winpath, 'undo', version, root)
    assert {p.name: p.read_bytes() for p in root.iterdir()} == original
    print('PASS WINPATH', version, 'SHCC batch migration and exact undo')

# CP932 bytes 0x8141 and 0x8161 have ASCII A/a as their trailing bytes but
# represent different characters. A bytewise case-insensitive compare must
# not turn the second path into a match for the first.
root = out / 'cp932'
root.mkdir()
original_root = b'C:\\' + bytes.fromhex('8141')
other_root = b'C:\\' + bytes.fromhex('8161')
marker = bytes.fromhex('815c').decode('cp932') + '.bin'
(root / marker).write_bytes(b'marker')
(root / 'PROGMAN.INI').write_bytes(b'[Groups]\r\nGroup1=' + original_root + b'\\' +
                                    marker.encode('cp932') + b'\r\n')
source = root / 'source.dat'
shutil.copyfile(args.regdat, source)
initial = rows(source, 932)
selected = initial[:2]
values = [original_root + b'\\RUN.EXE', other_root + b'\\KEEP.EXE']
batch = root / 'changes.txt'
batch.write_text('HIVE\t' + hashlib.sha256(source.read_bytes()).hexdigest() + '\n' +
                 ''.join('SET\t' + row[1] + '\t' + row[2] + '\t' + row[2] + '\t' + row[5] +
                         '\t' + value.hex() + '\n' for row, value in zip(selected, values)),
                 encoding='ascii')
hive = root / 'REG.DAT'
call(reg, 'batch', source, hive, batch, '--codepage', 932)
source.unlink(); batch.unlink()
original = {p.name: p.read_bytes() for p in root.iterdir()}
call(winpath, 'apply', '31', root, '--codepage', '932')
updated = rows(hive, 932)
actual = {tuple(row[3:5]): bytes.fromhex(row[5]) for row in updated}
assert actual[tuple(selected[0][3:5])] == str(root).encode('ascii') + b'\\RUN.EXE'
assert actual[tuple(selected[1][3:5])] == values[1]
call(winpath, 'undo', '31', root)
assert {p.name: p.read_bytes() for p in root.iterdir()} == original
print('PASS WINPATH CP932 matching, DBCS backslash and exact undo')

root = out / 'cp936'
root.mkdir()
original_root = b'C:\\' + bytes.fromhex('d6d0cec4')
(root / 'marker.bin').write_bytes(b'marker')
(root / 'PROGMAN.INI').write_bytes(b'[Groups]\r\nGroup1=' + original_root + b'\\marker.bin\r\n')
discovery = subprocess.run([str(winpath), 'discover', '32', str(root), '--codepage', '936'],
                           capture_output=True)
assert discovery.returncode == 0 and discovery.stdout.strip() == b'OLD_ROOT=' + original_root
source = root / 'source.dat'
shutil.copyfile(args.regdat, source)
selected = rows(source, 936)[0]
value = original_root + b'\\RUN.EXE'
batch = root / 'changes.txt'
batch.write_text('HIVE\t' + hashlib.sha256(source.read_bytes()).hexdigest() +
                 '\nSET\t' + selected[1] + '\t' + selected[2] + '\t' +
                 selected[2] + '\t' + selected[5] + '\t' + value.hex() + '\n',
                 encoding='ascii')
hive = root / 'REG.DAT'
call(reg, 'batch', source, hive, batch, '--codepage', 936)
source.unlink(); batch.unlink()
original = {p.name: p.read_bytes() for p in root.iterdir()}
call(winpath, 'apply', '32', root, '--codepage', '936')
updated = rows(hive, 936)
actual = {tuple(row[3:5]): bytes.fromhex(row[5]) for row in updated}
assert actual[tuple(selected[3:5])] == str(root).encode('ascii') + b'\\RUN.EXE'
call(winpath, 'undo', '32', root)
assert {p.name: p.read_bytes() for p in root.iterdir()} == original
print('PASS WINPATH 32 CP936 path and exact undo on a derived SHCC sample')
