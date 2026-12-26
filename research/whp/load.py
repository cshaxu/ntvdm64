from pathlib import Path
import subprocess
p=Path('pass3/dos/dem')
s=(p/'group.rsp').read_text().splitlines()
src=next(Path(f) for f in s if f.endswith('demmisc.c'))
b=src.read_text().replace('(PBYTE) GetVDMAddr(getDI(),0)','whp_physical((ULONG)getDI()<<4)').replace('pbLoadAddr = (PBYTE)((ULONG)pbLoadAddr + BytesRead);','pbLoadAddr += BytesRead;').replace('hfile == (HANDLE)0xffffffff','hfile == INVALID_HANDLE_VALUE')
(p/'load.c').write_text('extern unsigned char *whp_physical(unsigned long);\n'+b)
(p/'load.rsp').write_text(s[0]+' /I"'+str(src.parent)+'"\nload.c')
subprocess.run(['cl','@load.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(r'pass3\dos\dem\demmisc.obj',r'pass3\dos\dem\load.obj'))
subprocess.run(['link','@linktest/debug.rsp'],check=True)
