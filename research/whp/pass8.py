from pathlib import Path
import re,subprocess
d=Path('pass8').resolve()
d.mkdir(exist_ok=True)
flags=Path('pass7/softpc.new/host/src/group.rsp').read_text().splitlines()[0]
sources=[]
for rsp in Path('pass7').rglob('group.rsp'):
 for f in map(Path,rsp.read_text().splitlines()[1:]):
  if rsp.with_name(f.stem+'.obj').exists():continue
  if f.name not in ('nt_det.c','nt_error.c','nt_eoi.c','idetect.c','timer.c','nt_unix.c','nt_sound.c','copy_fnc.c','dbg.c','nt_event.c'):continue
  b=f.read_text()
  if f.name=='nt_unix.c':
   b=b.replace('extern  char    *_sys_errlist[];','').replace('extern  int     _sys_nerr;','').replace('long host_time(tloc)\nlong *tloc;','time_t host_time(time_t *tloc)')
  if f.name=='nt_error.c':
   b='#include "compat/include/wow_hard_error.h"\n'+b.replace('SetWindowLong(hDlg, DWL_USER, (LONG)pedgi)','SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)pedgi)').replace('GetWindowLong(hDlg,DWL_USER)','GetWindowLongPtr(hDlg,DWLP_USER)')
  if f.name=='copy_fnc.c':
   b=re.sub(r'\(unsigned int\)([lh]_addr)',r'(ULONG_PTR)\1',b)
  (d/f.name).write_text(b)
  sources.append(f.name)
(d/'port.h').write_text('''#include <vdm.h>
#include <vint.h>
#undef h_addr
#undef PlaySound
#define VDM_HIDE_WINDOW 1
#define CONSOLE_READ_NOWAIT 2
#define VDM_IDLEACTIVITY 0x00200000
#define VDM_PM_IRETBOPSEG 0x147
#define VDM_PM_IRETBOPOFF 6
#define VDM_PM_IRETBOPSIZE 8
#define VDM_RM_IRETBOPSIZE 4
#define VdmDelayInterrupt ((VDMSERVICECLASS)2)
typedef struct {ULONG Delay, DelayIrqLine; HANDLE hThread;} VDMDELAYINTSDATA;
''')
(d/'group.rsp').write_text(flags+' /FIport.h\n'+'\n'.join(sources))
with (d/'cl.log').open('w') as f:subprocess.run(['cl','@group.rsp'],cwd=d,stdout=f,stderr=subprocess.STDOUT)
