"""Bounded WINPATH -> sibling INI integration; not a registry/GRP acceptance test."""
import argparse
import pathlib
import subprocess
import ctypes
from ctypes import wintypes
import msvcrt
p=argparse.ArgumentParser()
p.add_argument('--bin',required=True)
p.add_argument('--out',required=True)
p.add_argument('--version',choices=['30','31','32'],default='31')
a=p.parse_args()
repo=pathlib.Path(__file__).resolve().parents[3]
root=pathlib.Path(a.out).resolve()
assert root.is_relative_to(repo/'build') and not root.exists()
root.mkdir(parents=True)
original={
 'PROGMAN.INI':b'[Groups]\r\nGroup1=C:\\OLD\\marker.bin\r\n',
 'SYSTEM.INI':b'; keep C:\\OLD\\comment !%&\r\n[s]\n  file = "C:\\OLD\\program.exe"  ; keep C:\\OLD\\comment\nfile=C:\\OLDish\\unchanged\n;file=C:\\OLD\\disabled.exe\nend=no-newline',
 'marker.bin':b'not a group or executable',
}
for name,data in original.items():(root/name).write_bytes(data)
binpath=pathlib.Path(a.bin).resolve()
pif=binpath/'pif.exe'
created=subprocess.run([str(pif),'create',str(root/'TEST.PIF'),'--title','Test','--program',r'C:\OLD\TEST.EXE','--directory',r'C:\OLD','--arguments','','--config',r'C:\OLD\CONFIG.NT','--autoexec',r'C:\OLD\AUTOEXEC.NT'],capture_output=True)
assert created.returncode==0,(created.stdout,created.stderr)
original['TEST.PIF']=(root/'TEST.PIF').read_bytes()
grp=binpath/'grp.exe'
(root/'MAIN.GRP').write_bytes(pathlib.Path('O:/w31/MAIN.GRP').read_bytes())
r=subprocess.run([str(grp),'set',str(root/'MAIN.GRP'),'1','program',r'"C:\OLD\CONTROL.EXE" /x C:\OLDish'],capture_output=True)
assert r.returncode==0,(r.stdout,r.stderr)
original['MAIN.GRP']=(root/'MAIN.GRP').read_bytes()
tool=str(binpath/'winpath.exe')

def sparse_extend(file, size):
 ioctl=ctypes.WinDLL('kernel32',use_last_error=True).DeviceIoControl
 ioctl.argtypes=[wintypes.HANDLE,wintypes.DWORD,wintypes.LPVOID,wintypes.DWORD,
                 wintypes.LPVOID,wintypes.DWORD,ctypes.POINTER(wintypes.DWORD),wintypes.LPVOID]
 ioctl.restype=wintypes.BOOL
 with file.open('r+b') as stream:
  returned=wintypes.DWORD()
  if not ioctl(msvcrt.get_osfhandle(stream.fileno()),0x900C4,None,0,None,0,ctypes.byref(returned),None):
   raise OSError(ctypes.get_last_error(),'FSCTL_SET_SPARSE failed')
  stream.seek(size-1);stream.write(b'\0')
 assert file.stat().st_size==size

text=root/'oversized.bin';output=root/'replacement.bin';prefix=b'C:\\OLD\r\n'
text.write_bytes(prefix)
small=subprocess.run([tool,'replace-text',str(text),str(output),r'C:\OLD',r'C:\NEW'],capture_output=True)
assert small.returncode==0 and output.read_bytes()==b'C:\\NEW\r\n',(small.stdout,small.stderr)
output.unlink()
try:
 sparse_extend(text,(1<<32)+len(prefix))
 for existing in (False,True):
  if existing:output.write_bytes(b'preserve existing output')
  r=subprocess.run([tool,'replace-text',str(text),str(output),r'C:\OLD',r'C:\NEW'],capture_output=True)
  assert r.returncode==1,(r.stdout,r.stderr)
  assert text.stat().st_size==(1<<32)+len(prefix)
  with text.open('rb') as stream:assert stream.read(len(prefix))==prefix
  if existing:assert output.read_bytes()==b'preserve existing output'
  else:assert not output.exists()
finally:
 text.unlink(missing_ok=True);output.unlink(missing_ok=True)
def run(action):
 r=subprocess.run([tool,action,a.version,str(root),'--codepage','1252'],capture_output=True)
 assert not r.returncode,(r.stdout,r.stderr)
run('apply')
new=str(root).encode('ascii')
assert (root/'PROGMAN.INI').read_bytes()==original['PROGMAN.INI'].replace(b'C:\\OLD',new)
expected=original['SYSTEM.INI'].replace(b'"C:\\OLD\\program.exe"',b'"'+new+b'\\program.exe"').replace(b';file=C:\\OLD\\disabled.exe',b';file='+new+b'\\disabled.exe')
assert (root/'SYSTEM.INI').read_bytes()==expected
group_value=subprocess.run([str(grp),'get',str(root/'MAIN.GRP'),'1','program'],capture_output=True,check=True).stdout.decode('utf-8').strip()
assert group_value=='"'+str(root)+r'\CONTROL.EXE" /x C:\OLDish'
shown=subprocess.run([str(pif),'show',str(root/'TEST.PIF')],capture_output=True,check=True).stdout.decode('utf-8')
assert 'PROGRAM='+str(root)+r'\TEST.EXE' in shown and 'CONFIG='+str(root)+r'\CONFIG.NT' in shown
journal=root/'.WINPATH'/'JOURNAL'
journal_bytes=journal.read_bytes()
live={name:(root/name).read_bytes() for name in original}
try:
 sparse_extend(journal,(1<<32)+len(journal_bytes))
 rejected=subprocess.run([tool,'undo',a.version,str(root)],capture_output=True)
 assert rejected.returncode==1,(rejected.stdout,rejected.stderr)
 assert journal.stat().st_size==(1<<32)+len(journal_bytes)
 with journal.open('rb') as stream:assert stream.read(len(journal_bytes))==journal_bytes
 for name,data in live.items():assert (root/name).read_bytes()==data
finally:
 if journal.exists():journal.write_bytes(journal_bytes)
run('undo')
for name,data in original.items():assert (root/name).read_bytes()==data
assert not (root/'.WINPATH').exists()
print('PASS WINPATH '+a.version+' generic INI enumeration/set, duplicate occurrences, comments, boundaries, mixed endings and exact undo')
print('PASS sparse oversized text/journal rejection, existing-output and input preservation')
