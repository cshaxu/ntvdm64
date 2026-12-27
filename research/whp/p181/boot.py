"""Run from build/p124. Use only owned disposable copies of hash-pinned DOS files."""
import hashlib,json,os,re,shutil,subprocess,sys,tempfile
from pathlib import Path

repo=Path('../..').resolve()
tests=repo/'test/integration/vdmboot'
out=repo/'build/p181'
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest().upper()
def fixture(source):
    return dict(re.findall(r"'([\w.]+)': '([A-F0-9]{64})'",source))
def stage():
    src=Path('verify.py').read_text().split("(d/'whp.ok')")[0]
    ctx={}
    exec(src.replace('p.wait(12)','p.wait(65)'),ctx)
    shutil.copyfile(repo/'assets/release/VDMBOOT.COM',ctx['d']/'VDMBOOT.COM')
    shutil.copyfile(repo/'build/.ninja/addon-vdmfat-x64/VDMFAT.dll',ctx['d']/'VDMFAT.DLL')
    return ctx
def boot(label,version,expected,files,cpu):
    origin=Path(os.environ['DOS330_ROOT']) if not version else Path(os.environ['DOS_FAMILY_ROOT'])/version/'extras/baselines/targets'
    assert len(files)==3 and all(sha(origin/n)==digest for n,digest in files.items()),origin
    ctx=stage()
    with tempfile.TemporaryDirectory(prefix='',dir=ctx['home']) as temp:
        drive=Path(temp)
        assert len(drive.name)==8
        for name in files:
            shutil.copyfile(origin/name,drive/name)
        config='FILES=16\r\nBUFFERS=8\r\nLASTDRIVE=Z\r\n'
        if label=='C800':
            config='LASTDRIVE=Z\r\nFILES=40\r\nBUFFERS=10\r\nSHELL=C:\\KERNEL8.COM\r\n'
            subprocess.run(['nasm','-f','bin',tests/'kernel8.asm','-o',drive/'KERNEL8.COM'],check=True)
        else:
            (drive/'END.COM').write_bytes(bytes.fromhex('b40dcd21b80753bb0100b90300cd15cd19'))
            (drive/'AUTOEXEC.BAT').write_bytes(('@echo off\r\nif exist C:\\MARK.TXT goto read\r\nver >C:\\VER.TXT\r\necho '+label+'>C:\\MARK.TXT\r\nC:\\END.COM\r\n:read\r\ntype C:\\MARK.TXT >C:\\READ.TXT\r\nC:\\END.COM\r\n').encode())
        (drive/'CONFIG.SYS').write_bytes(config.encode())
        for i in (1,2):
            rc=ctx['invoke']('VDMBOOT.COM',str(drive))
            trace=(ctx['home']/'cpu.log').read_text()
            print(label,cpu,i,rc,trace[-120:],flush=True)
            assert not rc and ('engine '+cpu[:4]) in trace and trace.count('engine ')==i
            if label=='C800':
                assert (drive/f'BOOT{i}.BIN').read_bytes()==bytes([8,0,1,0,3])
            else:
                ver=(drive/'VER.TXT').read_bytes()
                print(ver,flush=True)
                assert expected.encode() in ver
                assert (drive/('MARK.TXT' if i==1 else 'READ.TXT')).read_bytes().strip()==label.encode()
            assert all(sha(drive/n)==digest for n,digest in files.items())
    print('PASS',label,cpu,flush=True)
if __name__=='__main__':
    if sys.argv[1]=='child':
        boot(*json.loads(sys.argv[2]),os.environ['PROBE_ENGINE'])
    else:
        source=(tests/'dos-family.mjs').read_text()
        small=(tests/'verify-directory-boot.mjs').read_text().split('const media330 = {')[1].split('}')[0]
        rows=[('C330',None,'3.30',fixture(small)),('C622','v6.22','6.22',fixture(source.split('export const familyMedia')[0]))]
        for ver,label,body in re.findall(r"\['(v[^']+)', '(C\d+)', \{([^}]+)",source):
            rows.append((label,ver,dict(C500='5.00',C700='4.00.950',C710='4.10.1998',C800='')[label],fixture(body)))
        assert len(rows)==6
        failed=[]
        for row in rows:
            if sys.argv[2:] and row[0] not in sys.argv[2:]:continue
            name=sys.argv[1]+'-'+row[0]
            with (out/(name+'.log')).open('wb') as log:
                p=subprocess.run([sys.executable,'-u',__file__,'child',json.dumps(row)],env={**os.environ,'PROBE_ENGINE':sys.argv[1]},stdout=log,stderr=-2)
            print(name,p.returncode,flush=True)
            if p.returncode:failed.append(name)
        if failed:raise SystemExit(failed)
