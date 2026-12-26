from pathlib import Path
import subprocess
d=Path('pass10').resolve()
d.mkdir(exist_ok=True)
for group in ['dbg','oemuni']:
 flags,f,*_=Path('pass7',group,'group.rsp').read_text().splitlines()
 p=Path(f)
 b=p.read_text()
 if group=='dbg':
  b=b.replace('pfnDbgInit)(ULONG,','pfnDbgInit)(ULONG_PTR,').replace('(BOOL (WINAPI *)(ULONG, ULONG, PVOID))','(BOOL (WINAPI *)(ULONG_PTR, ULONG, PVOID))')
  b=b.replace('extern BYTE nt_cpu_info;', 'BYTE nt_cpu_info;').replace('IntelBase + FIXED_NTVDMSTATE_LINEAR','(ULONG_PTR)whp_vdm_state')
  b='#include <vint.h>\n'+b.replace('*(ULONG *)(IntelBase+FIXED_NTVDMSTATE_LINEAR)','*whp_vdm_state').replace('ULONG InitialVdmTibFlags = INITIAL_VDM_TIB_FLAGS;','extern ULONG InitialVdmTibFlags;')
 else:
  start=b.index('    PCURDIR CurDir;')
  end=b.index('    return rv;',start)
  b=b[:start]+'''    WCHAR text[32768];
    DWORD n=GetCurrentDirectoryW(ARRAYSIZE(text),text);
    UNICODE_STRING current;
    if (!n || n>=ARRAYSIZE(text)) return FALSE;
    if (n>3 && text[n-1]==L'\\\\') --n;
    current.Buffer=text;
    current.Length=current.MaximumLength=(USHORT)(n*sizeof(WCHAR));
    return RtlEqualUnicodeString(&current,PathName,TRUE);
'''+b[end+len('    return rv;'):]
 (d/p.name).write_text(b)
 rsp=d/(group+'.rsp')
 rsp.write_text(flags+' /I'+str(p.parent)+'\n'+p.name)
 with (d/(group+'.log')).open('w') as log:subprocess.run(['cl','@'+rsp.name],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
