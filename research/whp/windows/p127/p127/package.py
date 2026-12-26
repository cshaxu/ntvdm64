from pathlib import Path
import hashlib,struct,shutil,json
base=Path('build/p127')
bin=base/'pkg/system32'
bin.mkdir(parents=True,exist_ok=True)
addon=base/'addon'
addon.mkdir(exist_ok=True)
for f in Path('O:/WINNT/system32').iterdir():
 if f.is_file() and not f.is_symlink() and f.suffix.lower() not in ['.reg','.pif','.log','.nt']:shutil.copyfile(f,bin/f.name)
for f in Path('assets/release').iterdir():
 if not f.is_file():continue
 if f.suffix.lower() in ['.com','.exe','.dll']:shutil.copyfile(f,bin/f.name)
 if f.suffix.lower() in ['.386','.sys','.dll','.exe']:shutil.copyfile(f,addon/f.name)
for f in ['ntvdm.exe','run16.exe','NTVDMD.DLL','W9XFAT.DLL','W9XLFN.DLL','W9XTIMER.DLL']:
 src=Path('build/p124')/f
 shutil.copyfile(src,bin/f)
 if f.startswith('W9X'):shutil.copyfile(src,addon/f)
for f in ['autoexec.nt','config.nt']:
 (bin/f).write_bytes((Path('O:/winnt/system32')/f).read_bytes().replace(b'O:\\winnt\\system32',b'%SystemRoot%\\system32'))
rows=[]
for n in 'run16.exe ntsrv.exe ntcon.exe ntvdm.exe ntvwm.exe ntmon.exe WOW32.DLL VDMREDIR.DLL nthook32.dll nthook64.dll VCDEX.DLL NTVDMD.DLL VJOY.DLL'.split():
 b=(bin/n).read_bytes()
 rows.append(dict(Name=n,RelativePath='system32\\'+n,Machine=struct.unpack_from('<H',b,struct.unpack_from('<I',b,60)[0]+4)[0],Sha256=hashlib.sha256(b).hexdigest().upper()))
print(rows[3])
(bin.parent/'product-system32-manifest.json').write_text(json.dumps(rows))
