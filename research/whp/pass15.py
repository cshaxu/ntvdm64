from pathlib import Path
import subprocess,re
d=Path('pass15').resolve()
d.mkdir(exist_ok=True)
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
h=Path('../../src/mvdm-host/softpc.new/host/src').resolve()
flags=Path('pass8/group.rsp').read_text().splitlines()[0].replace('/DX86GFX','').replace('/FIport.h','/FI'+str(Path('pass8/port.h').resolve()))
files=[]
for name in ['nt_graph','nt_det','nt_event','nt_fulsc','config']:
 b=(h/(name+'.c')).read_text()
 b=re.sub(r'#ifdef[ \t]+MONITOR\b','#if 0',b)
 b=re.sub(r'#ifndef[ \t]+MONITOR\b','#if 1',b)
 if name=='nt_graph':
  b=b.replace('    if (paint_screen == nt_paint_funcs->v7vga_hi_graph)\n        width = get_bytes_per_line();','#ifdef V7VGA\n    if (paint_screen == nt_paint_funcs->v7vga_hi_graph)\n        width = get_bytes_per_line();\n#endif')
 if name=='nt_event': b='#undef CONSOLE_READ_NOWAIT\n'+b
 (d/(name+'.c')).write_text(b)
 files.append(name+'.c')
xt=(xp/'softpc.new/base/support/xt.c').read_text()
(d/'delay.c').write_text('#include <windows.h>\ntypedef WORD word;\n'+next(l for l in xt.splitlines() if l.startswith('word cpu_int_delay;'))+'\n')
files.append('delay.c')
(d/'group.rsp').write_text(flags+' /I'+str(h)+'\n'+' '.join(files)+'\n')
with (d/'group.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT)
