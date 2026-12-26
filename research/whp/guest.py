from pathlib import Path
exec(Path("verify.py").read_text().split("(d/'whp.ok')")[0])
for name in sys.argv[1:]:
 subprocess.run(['yasm','-f','bin',name+'.asm','-o',str(d/(name+'.com'))],check=True)
 try:rc=invoke(name+'.com')
 except subprocess.TimeoutExpired: print(name,'timeout');sys.exit(2)

 if name=='dp' and rc!=54:raise RuntimeError('DPMI client failed')
 if name=='irq' and rc!=4:raise RuntimeError('clock failed')
 if name=='xmsprobe':
  free,total,err,bios,ok,code,h,locked,addr=struct.unpack('<8HI',(home/'out.log').read_bytes())
  print('XMS KB',free,total,'4MB lock at',hex(addr))
  if rc or free<4096 or not h or ok!=1 or locked!=1 or addr<0x100000:raise RuntimeError('XMS')
