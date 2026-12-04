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
parser.add_argument('--win30-fixture')
parser.add_argument('--win95-source',required=True)
parser.add_argument('--out',required=True)
args=parser.parse_args()
repo=pathlib.Path(__file__).resolve().parents[3]
out=pathlib.Path(args.out).resolve()
assert out.is_relative_to(repo/'build') and not out.exists(), 'Fresh build-owned output required'
addon=pathlib.Path(args.addon_root).resolve()
out.mkdir(parents=True)
for version in ('30','31','32','95'):
 package=out/('package'+version)/'tools'/'win-path'
 package.mkdir(parents=True)
 release=package.parents[1]/'assets'/'release';release.mkdir(parents=True)
 for name in ('APPLY.CMD','UNAPPLY.CMD'):
  shutil.copy2(repo/'tools'/'win-path'/name,package/name)
 for name in ('winpath.exe','ini.exe','pif.exe','grp.exe','lnk.exe','reg.exe'):
  shutil.copy2(addon/name,release/name)
 root=out/('w'+version)
 if version!='95':
  fixture=args.win30_fixture if version=='30' and args.win30_fixture else args.win31_fixture
  shutil.copytree(pathlib.Path(fixture),root)
 else:
  root.mkdir()
  for name in ('SYSTEM.DAT','USER.DAT'):
   shutil.copy2(pathlib.Path(args.win95_source)/name,root/name)
  (root/'SYSTEM.INI').write_bytes(b'[boot]\r\nshell=O:\\WINDOWS\\EXPLORER.EXE\r\n')
 def registry_rows(hive):
  cursor='0';rows=[]
  while True:
   p=subprocess.run([str(release/'reg.exe'),'list',str(hive),cursor,'128'],capture_output=True)
   assert p.returncode==0,(p.stdout,p.stderr)
   lines=p.stdout.decode('ascii').splitlines()
   rows.extend([line.split('\t') for line in lines[1:-1]])
   cursor=lines[-1].split('\t')[1]
   if cursor=='END':return rows
 if version=='95':
  system_rows=registry_rows(root/'SYSTEM.DAT')
  system_root=next(bytes.fromhex(row[5]).rstrip(b'\0') for row in system_rows
                   if bytes.fromhex(row[3]).lower()==b'software\\microsoft\\windows\\currentversion'
                   and bytes.fromhex(row[4]).lower()==b'systemroot')
  user_rows=registry_rows(root/'USER.DAT')
  user_value=next(row for row in user_rows if row[2]=='1' and
                  bytes.fromhex(row[5]).lower().startswith(system_root.lower()+b'\\'))
 before={p.relative_to(root):hashlib.sha256(p.read_bytes()).digest() for p in root.rglob('*') if p.is_file()}
 def run(name,*options):
  return subprocess.run(['cmd','/d','/c',str(package/name),version,str(root),*options],capture_output=True)
 assert subprocess.run(['cmd','/d','/c',str(package/'APPLY.CMD'),'98',str(root)],capture_output=True).returncode!=0
 assert run('APPLY.CMD','1252','extra').returncode!=0
 if version=='30':
  apply=subprocess.run(['cmd','/d','/c',str(package/'APPLY.CMD'),'30'],input=(str(root)+'\r\n').encode(),capture_output=True)
 else:apply=run('APPLY.CMD','1252')
 assert apply.returncode==0,(apply.stdout,apply.stderr)
 assert (root/'.WINPATH'/'JOURNAL').is_file()
 wrong='31' if version!='31' else '30'
 wrong_undo=subprocess.run(['cmd','/d','/c',str(package/'UNAPPLY.CMD'),wrong,str(root)],capture_output=True)
 assert wrong_undo.returncode!=0 and (root/'.WINPATH'/'JOURNAL').is_file()
 if version=='95':
  system_rows=registry_rows(root/'SYSTEM.DAT')
  migrated=next(bytes.fromhex(row[5]).rstrip(b'\0') for row in system_rows
                if bytes.fromhex(row[3]).lower()==b'software\\microsoft\\windows\\currentversion'
                and bytes.fromhex(row[4]).lower()==b'systemroot')
  assert migrated==str(root).encode('ascii')
  new_rows=registry_rows(root/'USER.DAT')
  matches=[row for row in new_rows if row[2:5]==user_value[2:5]]
  assert len(matches)==1
  expected=str(root).encode('ascii')+bytes.fromhex(user_value[5])[len(system_root):]
  assert bytes.fromhex(matches[0][5])==expected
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
