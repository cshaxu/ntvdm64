from pathlib import Path
import re
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
x=Path('whole.log').read_text().splitlines()
c=next(a for a in x if 'mem_size.c.obj ' in a)
c=c.split('/Fo')[0].replace('/showIncludes','').replace('/DCPU_40_STYLE /DNEW_CPU /DCCPU /DC_VID /DSPC386','/DCPU_30_STYLE /DMONITOR').replace('/DSPC486','')
c=re.sub(r'[^" ]+/src/mvdm-host/',xp.as_posix()+'/',c)
c=c.split('cl.exe"')[1]
Path('bios.rsp').write_text(c)
