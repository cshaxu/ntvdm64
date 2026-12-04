"""Exercise offline registry pagination and all-or-nothing batch writes."""
import argparse
import collections
import hashlib
import pathlib
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--reg', required=True)
parser.add_argument('--win31', required=True)
parser.add_argument('--win95', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
out.mkdir(parents=True)
exe = str(pathlib.Path(args.reg).resolve())


def run(*argv, good=True):
    p = subprocess.run([exe, *map(str, argv)], capture_output=True)
    assert (p.returncode == 0) == good, (argv, p.returncode, p.stdout, p.stderr)
    return p.stdout.decode('ascii')


def pages(path, limit):
    cursor, result, identity, seen = 0, [], None, set()
    while True:
        lines = run('list', path, cursor, limit).splitlines()
        head = lines.pop(0).split('\t')
        assert len(head) == 3 and head[0] == 'HIVE'
        assert head[1] == hashlib.sha256(path.read_bytes()).hexdigest()
        assert identity in (None, tuple(head[1:]))
        identity = tuple(head[1:])
        tail = lines.pop().split('\t')
        assert len(lines) <= limit
        for line in lines:
            fields = line.split('\t')
            assert len(fields) == 6 and fields[0] == 'ROW'
            ident, typ = int(fields[1]), int(fields[2])
            key, name, data = map(bytes.fromhex, fields[3:])
            assert ident not in seen
            seen.add(ident)
            result.append((ident, typ, key, name, data))
        assert tail[0] == 'NEXT'
        if tail[1] == 'END':
            break
        new = int(tail[1]); assert new == cursor + len(lines) and new > cursor
        cursor = new
    return identity, result


def script(path, identity, changes):
    path.write_text('HIVE\t' + identity[0] + '\n' + ''.join(
        'SET\t%d\t%d\t%d\t%s\t%s\n' % (row[0], row[1], row[1], row[4].hex(), new.hex())
        for row, new in changes), encoding='ascii')


for label, source in [('shcc', pathlib.Path(args.win31)),
                      ('system', pathlib.Path(args.win95) / 'SYSTEM.DAT'),
                      ('user', pathlib.Path(args.win95) / 'USER.DAT')]:
    identity, rows = pages(source, 256)
    identity2, slow = pages(source, 17)
    assert (identity, rows) == (identity2, slow)
    assert rows and all(row[2] for row in rows)
    before = source.read_bytes()
    updates = []
    if label == 'shcc':
        groups = collections.defaultdict(list)
        for row in rows:
            groups[row[4]].append(row)
        shared = next(group for group in groups.values() if len(group) >= 2)
        updates.append((shared[0], b'Q:\\long path\\program.exe %1'))
        assert shared[1][4] == shared[0][4]
        updates.append((next(row for row in rows if row[0] not in (shared[0][0], shared[1][0])),
                        b'Other independent value'))
    else:
        updates.append((next(row for row in rows if row[1] == 1), b'Q:\\longer root\\test.exe'))
        updates.append((next(row for row in rows if row[1] != 1), b'\x00\x01\xfe\xffbinary'))
    changes = out / (label + '.tsv')
    candidate = out / (label + '.dat')
    script(changes, identity, updates)
    run('batch', source, candidate, changes)
    _, after = pages(candidate, 29)
    expected = collections.Counter((r[2], r[3], r[1], r[4]) for r in rows)
    actual = collections.Counter((r[2], r[3], r[1], r[4]) for r in after)
    for row, new in updates:
        old_item = (row[2], row[3], row[1], row[4])
        expected[old_item] -= 1
        if not expected[old_item]:
            del expected[old_item]
        expected[row[2], row[3], row[1], new] += 1
    assert actual == expected
    assert source.read_bytes() == before
    # Existing output and stale/duplicate identities must leave no candidate.
    candidate_before = candidate.read_bytes()
    run('batch', source, candidate, changes, good=False)
    assert candidate.read_bytes() == candidate_before
    bad = out / (label + '-bad.tsv')
    script(bad, ('0' * 64, identity[1]), updates)
    run('batch', source, out / (label + '-bad.dat'), bad, good=False)
    assert not (out / (label + '-bad.dat')).exists()
    script(bad, identity, [updates[0], updates[0]])
    run('batch', source, out / (label + '-duplicate.dat'), bad, good=False)
    assert not (out / (label + '-duplicate.dat')).exists()
    wrong = list(updates[0][0])
    wrong[4] += b'!'
    script(bad, identity, [(wrong, updates[0][1])])
    run('batch', source, out / (label + '-old-mismatch.dat'), bad, good=False)
    assert not (out / (label + '-old-mismatch.dat')).exists()
    run('list', source, len(rows) + 1, 10, good=False)
    run('list', source, 0, 0, good=False)
    script(bad, identity, [])
    noop = out / (label + '-noop.dat')
    run('batch', source, noop, bad)
    assert noop.read_bytes() == before
    selected = rows[0]
    newtype = 3 if selected[1] != 3 else 4
    bad.write_text('HIVE\t' + identity[0] + '\nSET\t%d\t%d\t%d\t%s\t%s\n' %
                   (selected[0], selected[1], newtype, selected[4].hex(), b'typed'.hex()),
                   encoding='ascii')
    typed = out / (label + '-typed.dat')
    if label == 'shcc':
        run('batch', source, typed, bad, good=False)
        assert not typed.exists()
    else:
        run('batch', source, typed, bad)
        _, typed_rows = pages(typed, 256)
        assert (newtype, selected[2], selected[3], b'typed') in {
            (row[1], row[2], row[3], row[4]) for row in typed_rows}
    print('PASS', label, len(rows), 'values; pagination, batch and rejection cases')
