from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0])
subprocess.run(['yasm','-f','bin','irq.asm','-o',str(d/'irq.com')],check=True)
assert 4<=invoke('irq.com')<10
