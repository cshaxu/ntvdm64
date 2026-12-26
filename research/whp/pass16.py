from pathlib import Path
import subprocess,re
d=Path('pass16').resolve()
d.mkdir(exist_ok=True)
root=Path('../../src/mvdm-host/softpc.new').resolve()
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/softpc.new')
flags=Path('pass15/group.rsp').read_text().splitlines()[0]
files=[]
for file in ['host/src/nt_mouse','host/src/nt_msscs','host/src/nt_reset','base/keymouse/mouse_io','base/keymouse/keyba','base/video/ega_vide','host/src/nt_timer','host/src/nt_graph']:
 p=root/(file+'.c')
 if p.stem=='nt_reset':
  b=(xp/(file+'.c')).read_text().replace('    WaitIcaLockFullyInitialized();','    /* User-mode WHP never borrows the ICA critical section from kernel mode. */')
 elif p.stem=='nt_timer': b=Path('pass14/nt_timer.c').read_text()
 elif p.stem=='nt_graph':
  b=Path('pass15/nt_graph.c').read_text().replace('   draw_v7ptr();','#ifdef V7VGA\n   draw_v7ptr();\n#endif')
  b=re.sub(r'DAC_data_bits == 8 \? DAC\[ind\]\.\w+ : ','',b)
 elif p.stem in ('keyba','nt_mouse','mouse_io','nt_msscs'):b=p.read_text()
 else:b=(xp/(file+'.c')).read_text()
 if p.stem in ['nt_mouse','keyba','mouse_io']:
  b=re.sub(r'#ifdef[ \t]+MONITOR\b','#if 0',b)
  b=re.sub(r'#ifndef[ \t]+MONITOR\b','#if 1',b)
 if p.stem=='nt_timer':
  b=b.replace('#ifdef MONITOR\n\nRewaitSuspend:', '#ifdef X86GFX\n\nRewaitSuspend:')
 if p.stem=='keyba':
  b=b.replace('#error "Unsupported SoftPC mirror configuration: CPU_30_STYLE"', 'cpu_interrupt(CPU_HW_RESET, 0);')
 if p.stem=='nt_msscs':
  b=b.replace('pDOSAddr = get_byte_addr(((NTIO_LOAD_SEGMENT<<4)+NTIO_LOAD_OFFSET));','extern BYTE *whp_physical(ULONG);\n     pDOSAddr = whp_physical(((NTIO_LOAD_SEGMENT<<4)+NTIO_LOAD_OFFSET));')
 if p.stem=='mouse_io':
  (d/'mouse_io.h').write_text((root/'base/inc/mouse_io.h').read_text())
  b=b.replace('defined(MONITOR)','0').replace('!defined(NTVDM) || defined(CPU_40_STYLE)','!defined(NTVDM) || defined(CPU_40_STYLE) || defined(MONITOR)')
  original=(xp/(file+'.c')).read_text()
  for line in (1824,1846):
   b=b.replace('#error DIVERGENCE MVDM-HOST-DIV-538: non-V7VGA branch is not selected; see mirror register.',original.splitlines()[line-1],1)
  start=original.index('IMPORT VOID (**get_outb_ptr())')
  b=re.sub('#error DIVERGENCE MVDM-HOST-DIV-513:.*',original[start:original.index('#endif',start)],b)
  b=b.replace('#error Excluded unsupported original CPU30 mouse callback','        setIP(offset);')
 if p.stem=='keyba':
  b+='\n'+Path('../../src/compat/worker/ccpu_host.c').read_text().split('void mvdm_keyboard_reset_pending_irq')[1].split('void retrieve_descr_fields')[0].join(['#include "compat/guest-memory/mvdm_cpu_access_interface.h"\nvoid mvdm_keyboard_reset_pending_irq',''])
 (d/p.name).write_text('#undef CONSOLE_READ_NOWAIT\n'+b)
 files.append(p.name)
(d/'group.rsp').write_text(flags+'\n'+' '.join(files)+'\n')
with (d/'group.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
