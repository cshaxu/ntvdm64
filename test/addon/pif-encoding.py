import ctypes, pathlib, subprocess,sys
exe=pathlib.Path(sys.argv[1]).resolve();root=pathlib.Path(sys.argv[2]).resolve();root.mkdir(parents=True,exist_ok=False);file=root/'ENC.PIF'
cp=ctypes.windll.kernel32.GetOEMCP();codec=f'cp{cp}'
char=next((c for c in 'é中あä' if len(c.encode(codec,errors='ignore'))>0),None)
assert char
base=['--title',char,'--program',r'C:\APP.EXE','--directory','C:\\','--arguments','','--config','','--autoexec','']
p=subprocess.run([str(exe),'create',str(file),*base],capture_output=True);assert p.returncode==0,(cp,p.stderr)
p=subprocess.run([str(exe),'show',str(file)],capture_output=True);assert p.returncode==0 and ('TITLE='+char) in p.stdout.decode('utf-8'),(cp,p.stdout,p.stderr)
before=file.read_bytes();p=subprocess.run([str(exe),'update',str(file),'--title','🙂'],capture_output=True)
assert p.returncode!=0 and file.read_bytes()==before
p=subprocess.run([str(exe),'update',str(file),'--arguments','--codepage'],capture_output=True)
assert p.returncode==0,p.stderr
p=subprocess.run([str(exe),'show',str(file)],capture_output=True)
assert b'ARGUMENTS=--codepage' in p.stdout
chinese=root/'C936.PIF'
p=subprocess.run([str(exe),'create',str(chinese),'--title','中文','--program',r'C:\APP.EXE','--directory','C:\\','--arguments','','--config','','--autoexec','','--codepage','936'],capture_output=True)
assert p.returncode==0,p.stderr
p=subprocess.run([str(exe),'show',str(chinese),'--codepage','936'],capture_output=True)
assert p.returncode==0 and 'TITLE=中文' in p.stdout.decode('utf-8'),p.stdout
p=subprocess.run([str(exe),'update',str(chinese),'--title','修改','--codepage','936'],capture_output=True)
assert p.returncode==0,p.stderr
p=subprocess.run([str(exe),'show',str(chinese),'--codepage','936'],capture_output=True)
assert 'TITLE=修改' in p.stdout.decode('utf-8')
print(f'PASS PIF OEM codepage {cp} and CP936 roundtrip, literal option value and unrepresentable write rejection')
