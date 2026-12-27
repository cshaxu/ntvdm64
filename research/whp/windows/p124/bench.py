from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0].replace("p.wait(12)","p.wait(65)"))
if len(sys.argv)==1:
    shutil.copyfile('vga.com',d/'VGATEST.COM')
else:
    assert sys.argv[1] in ('real','protected')
    flags=['-DPROTECTED'] if sys.argv[1]=='protected' else []
    subprocess.run(['nasm','-f','bin',*flags,'../../research/whp/p171/planes.asm','-o',d/'VGATEST.COM'],check=True)
t=time.perf_counter()
rc=invoke('VGATEST.COM')
print('seconds',time.perf_counter()-t,'rc',rc)
shutil.copyfile(home/'cpu.log','vga.trace')
assert rc==42
