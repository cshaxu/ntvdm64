"""Rebuild the x64 P124 dual CPU experiment in a dedicated Windows checkout."""
from pathlib import Path
import os
import shutil
import subprocess
import sys

here = Path(__file__).resolve().parent
repo = here.parents[1]
os.chdir(repo)
scratch = repo / 'scratch'
graph = repo / 'build/.ninja/p34'
target = scratch / 'p124'


def run(*args, cwd=repo, output=None):
    print(*args, flush=True)
    if output is None:
        subprocess.run(args, cwd=cwd, check=True)
    else:
        with output.open('wb') as stream:
            subprocess.run(args, cwd=cwd, check=True, stdout=stream, stderr=subprocess.STDOUT)


def copy_scripts(directory, dest):
    dest.mkdir(exist_ok=True, parents=True)
    for src in directory.iterdir():
        if directory.name == 'p124' and src.suffix == '.inc':
            continue
        if src.suffix in ('.asm', '.inc', '.py', '.cmd', '.cmake', '.mjs'):
            shutil.copyfile(src, dest / src.name)


def configure():
    # Reuse the original P34 projections without the initial CPU removal trials.
    for directory, name in [('cpu40-p3p4/p34', 'p34'),
                            ('cpu40-dual', 'p89'),
                            ('windows/p90', 'p90'), ('windows/p124', 'p124')]:
        copy_scripts(here / directory, scratch / name)
    (scratch / 'whp').mkdir(exist_ok=True)
    cache = graph / 'CMakeCache.txt'
    old = 'CMAKE_HOME_DIRECTORY:INTERNAL=' + (scratch / 'c40').as_posix()
    fresh = ['--fresh'] if cache.exists() and old in cache.read_text().splitlines() else []
    run('cmake', *fresh, '-G', 'Ninja', '-S', 'tools/build/worker', '-B', graph, '-DCMAKE_BUILD_TYPE=Release',
        '-DNTVDM_USE_CCACHE=OFF', '-DSPC486=ON', '-DWHP_WORKER_ONLY=ON',
        '-DCMAKE_C_COMPILER=cl', '-DCMAKE_C_COMPILER_FORCED=TRUE', '-DCMAKE_SIZEOF_VOID_P=8')
    from monitor_abi import vdm_header
    (scratch / 'whp/vdm.h').write_text(vdm_header())
    run(sys.executable, 'scratch/p124/make.py')
    run('cmake', '-P', 'tools/build/worker/dual.cmake')
    run(sys.executable, 'scratch/p34/project.py')
    run('ninja', '-C', graph, '-t', 'commands', 'ntvdm.exe', output=scratch / 'p34/commands.log')
    run('ninja', '-C', graph, '-j6', 'ntvdm.exe',
        output=scratch / 'p34/build.log')


def worker():
    lines = (scratch / 'p34/commands.log').read_text().splitlines()
    args = next(s for s in lines if 'link.exe"' in s).split('link.exe"')[1].split(' &&')[0]
    # Only the optional control experiments re-link a diagnostic CPU object.
    args = args.replace('/out:ntvdm.exe ', f'/out:{target}/ntvdm.exe /implib:{target}/worker.lib {target}/cpu.obj ')
    (target / 'link.rsp').write_text(args.replace('ntvdm.exe.map', f'{target}/worker.map'))
    shutil.copyfile(graph / 'ntvdm.exe', target / 'ntvdm.exe')
    shutil.copyfile(graph / 'ntvdm.lib', target / 'worker.lib')
    shutil.copyfile(graph / 'ntvdm.exe.map', target / 'worker.map')
    run('cmake', '-DTEST_MACHINE=ON', '-P', 'tools/build/worker/dual.cmake')
    run(sys.executable, 'test_planes.py', cwd=target)
    run(sys.executable, here / 'audit_dual.py')
    run('cl.exe', '/nologo', '/MT', '/O2', repo / 'src/ntvdm-exe/debugger/context.c',
        repo / 'test/ntvdm-exe/debugger/context_test.c', '/Fecontext_test.exe', cwd=target)
    run(target / 'context_test.exe', cwd=target)


def companions():
    # Build only the launcher steps of P89. P124 supplied the worker above.
    launcher = (scratch / 'p89/dual.cmd').read_text().split('python scratch/p89/make.py')[0]
    (scratch / 'p89/launcher.cmd').write_text(launcher)
    run('cmd.exe', '/d', '/c', r'scratch\p89\launcher.cmd')
    shutil.copyfile(scratch / 'p89/run16.exe', target / 'run16.exe')
    run('cmd.exe', '/d', '/c', r'scratch\p90\vdd2.cmd')
    shutil.copyfile(scratch / 'p90/w9xtimer.dll', target / 'w9xtimer.dll')


    fat = repo / 'build/.ninja/addon-vdmfat-x64'
    run('cmake', '-G', 'Ninja', '-S', 'tools/build/addon/vdmfat', '-B', fat,
        '-DCMAKE_BUILD_TYPE=Release', '-DNTVDM_USE_CCACHE=OFF', '-DWHP_WORKER_ONLY=ON')
    run('cmake', '--build', fat, '--target', 'vdmfat', 'vdmfat-contract')
    (scratch / 'p181').mkdir(exist_ok=True)
    run('nasm', '-f', 'bin', 'vdmboot.asm', '-o', scratch / 'p181/VDMBOOT.COM', cwd=repo / 'src/addon/vdmboot')
    run('node', here / 'p181/fat.mjs')


def probes():
    witness = repo / 'src/addon/test/win16/ntvdm64-386/win31_startup_contract.asm'
    for src, name, flags in (
        (here / 'dp.asm', 'dp.com', []),
        (here / 'windows/p97/early.asm', 'early.exe', []),
        (witness, 'witness.exe', []),
        (witness, 'w30.exe', ['-DW31_EXPECTED_VERSION=0x0300']),
        (here / 'windows/p124/vga.asm', 'vga.com', []),
        (here / 'windows/p124/neg.asm', 'neg.com', []),
    ):
        run('nasm', '-f', 'bin', *flags, src.name, '-o', target / name, cwd=src.parent)


if __name__ == '__main__':
    if ' ' in str(repo) or not shutil.which('cl.exe'):
        sys.exit('Use a path without spaces and an x64 MSVC developer prompt')
    if not (repo / 'test.ini').exists():
        # Only bootstrap a dedicated research checkout. Never replace an operator policy.
        config = (here / 'test.ini.in').read_text().replace('@PARENT@', repo.parent.as_posix())
        with (repo / 'test.ini').open('x', encoding='utf-8', newline='\n') as stream:
            stream.write(config)
    (scratch / 'current').mkdir(exist_ok=True)
    if len(sys.argv) == 1:
        if graph.exists() or any((scratch / s).exists() for s in ('p34', 'p124', 'whp', 'p89', 'p90', 'c40')):
            sys.exit('Choose a fresh dedicated checkout for the WHP experiment')
        configure()
        worker()
        companions()
        probes()
    else:
        for step in sys.argv[1:]:
            {'configure': configure, 'worker': worker, 'companions': companions, 'probes': probes}[step]()
