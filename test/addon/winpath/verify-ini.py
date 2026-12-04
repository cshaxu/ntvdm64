"""Bounded WINPATH -> sibling INI integration; not a registry/GRP acceptance test."""
import argparse
import pathlib
import subprocess
p=argparse.ArgumentParser()
p.add_argument('--bin',required=True)
p.add_argument('--out',required=True)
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
def run(action):
 r=subprocess.run([tool,action,'31',str(root),'--codepage','1252'],capture_output=True)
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
run('undo')
for name,data in original.items():assert (root/name).read_bytes()==data
assert not (root/'.WINPATH').exists()
print('PASS WINPATH generic INI enumeration/set, duplicate occurrences, comments, boundaries, mixed endings and exact undo')
