"""Exercise a disposable installed Windows 3.x drive with the real DOS loader."""
from boot import fixture, sha, stage, tests
from pathlib import Path
import os, re, shutil, struct, sys, tempfile

version, mode, source = sys.argv[1:]
assert version in ('30','31') and mode in ('S','3','R')
cpu = os.environ['PROBE_ENGINE']
src = Path(source)
files = fixture((tests/'dos-family.mjs').read_text().split('export const familyMedia')[0])
assert len(files)==3 and all(sha(src/n)==digest for n,digest in files.items())
assert not any(p.is_symlink() or p.is_junction() for p in [src,*src.rglob('*')])
ctx = stage()
with tempfile.TemporaryDirectory(prefix='',dir=ctx['home']) as temp:
    drive = Path(temp)
    shutil.copytree(src,drive,dirs_exist_ok=True)
    windows = drive/'WINDOWS'
    witness = bytearray(Path('w30.exe' if version=='30' else 'witness.exe').read_bytes())
    for var in ('BOOT','READY'):
        name = 'W31'+var+'.BIN'
        (windows/name).unlink(missing_ok=True)
        i = witness.index(('@W31_'+var+'_PATH@').encode())
        witness[i:i+128] = ('C:\\WINDOWS\\'+name).encode().ljust(128,b'\0')
    (windows/'WITNESS.EXE').write_bytes(witness)
    ini = windows/'WIN.INI'
    data,count = re.subn(rb'(?im)^run=[^\r\n]*',b'run=WITNESS.EXE',ini.read_bytes())
    assert count==1
    ini.write_bytes(data)
    (drive/'END.COM').write_bytes(bytes.fromhex('b40dcd21b80753bb0100b90300cd15cd19'))
    for marker in ['START.OK','EXIT.OK']:
        (drive/marker).unlink(missing_ok=True)
    bat = ['@echo off','set TEMP=C:\\TEMP','path C:\\;C:\\WINDOWS',
           'ver >C:\\START.OK','cd \\windows','win /'+mode,'if errorlevel 1 goto stop','echo RETURNED>C:\\EXIT.OK',
           ':stop','C:\\END.COM','']
    (drive/'AUTOEXEC.BAT').write_bytes('\r\n'.join(bat).encode())
    try:
        rc = ctx['invoke']('VDMBOOT.COM',str(drive))
    finally:
        print('start',(drive/'START.OK').read_bytes() if (drive/'START.OK').exists() else None,'boot', (windows/'W31BOOT.BIN').exists(),'ready', (windows/'W31READY.BIN').exists(),
              'returned', (drive/'EXIT.OK').exists(), flush=True)
    assert not rc and 'engine '+cpu[:4] in (ctx['home']/'cpu.log').read_text()
    tag,flags,hwnd = struct.unpack('<4sIH',(windows/'W31READY.BIN').read_bytes())
    print(version,mode,hex(flags),hwnd)
    assert tag==b'W31C' and hwnd and (windows/'W31BOOT.BIN').exists()
    assert flags & 0x31 == {'R':0,'S':0x11,'3':0x21}[mode] and (drive/'EXIT.OK').read_bytes().strip()==b'RETURNED'
    print('PASS',cpu,version,mode)
