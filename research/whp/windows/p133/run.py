"""Rebuild separately, then run the original Windows 9x checks on one WHP worker."""
from pathlib import Path
import os
import shutil
import subprocess
import sys

archive = Path('research/whp/windows/p127')
base = Path('build/p127')
stage = Path('build/p132')
trace = Path('O:/tmp/WHP4C4')
legs = (
    'disk98:diagfat:98 diskME:diagfat:ME disk95:fat:95 '
    'qc95:start:95 qc98:start:98 qcME:start:ME '
    'qf95:combo:95 qf98:mpu:98 qfME:mpu:ME '
    'qa98:timed-api:98 quME:mouse:ME qu98:mouse:98 '
    'qa95:timed-api:95 qaME:timed-api:ME qu95:mouse:95'
).split()


def run(script, *args):
    subprocess.run([sys.executable, archive / script, *args], check=True)


def verify():
    args = ['--p133', '--p134'] if '--p134' in sys.argv else ['--p133']
    run('p127/report.py', *args)
    run('p132/gate.py', *args, '--final')


def matrix():
    if any(os.path.lexists(d) for d in (trace, base, stage, 'build/p130')):
        sys.exit('Use a clean research build and an unoccupied trace path.')
    if not Path('build/.ninja/fixtures-x64/console-startup-observer.exe').is_file():
        sys.exit('Run tools/build-fixtures.cmd x64 observation-tools first.')
    base.mkdir()
    stage.mkdir()
    os.environ['TEMP'] = os.environ['TMP'] = str(stage.resolve())
    for name in ('p127/mapperchoice.py', 'p130/fixed.py', 'p132/whp.mjs'):
        target = Path('build') / name
        target.parent.mkdir(exist_ok=True)
        shutil.copyfile(archive / name, target)
    run('p127/package.py')
    shutil.copyfile('assets/release/MOUSE.DRV', base / 'addon/MOUSE.DRV')
    for name in ('pkg', 'addon'):
        shutil.copytree(base / name, stage / name)
    trace.mkdir()
    owner = trace / 'owner.txt'
    owner.write_text(str(base.resolve()))
    try:
        run('p132/series.py', '--single-package', *legs)
    finally:
        if not trace.is_junction() and not trace.is_symlink() and list(trace.iterdir()) == [owner] and owner.read_text() == str(base.resolve()):
            owner.unlink()
            trace.rmdir()
    verify()


if __name__ == '__main__':
    if not __debug__ or sys.argv[1:] not in ([], ['--verify'], ['--verify', '--p134']):
        sys.exit('Use python run.py [--verify [--p134]] with assertions enabled.')
    if sys.argv[1:]:
        verify()
    else:
        matrix()
