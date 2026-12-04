"""Exercise both real CMD package entrypoints against isolated copied inputs."""
import argparse
import hashlib
import pathlib
import shutil
import subprocess
import os

parser=argparse.ArgumentParser()
parser.add_argument('--addon-root',required=True)
parser.add_argument('--win31-fixture',required=True)
parser.add_argument('--win95-source',required=True)
parser.add_argument('--out',required=True)
args=parser.parse_args()
repo=pathlib.Path(__file__).resolve().parents[3]
out=pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo/'build') and not out.exists(), 'Fresh build-owned output required'
addon=pathlib.Path(args.addon_root).resolve()
out.mkdir(parents=True)
for version in ('31','95'):
 package=out/('package'+version)/'tools'/('win'+version+'-path')
 package.mkdir(parents=True)
 release=package.parents[1]/'assets'/'release';release.mkdir(parents=True)
 for name in ('APPLY.CMD','UNAPPLY.CMD'):
  shutil.copy2(repo/'tools'/('win'+version+'-path')/name,package/name)
 for name in ('winpath.exe','ini.exe','pif.exe','grp.exe','lnk.exe','reg.exe'):
  shutil.copy2(addon/name,release/name)
 root=out/('w'+version)
 if version=='31':
  shutil.copytree(pathlib.Path(args.win31_fixture),root)
 else:
  root.mkdir()
  for name in ('SYSTEM.DAT','USER.DAT'):
   shutil.copy2(pathlib.Path(args.win95_source)/name,root/name)
  (root/'SYSTEM.INI').write_bytes(b'[boot]\r\nshell=O:\\WINDOWS\\EXPLORER.EXE\r\n')
 before={p.relative_to(root):hashlib.sha256(p.read_bytes()).digest() for p in root.rglob('*') if p.is_file()}
 def run(name):
  return subprocess.run(['cmd','/d','/c',str(package/name),str(root)],capture_output=True)
 apply=run('APPLY.CMD');assert apply.returncode==0,(apply.stdout,apply.stderr)
 assert (root/'.WINPATH'/'JOURNAL').is_file()
 repeat=run('APPLY.CMD');assert repeat.returncode!=0
 changed=root/'SYSTEM.INI';installed=changed.read_bytes()
 changed.write_bytes(installed+b'\r\n; user edit\r\n')
 rejected=run('UNAPPLY.CMD');assert rejected.returncode!=0
 assert changed.read_bytes()==installed+b'\r\n; user edit\r\n' and (root/'.WINPATH'/'JOURNAL').is_file()
 changed.write_bytes(installed)
 undo=run('UNAPPLY.CMD');assert undo.returncode==0,(undo.stdout,undo.stderr)
 after={p.relative_to(root):hashlib.sha256(p.read_bytes()).digest() for p in root.rglob('*') if p.is_file()}
 assert before==after and not (root/'.WINPATH').exists()
 print('PASS Win'+version+' CMD apply, repeat rejection, changed-file refusal and exact undo')
