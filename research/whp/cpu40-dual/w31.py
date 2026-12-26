from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0])
import re
src=Path('O:/W31')
mode=sys.argv[1];assert mode in ['S','3'];dst=home/('W31'+mode)
if not dst.exists():
 if any(f.is_symlink() or f.is_junction() for f in src.rglob('*')):raise RuntimeError('link')
 shutil.copytree(src,dst)
 for f in dst.rglob('*'):
  if f.is_file() and f.suffix.lower() in ['.ini','.nt','.cfg','.bat']:
   data=f.read_bytes()
   new=re.sub(rb'O:\\W31(?=\\|\s|;|$)',lambda _:str(dst).encode(),data,flags=re.I)
   if new!=data:f.write_bytes(new)
patch=dst/'PATCH'
(patch/'TEMP').mkdir(exist_ok=True)
for name in ['AUTOEXEC.NT','CONFIG.NT']:shutil.copyfile(patch/name,d/name)
b=bytearray(Path('witness.exe').read_bytes())
for var in ['BOOT','READY']:
 target=dst/('W31'+var+'.BIN')
 target.unlink(missing_ok=True)
 i=b.index(('@W31_'+var+'_PATH@').encode())
 b[i:i+128]=str(target).encode().ljust(128,b'\0')
(dst/'WITNESS.EXE').write_bytes(b)
ini=dst/'WIN.INI'
ini.write_bytes(re.sub(rb'(?im)^run=[^\r\n]*',lambda _:b'run='+str(dst/'WITNESS.EXE').encode(),ini.read_bytes()))
pif=patch/'WHP.PIF'
pif.unlink(missing_ok=True)
subprocess.run([patch/'PIF.EXE','create',pif,'--title','WHP31','--program',dst/'WIN.COM','--directory',dst,'--arguments','/'+mode,'--config',patch/'CONFIG.NT','--autoexec',patch/'AUTOEXEC.NT','--close-on-exit','--w386-max-xms','65535','--w386-flags','0x1003','--nt31-flags','1'],cwd=dst,check=True)
(home/'whp-screen.bin').unlink(missing_ok=True)
os.environ['PATH']=str(dst)+';'+str(dst/'SYSTEM')+';'+str(d)
p=subprocess.Popen([str(d/'run16.exe'),engine,id,'--wait',str(pif)],cwd=dst,creationflags=subprocess.CREATE_NEW_CONSOLE,startupinfo=s)
try:rc=p.wait(40)
except subprocess.TimeoutExpired:raise SystemExit('W31 still running; desktop not verified')
print('W31 exit',rc,'ready',target.read_bytes() if target.exists() else 'none')
raise SystemExit(rc)
