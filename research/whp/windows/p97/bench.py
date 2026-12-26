from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0].replace("p.wait(12)","p.wait(65)"))
shutil.copyfile('vga.com',d/'VGATEST.COM')
t=time.perf_counter()
rc=invoke('VGATEST.COM')
print('seconds',time.perf_counter()-t,'rc',rc)
shutil.copyfile(home/'cpu.log','vga.trace')
assert rc==42
