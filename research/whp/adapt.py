from pathlib import Path
src=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm/v86/monitor/i386/monitor.c').read_bytes()
for a,b in [(b'(ULONG)&NTVDMpLockPrefixTable',b'(ULONG_PTR)&NTVDMpLockPrefixTable'),(b'_asm fninit;',b'_fpreset();'),(b'(USHORT)VdmTib->VdmContext.Ecx = 0;',b'VdmTib->VdmContext.Ecx &= 0xffff0000;')]:
    assert src.count(a)==1
    src=src.replace(a,b)
Path('monitor.c').write_bytes(src)
