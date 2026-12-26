from pathlib import Path
import subprocess,re
d=Path('pass14').resolve()
d.mkdir(exist_ok=True)
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
b=(xp/'softpc.new/host/src/nt_timer.c').read_text()
b=b.replace('li = RtlExtendedLargeIntegerDivide(li, ulFreqHusec, NULL);','li.QuadPart /= ulFreqHusec;').replace('liSecs = RtlExtendedLargeIntegerDivide(liSecs, ulFreqSec, &liUsecs.LowPart);','liUsecs.LowPart = (ULONG)(liSecs.QuadPart % ulFreqSec);\n  liSecs.QuadPart /= ulFreqSec;').replace('liUsecs = RtlExtendedLargeIntegerDivide(liUsecs, ulFreqSec, NULL);','liUsecs.QuadPart /= ulFreqSec;').replace('DiffTicCount = RtlExtendedIntegerMultiply(DiffTicCount, 1000);','DiffTicCount.QuadPart *= 1000;')
b=re.sub(r'liTime = RtlExtendedLargeIntegerDivide\(\s*CurrHeartBeat,\s*1000000,\s*&time->tv_usec\);','liTime.QuadPart = CurrHeartBeat.QuadPart / 1000000;\n        time->tv_usec = (LONG)(CurrHeartBeat.QuadPart % 1000000);',b)
assert 'RtlExtended' not in b
(d/'nt_timer.c').write_text(b)
b=Path('pass8/copy_fnc.c').read_text()
for needle in ['RtlFillMemoryUlong(l_addr4','RtlFillMemoryUlong(laddr']:
 pos=b.index(needle)
 a=b.rindex('#if 0',0,pos)
 assert b.index('#else',a)<pos<b.index('#endif',a)
 b=b[:a]+b[a+5:b.index('#else',a)]+b[b.index('#endif',a)+6:]
(d/'copy_fnc.c').write_text(b.replace('unsigned int data4, count;', 'unsigned int data4;'))
flags=Path('pass7/softpc.new/host/src/group.rsp').read_text().splitlines()[0]
(d/'group.rsp').write_text(flags+' /FI'+str(Path('pass8/port.h').resolve())+'\nnt_timer.c copy_fnc.c\n')
with (d/'group.log').open('w') as log:subprocess.run(['cl','@group.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
src=Path('../../src/mvdm-host/dos/dem/demfcb.c').resolve()
b=src.read_text()
a=b.index('    pBuf = (PVOID)GetVDMAddr',b.index('VOID demFCBIO (VOID)'))
e=b.index('    // Get File Size',a)
block=b[a:e]
write=block[block.index('\t// If disk'):].replace('    dwErrCode = GetLastError();','')
b=b[:a]+'''    mvdm_guest_location loc={HIWORD(*pulDTALocation),LOWORD(*pulDTALocation),1};
    mvdm_guest_location_lease io;
    BOOL reading=getBX()!=0;
    if(!mvdm_guest_location_acquire(&loc,getCX(),reading?3:1,&io)){
        SetLastError(ERROR_INVALID_ADDRESS);
        demClientError(hFile,(CHAR)-1);
        return;
    }
    BOOL ok=reading ? ReadFile(hFile,io.bytes,getCX(),&dwBytesIO,NULL)
                    : WriteFile(hFile,io.bytes,getCX(),&dwBytesIO,NULL);
    dwErrCode=GetLastError();
    if(!mvdm_guest_location_release(&io,ok && reading)){
        SetLastError(ERROR_INVALID_ADDRESS);
        demClientError(hFile,(CHAR)-1);
        return;
    }
    if(!ok){
        if(reading){
            SetLastError(dwErrCode);
            demClientError(hFile,(CHAR)-1);
            return;
        }
'''+write[:write.rindex('    }')]+b[e:]
(d/'demfcb.c').write_text('#include "compat/include/guest_location.h"\n'+b[:a].replace('PVOID   pBuf;\nDWORD\tdwBytesIO;', 'DWORD\tdwBytesIO;')+b[a:])
flags=Path('pass3/dos/dem/group.rsp').read_text().splitlines()[0]
(d/'dem.rsp').write_text(flags+' /I'+str(src.parent)+'\ndemfcb.c\n')
with (d/'dem.log').open('w') as log:subprocess.run(['cl','@dem.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
