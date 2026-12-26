from pathlib import Path
import subprocess,sys,shutil
home=Path('O:/tmp/WHP4A9')
failed=False
for ver in sys.argv[1:]:
 assert ver in ['95','98','ME']
 root=home/('W'+ver+'C')
 assert not root.exists()
 p=subprocess.run([sys.executable,'w9.py',ver],stdout=-1,stderr=-2)
 failed |= p.returncode!=0
 print(p.stdout[-420:],flush=True)
 Path(ver+'.out').write_bytes(p.stdout)
 if (home/'cpu.log').exists():
  shutil.copyfile(home/'cpu.log',ver+'.trace')
  print(Path(ver+'.trace').read_text(errors='replace')[-230:],flush=True)
 assert not home.is_junction() and not home.is_symlink() and (home/'owner.txt').read_text()==str(Path.cwd())
 (home/'ntvdm64.ini').unlink(missing_ok=True)
 if root.is_dir():
  assert not root.is_junction() and not root.is_symlink() and not any(f.is_junction() or f.is_symlink() for f in root.rglob('*'))
  for f in root.rglob("*"):f.chmod(0o700)
  root.chmod(0o700)
  shutil.rmtree(root)


raise SystemExit(int(failed))
