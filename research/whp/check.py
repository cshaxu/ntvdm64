"""Check the archived WHP observations independently of local builds and installations."""
import csv
import hashlib
import json
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
archive = here / 'windows/p127'


def table(path, key):
    with path.open(encoding='utf-8', newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    index = {row[key]: row for row in rows}
    assert len(index) == len(rows), path
    return index


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


if not __debug__:
    sys.exit('Run with Python assertions enabled')
old = table(here / 'windows/p124/evidence.tsv', 'probe')
assert len(old) == 23 and sum(k.startswith('app-') for k in old) == 8
assert [k for k in old if old[k]['engine'] != 'whp'] == ['result-ccpu']
rows = table(archive / 'matrix.tsv', 'run')
runs = [json.loads(line) for line in (archive / 'results.jsonl').read_text().splitlines()]
attempts = {item['name']: item for item in runs}
assert len(runs) == len(rows) == 44 and attempts.keys() == rows.keys()
failures = {'qa98', 'qu98', 'quME'}
guests = {item['guest']: item for item in read(archive / 'observed.json')}
assert guests.keys() == {'95', '98', 'ME'}
for os, guest in guests.items():
    for leg in ('disk', 'qc', 'qa', 'qu', 'qf'):
        key = leg + os
        run, outcome = attempts[key], rows[key]
        assert run['os'] == os == outcome['os'] and run['case'] == outcome['scenario']
        assert run['whp'] == 1 and run['ccpu'] == 0 and outcome['whp_activations'] == '1'
        if key in failures:
            receipt = read(archive / 'failures' / (key + '.json'))
            assert receipt['run'] == key and 'result=timeout' in receipt['observer']
            assert outcome['status'] == 'FAIL' and run['exit'] != 0 and leg not in guest
        else:
            assert outcome['status'] == 'PASS' and run['exit'] == 0 and leg in guest
samples = read(archive / 'split.json')
assert [s['run'] for s in samples] == ['rootME'] * 3 + ['splitME'] * 2
for row in samples:
    failed = row['run'] == 'rootME'
    assert row['boundary'] == 192 and row['firstMismatch'] == (192 if failed else None)
    assert (row['guestSha256'] != row['vddSha256']) == failed
artifacts = table(here / 'clean-build.tsv', 'file')
assert len(artifacts) == 12
if '--probes' in sys.argv:
    for name, artifact in artifacts.items():
        if artifact['machine'] == 'guest16':
            data = (here.parents[1] / 'build/p124' / name).read_bytes()
            assert hashlib.sha256(data).hexdigest() == artifact['sha256'], name
    print('Six NASM probes match the archived guest binaries')
print('Archive consistent. P124: 15 cases + 8 apps. P127-P132: 44 attempts, final 12/15.')
print('Recorded timeouts:', ', '.join(sorted(failures)))
