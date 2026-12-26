from pathlib import Path
import re,subprocess
d=Path('pass13').resolve()
d.mkdir(exist_ok=True)
root=Path('../../src/mvdm-host').resolve()
h=root/'softpc.new/host/src'
for f in ['nt_mem','nt_emm','nt_umb']:
 b=(h/(f+'.c')).read_text()
 b=b.replace('#ifdef CPU_40_STYLE','#if 1').replace('#ifndef MONITOR','#if 1').replace('#ifndef\tMONITOR','#if 1').replace('#ifdef MONITOR','#if 0').replace('#ifdef\tMONITOR','#if 0')
 if f=='nt_mem':
  b=b.replace('IHPE','ULONG_PTR').replace('IU32    prevAllocLastPage','ULONG_PTR prevAllocLastPage')
  b=b.replace('ULONG   Address;', 'ULONG_PTR Address;').replace('ULONG   OriginalAddress;', 'ULONG_PTR OriginalAddress;').replace('ULONG   HostAddress,Size;', 'ULONG_PTR HostAddress; ULONG Size;')
  b=b.replace('((ULONG) (ULONG_PTR) headerPtr->address) - (ULONG) intelMem','(ULONG)(headerPtr->address - intelMem)').replace('OriginalAddress - (ULONG)intelMem;', '(ULONG)(OriginalAddress - (ULONG_PTR)intelMem);').replace('(ULONG)intelMem','(ULONG_PTR)intelMem')
 (d/(f+'.c')).write_text(b)
flags=Path('pass6/mon.rsp').read_text().splitlines()[0].replace('/I. ','/I'+str(Path('pass6').resolve())+' ')
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
(d/'virtual.c').write_text((root/'softpc.new/base/bios/virtual.c').read_text().replace('#ifdef CPU_40_STYLE','#if 1'))
(d/'stubs.c').write_text((xp/'softpc.new/host/src/stubs.c').read_text().replace('void _assert(', 'static void legacy_assert('))
for src in ['xms.c','xmsblock.c']:
 b=(xp/'xms.486'/src).read_text().replace('ASSERT(', 'assert(')
 if src=='xmsblock.c':
  a=b.index('VOID xmsMoveBlock (VOID)')
  e=b.index('    setAX(1);',a)
  b=b[:a]+b[a:e].replace('pExtMoveInfo,pSrc,pDst;', 'pExtMoveInfo,SoftpcBase;').replace('cbTransfer,SoftpcBase, DstSegOff;', 'cbTransfer,pSrc,pDst;').replace('(ULONG)pExtMoveInfo = (ULONG)pExtMoveInfo -4;', 'pExtMoveInfo -= 4;').replace('(DWORD)pSrc =','pSrc =').replace('(DWORD)pDst =','pDst =').replace('(ULONG) GetVDMAddr (0,0)','(PBYTE) GetVDMAddr (0,0)')+b[e:]
 (d/src).write_text('#include <assert.h>\n'+b)
flags+=' /DSAS_VDD=SAS_IO'

(d/'globals.c').write_text('unsigned char *GDP;\nint verbose;\n')
(d/'group.rsp').write_text(flags+' /I'+str(h)+'\nglobals.c nt_mem.c nt_emm.c nt_umb.c virtual.c stubs.c xms.c xmsblock.c\n')
with (d/'group.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT)
