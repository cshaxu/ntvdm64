from pathlib import Path
import subprocess
out=Path('linktest')
out.mkdir(exist_ok=True)
objs=list(Path('outer').glob('*.obj'))+[p for p in Path('xp64').rglob('*.obj') if not set(p.parts)&{'evid','dem','command','dpmi32','obj.vdm','monitor'}]+list(Path('pass3/dos').rglob('*.obj'))+[p for p in Path('pass4/dpmi32').glob('*.obj') if p.stem!='dpmimem']+list(Path('pass5').glob('*.obj'))+[Path('pass6/monitor.obj')]
objs=[o for o in objs if not o.stem.startswith(('461_','281_')) and o.stem not in ('yoda','dpmi386')]
objs.extend(Path('pass7').rglob('*.obj'))
objs.extend(Path('pass8').glob('*.obj'))
objs.extend(Path('pass9').glob('*.obj'))
objs=[p for p in objs if p.name!='dbg.obj']+list(Path('pass10').glob('*.obj'))
objs += [Path('pass6/whp_cpu.obj'),Path('linktest/whp_arena.obj')]
objs=[o for o in objs if not o.name.startswith('610_')]+[Path('pass11/binding.obj'),Path('pass6/regs.obj')]
objs=[p for p in objs if p.name!='main.obj' or not (Path('pass12')/'main.obj').exists() or p.parts[0]!='xp64']+list(Path('pass12').glob('*.obj'))
extras=list(Path('pass13').glob('*.obj'))+list(Path('pass14').glob('*.obj'))+list(Path('pass15').glob('*.obj'))
extras=list({o.stem:o for o in extras+list(Path('pass16').glob('*.obj'))+list(Path('pass17').glob('*.obj'))}.values())
objs=[o for o in objs if o.stem not in {'spcstubs','fprt'}|{a.stem for a in extras}]+extras
objs+=Path('resources.txt').read_text().splitlines()
rsp=out/'link.rsp'
libs='onecore.lib pathcch.lib winmm.lib shell32.lib comdlg32.lib ws2_32.lib version.lib comctl32.lib ole32.lib rpcrt4.lib kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib WinHvPlatform.lib'
rsp.write_text('/nologo /def:linktest/worker.def /subsystem:console /opt:ref /out:linktest/ntvdm.exe '+libs+'\n'+'\n'.join(map(str,objs)))
with (out/'link.log').open('w') as log:r=subprocess.run(['link','@'+str(rsp)],stdout=log,stderr=subprocess.STDOUT)
print(len(objs),r.returncode)
raise SystemExit(r.returncode)
