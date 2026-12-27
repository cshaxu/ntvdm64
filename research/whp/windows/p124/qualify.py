from pathlib import Path
import hashlib,os,sys,time,subprocess,re,ast,shutil
home=Path('O:/tmp/WHP4C4')
def digest(p):
 return hashlib.sha256(Path(p).read_bytes()).hexdigest()
sha=digest('ntvdm.exe')
print(sha,flush=True)
cases={'dos':'verify.py --default','input':'interactive.py input edit','dosvga':'bench.py','corrupt':'neg.py','98':'nine.py 98','101':'early-ui.py 101','203':'early-ui.py 203','30R':'direct-win.py 30 R','30S':'direct-win.py 30 S','303':'direct-win.py 30 3','31S':'direct-win.py 31 S','313':'direct-win.py 31 3','95':'nine.py 95','ME':'nine.py ME','ccpu':'bench.py'}
cases.update(ccpudos=cases['dos'], ccpuinput=cases['input'])
for mode in ('real','protected'):
 cases[mode]=cases['ccpu'+mode]='bench.py '+mode
results=Path('qualification.tsv')
results.write_text('case\tseconds\treturn\tchecks\tsha256\n')
bad=[]
for key in (sys.argv[1:] or cases):
 started=time.perf_counter()
 p=subprocess.run([sys.executable,*cases[key].split()],env={**os.environ,'LIMIT':'120','PROBE_ENGINE':'ccpu40' if key.startswith('ccpu') else 'whp'},stdout=-1,stderr=-2)
 elapsed=time.perf_counter()-started
 path='result-'+key
 Path(path+'.log').write_bytes(p.stdout)
 trace=home/'cpu.log'
 data=trace.read_bytes() if trace.exists() else b''
 if key not in ['95','98','ME']:Path(path+'.trace').write_bytes(data)
 passed=(not p.returncode and (b'engine ccpu' if key.startswith('ccpu') else b'engine whp') in data and b'Sound Blaster warning' not in p.stdout and digest(home/'system32'/'ntvdm.exe')==sha)
 if key in ['95','98','ME']:
  log=Path(key+'.out').read_bytes()
  passed=passed and b'boot True' in log and b"ready b'W31C" in log and re.search(rb'worker \d+ 0x0\b',log)!=None
 if key in ['95','98','ME']:
  passed=passed and b'divide at ' not in data and b'stop ' not in data
 if key.startswith('3') and p.returncode==0:
  receipt=ast.literal_eval(p.stdout.splitlines()[-1].split(b'ready ',1)[1].decode())
  flags=int.from_bytes(receipt[4:8],'little')
  passed=passed and bool(flags&0x20)==(key[-1]=='3') and bool(flags&0x10)==(key[-1]=='S')
 if key in ['101','203']:passed=passed and not (home/('W'+key)/'ERR.TXT').exists()
 if not passed:bad.append(key)
 row=f'{key}\t{elapsed:.3f}\t{p.returncode}\t{"PASS" if passed else "FAIL"}\t{sha}\n'
 with results.open('a') as out:out.write(row)
 print(row[:row.rfind('\t')],flush=True)
print('failed',bad)
sys.exit(int(bool(bad)))
