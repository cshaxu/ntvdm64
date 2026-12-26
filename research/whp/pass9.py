from pathlib import Path
import subprocess
d=Path('pass9').resolve()
d.mkdir(exist_ok=True)
p=Path('pass4/dpmi32/dpmi386.c')
b=p.read_text()
b=b[:b.rindex('BOOL',0,b.index('\nDpmiSetDebugRegisters('))]
(d/'dpmi386.c').write_text(b)
flags=Path('pass4/dpmi32/group.rsp').read_text().splitlines()[0]
(d/'dpmi.rsp').write_text('/I'+str(Path('pass4/dpmi32').resolve())+' '+flags+'\ndpmi386.c\n')
p=Path('../../src/compat/worker/monitor.c').resolve()
b=p.read_text().replace('"../xp-abi/', '"compat/xp-abi/')
b=b[:b.index('NTSTATUS __cdecl NtVdmControl')]+b[b.index('BOOL compat_worker_monitor_bind_tib'):b.index('BOOLEAN MonitorInitializePrinterInfo')]
b+='\nVDM_TIB VdmTib;\nvolatile LONG *whp_vdm_state=(volatile LONG *)&compat_worker_monitor_ntvdm_state;\n'
(d/'bind.c').write_text(b)
flags=Path('outer/281_monitor.rsp').read_text().split('/Fo')[0]
(d/'bind.rsp').write_text(flags+' /c bind.c\n')
for group in ['dpmi','bind']:
 with (d/(group+'.log')).open('w') as log:
  subprocess.run(['cl','@'+group+'.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)

(d/'map.c').write_text('extern unsigned char *whp_physical(unsigned long);\n'+(d/'dpmi386.c').read_text().replace('return ReturnPointer;', 'return whp_physical((ULONG)(ULONG_PTR)ReturnPointer);'))
(d/'map.rsp').write_text((d/'dpmi.rsp').read_text().replace('dpmi386.c','/Fodpmi386.obj map.c'))
