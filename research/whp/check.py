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
            data = (here.parents[1] / 'scratch/p124' / name).read_bytes()
            assert hashlib.sha256(data).hexdigest() == artifact['sha256'], name
    print('Six NASM probes match the archived guest binaries')
    repo = here.parents[1]
    for relative in ('scratch/p124/ntvdm.exe', 'scratch/p124/run16.exe',
                     'scratch/p124/w9xtimer.dll', 'build/.ninja/addon-vdmfat-x64/VDMFAT.dll'):
        data = (repo / relative).read_bytes()
        offset = int.from_bytes(data[60:64], 'little')
        assert data[:2] == b'MZ' and data[offset:offset+6] == b'PE\0\0\x64\x86', relative
    print('Verified four AMD64 images')
print('Archive consistent. P124: 15 cases + 8 apps. P127-P132: 44 attempts, final 12/15.')
print('Historical timeouts:', ', '.join(sorted(failures)))

now = here / 'windows/p133'
diagnosis = read(now / 'diagnosis.json')
assert diagnosis['base98']['clock'][-1] == read(archive / 'failures/qu98.json')['events'][-1]
assert diagnosis['diagME']['mouse'] == diagnosis['quME']['mouse']
assert all(value['hex'] == diagnosis['diagME']['mouse'][name]
           for name, value in read(archive / 'failures/quME.json')['receipts'].items())
assert {'EIP=bff71367', 'EDX=00000000'} <= set(diagnosis['diagME']['fault']['registers'])
rows = table(now / 'matrix.tsv', 'run')
samples = [json.loads(line) for line in (now / 'attempts.jsonl').read_text().splitlines()]
runs = {item['name']: item for item in samples}
assert len(runs) == len(samples) and len(rows) == 15
by_os = {item['guest']: item for item in read(now / 'observed.json')}
assert by_os.keys() == guests.keys()
for os, sample in by_os.items():
    for leg in ('disk', 'qc', 'qa', 'qu', 'qf'):
        key = leg + os
        value, row, run = sample[leg], rows[key], runs[key]
        assert row['status'] == 'PASS' and row['os'] == os == run['os']
        assert row['scenario'] == run['case'] and row['observed'] == value['detail']
        assert float(row['total_sec']) == value['elapsedSec'] == run['sec']
        assert (run['whp'], run['ccpu'], run['exit']) == (1, 0, 0)
        if os != '95':
            arm, enter, tick = value['events']
            address = arm.split()[2]
            assert enter.startswith('clock enter ' + address + ' ecx 100000 ')
            assert tick == 'clock irq 50 at ' + address + ' ecx 100000'
        if leg in ('qa', 'qu'):
            log = value['faults']
            assert not log['changed'] and log['before'] == log['after']
    assert sample['qa']['lfn']['passed'] and 'exit 0' in sample['qa']['detail']
    assert [s['pressed'] for s in sample['qu']['states']] == [False, True, False]
    assert not sample['qc']['sound']['dips'] and sample['qc']['sound']['similarity'] >= .95
    assert all(case['normalExit'] for case in sample['qf']['rendered'])
    if os == '95':
        assert sample['disk']['resetCount'] == 16
    else:
        assert sample['disk']['resetCount'] == 0 and sample['disk']['apm']
print('P133 WHP: 15/15 archived checks consistent.')

latest = here / 'windows/p134'
shutdown = read(latest / 'shutdown.json')
for name, obs in shutdown.items():
    assert obs['apm'] and not obs['faults']['changed']
    if 'mouse' in obs:
        assert obs['normalExit']
        if name != 'immedME':
            assert obs['mouse'] == diagnosis['diagME']['mouse']
    else:
        assert obs['returned'] == 0
for name in ('bare98', 'p134qa98'):
    assert shutdown[name]['indicatorAtReceipt'] == 0
table134 = table(latest / 'matrix.tsv', 'run')
samples134 = [json.loads(line) for line in (latest / 'attempts.jsonl').read_text().splitlines()]
assert len(samples134) == 19 and len(table134) == 15
assert {s['name'] for s in samples134[4:]} == set(table134)
for guest in read(latest / 'observed.json'):
    for leg in ('disk', 'qc', 'qa', 'qu', 'qf'):
        key = 'p134' + leg + guest['guest']
        row = table134[key]
        assert row['observed'] == guest[leg]['detail'] and row['status'] == 'PASS'
        assert row['whp_activations'] == '1'
        if key in shutdown:
            assert guest[leg]['cpuSha256'] == shutdown[key]['traceSha256']
assert all((s['whp'], s['ccpu'], s['exit']) == (1, 0, 0) for s in samples134)
print('P134 WHP: four diagnostics and 15 matrix cases consistent.')
