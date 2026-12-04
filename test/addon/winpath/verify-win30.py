"""Migrate an installed Win3.0 copy and verify exact rollback."""
import argparse
import hashlib
import pathlib
import shutil
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('--bin', required=True)
parser.add_argument('--source', required=True)
parser.add_argument('--out', required=True)
args = parser.parse_args()
repo = pathlib.Path(__file__).resolve().parents[3]
out = pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo / 'build') and not out.exists()
shutil.copytree(pathlib.Path(args.source), out)
exe = pathlib.Path(args.bin).resolve() / 'winpath.exe'


def snapshot():
    return {p.relative_to(out): hashlib.sha256(p.read_bytes()).digest()
            for p in out.rglob('*') if p.is_file()}


before = snapshot()
run = subprocess.run([str(exe), 'apply', '30', str(out), '--codepage', '1252'], capture_output=True)
assert run.returncode == 0, (run.stdout, run.stderr)
assert (out / '.WINPATH' / 'JOURNAL').is_file()
assert str(out).encode('ascii') in (out / 'PROGMAN.INI').read_bytes()
run = subprocess.run([str(exe), 'undo', '30', str(out)], capture_output=True)
assert run.returncode == 0, (run.stdout, run.stderr)
assert snapshot() == before
assert not (out / '.WINPATH').exists()
print('PASS copied Windows 3.0 installation apply and exact undo')
