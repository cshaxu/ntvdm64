"""Run from build/p124. Record preparation, launcher and in-guest intervals separately."""
from pathlib import Path
import os, subprocess as sp, sys, time, hashlib, csv
clock=time.perf_counter
root=Path('../p171').resolve()
here=Path(__file__).resolve()
def child(image,case,cpu):
    start=clock()
    os.environ['PROBE_ENGINE']=cpu
    header=Path('verify.py').read_text().split("(d/'whp.ok')")[0]
    env={}
    exec(header.replace("p.wait(12)","p.wait(65)").replace("shutil.copyfile('ntvdm.exe',","shutil.copyfile("+repr(str(root/(image+'.exe')))+","),env)
    folder=env['d']
    assert (folder/'ntvdm.exe').read_bytes()==(root/(image+'.exe')).read_bytes()
    for mark in ('BEGIN.T','END.T'):
        (folder/mark).unlink(missing_ok=True)
    (folder/'VGATEST.COM').write_bytes(Path('vga.com' if case=='normal' else root/(case+'.com')).read_bytes())
    ready=clock()
    rc=env['invoke']('VGATEST.COM')
    end=clock()
    assert rc==42 and ('engine '+cpu[:4]) in (env['home']/'cpu.log').read_text(), (image,case,cpu,rc)
    ticks=0
    if case in ('vga','integer','empty'):
        ticks=((folder/'END.T').stat().st_mtime_ns-(folder/'BEGIN.T').stat().st_mtime_ns)/1e9
        assert ticks>=0
    print(ready-start,end-ready,ticks)
if sys.argv[1]=='child':
    child(*sys.argv[2:])
    sys.exit()
label,left,right,n,*cases=sys.argv[1:]
vga=Path('vga.asm').read_text().split('org 100h')[1].split('mov ah,4ch')[0]
samples={'vga':vga.replace('mov bp,2','mov bp,64'),'empty':'mov ax,42','integer':'''
mov dx,96
outer:
xor cx,cx
inner:
add bx,37
rol bx,1
loop inner
dec dx
jnz outer
mov ax,42
'''}
for key,body in samples.items():
    asm=root/(key+'.asm')
    asm.write_text('bits 16\norg 100h\nmov dx,first\ncall mark\n'+body+'\npush ax\nmov dx,last\ncall mark\npop ax\nmov ah,4ch\nint 21h\nmark: mov ah,3ch\nxor cx,cx\nint 21h\njc bad\nmov bx,ax\nmov ah,3eh\nint 21h\njc bad\nret\nbad: mov ax,4c01h\nint 21h\nfirst db "BEGIN.T",0\nlast db "END.T",0\n')
    sp.run(['nasm','-f','bin',asm,'-o',root/(key+'.com')],check=True)
for kind in ('real','protected'):
    flags=['-DPROTECTED'] if kind=='protected' else []
    sp.run(['nasm','-f','bin',*flags,here.with_name('planes.asm'),'-o',root/(kind+'.com')],check=True)
with (root/(label+'.tsv')).open('w',newline='') as out:
    w=csv.writer(out,delimiter='\t',lineterminator='\n')
    w.writerow('round image cpu case prep invoke guest total sha256'.split())
    for i in range(int(n)):
        for item in cases:
            cpu,case=item.split(':')
            for image in ([left] if left==right else [left,right] if i%2==0 else [right,left]):
                begin=clock()
                p=sp.run([sys.executable,here,'child',image,case,cpu],stdout=sp.PIPE,text=True,check=True)
                times=list(map(float,p.stdout.splitlines()[-1].split()))+[clock()-begin]
                row=[i,image,cpu,case,*[round(t,6) for t in times]]
                print(*row,flush=True)
                w.writerow(row+[hashlib.sha256((root/(image+'.exe')).read_bytes()).hexdigest()])
                out.flush()
