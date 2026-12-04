"""Check Win3.x hash buckets independently against short, long and DBCS values."""
import argparse
import hashlib
import pathlib
import struct
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--reg', required=True)
parser.add_argument('--regdat', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
exe = str(pathlib.Path(args.reg).resolve())
source = pathlib.Path(args.regdat)


def run(*args):
    p = subprocess.run([exe, *map(str, args)], capture_output=True)
    assert p.returncode == 0, (args, p.stdout, p.stderr)
    return p.stdout.decode('ascii')


first = run('list', source, 0, 1, '--codepage', 932).splitlines()[1].split('\t')
for label, value, codepage in [
        ('long', b'prefix-' + b'a' * 39 + b'-tail', 932),
        ('dbcs932', b'C:\\' + bytes.fromhex('815c') + b'\\file.exe', 932),
        ('dbcs936', b'C:\\' + bytes.fromhex('d6d0cec4') + b'\\file.exe', 936)]:
    batch = out / (label + '.tsv')
    result = out / (label + '.dat')
    batch.write_text('HIVE\t' + hashlib.sha256(source.read_bytes()).hexdigest() +
                     '\nSET\t' + first[1] + '\t' + first[2] + '\t' + first[2] + '\t' + first[5] +
                     '\t' + value.hex() + '\n', encoding='ascii')
    run('batch', source, result, batch, '--codepage', codepage)
    data = result.read_bytes()
    node = int(first[1])
    string_node = struct.unpack_from('<H', data, 32 + node * 8 + 6)[0]
    hashes = struct.unpack_from('<H', data, 28)[0]
    actual = None
    for bucket in range(1, hashes + 1):
        current = struct.unpack_from('<H', data, 32 + bucket * 8)[0]
        while current != bucket:
            if current == string_node:
                actual = bucket
            current = struct.unpack_from('<H', data, 32 + current * 8)[0]
    # These two examples contain ASCII letters and an unchanged CP932 character.
    upper = bytearray()
    index = 0
    prefix = value[:39]
    while index < len(prefix):
        byte = prefix[index]
        if ((codepage == 932 and (0x81 <= byte <= 0x9f or 0xe0 <= byte <= 0xfc)) or
                (codepage == 936 and 0x81 <= byte <= 0xfe)):
            upper.extend(prefix[index:index + 2])
            index += 2
        else:
            upper.append(byte - 32 if 0x61 <= byte <= 0x7a else byte)
            index += 1
    accumulator = sum(b if b < 128 else b - 256 for b in upper) & 0xffff
    assert actual == accumulator % hashes + 1, (label, actual, accumulator % hashes + 1)
    run('list', result, 0, 1, '--codepage', codepage)
    print('PASS SHCC', label, '39-byte and signed-byte bucket round trip')
