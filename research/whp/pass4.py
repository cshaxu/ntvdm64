from pathlib import Path
import re,subprocess
root=Path('pass4/dpmi32').resolve()
root.mkdir(parents=True,exist_ok=True)
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/dpmi32')
s=(xp/'dpmi32.h').read_bytes()
start=s.index(b'#ifdef _X86_',s.index(b'#define GET_SHADOW_SELECTOR_LIMIT'))
end=s.index(b'#else',start)
(root/'dpmi32.h').write_bytes(s[:start]+b'#if 0\n'+s[s.index(b'\n',start)+1:])
(root/'precomp.h').write_bytes((xp/'precomp.h').read_bytes().replace(b'<dpmi32.h>',b'"dpmi32.h"'))
args=Path('pass3/dpmi32/group.rsp').read_text().splitlines()
flags=args[0]
files=[]
for f in map(Path,args[1:]):
 b=f.read_bytes()
 if f.name=='modesw.c':
  def atom(m):
   op='Or' if m[1]==b'or' else 'And'
   return b'Interlocked'+op.encode()+b'(whp_vdm_state, '+m[2]+b');'
  b,n=re.subn(rb'_asm\s*\{\s*mov\s+eax,\s*FIXED_NTVDMSTATE_LINEAR[^\n]*\s*lock (or|and) dword ptr \[eax\], dword ptr (~?[A-Z_]+)\s*\}',atom,b)
  assert n==6,n
 if f.name=='dpmimem.c':
  b=b.replace(b'SYSTEM_BASIC_INFORMATION gSystemBasicInfo;', b'SYSTEM_INFO gSystemBasicInfo;').replace(b'gSystemBasicInfo.AllocationGranularity',b'(ULONG_PTR)gSystemBasicInfo.dwAllocationGranularity').replace(b'gSystemBasicInfo.MaximumUserModeAddress',b'gSystemBasicInfo.lpMaximumApplicationAddress')
  b=re.sub(rb'Status = NtQuerySystemInformation\(SystemBasicInformation,.*?if \(NT_SUCCESS\(Status\)\) \{\s*gbUseIncrementalAlloc = TRUE;\s*\}',b'GetSystemInfo(&gSystemBasicInfo);\n        gbUseIncrementalAlloc = TRUE;',b,flags=re.S)
  b=re.sub(rb'Status = NtQueryVirtualMemory\(NtCurrentProcess\(\),.*?if \(!NT_SUCCESS\(Status\)\)', b'if (!VirtualQuery(pMem,&mbi,sizeof(mbi)))',b,flags=re.S)
  b=b.replace(b'SIZE_T ReturnLength;',b'SIZE_T reserveSize=ulSize;').replace(b'&ulSize,\n                                             MEM_RESERVE',b'&reserveSize,\n                                             MEM_RESERVE')
 if f.name=='data.c':
  b=b.replace(b'#ifndef i386',b'#if !defined(i386) && !defined(_M_X64)')
 (root/f.name).write_bytes(b)
 files.append(f.name)
(root/'group.rsp').write_text('\n'.join([flags]+files))
with (root/'cl.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
