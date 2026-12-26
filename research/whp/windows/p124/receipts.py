"""Read saved P124 logs. Never run an installation or the product."""
from pathlib import Path
import csv, hashlib, re, ast
here=Path(__file__).resolve().parent
root=here.parents[3] / 'build' / 'p124' if here.parent.name=='windows' else here
digest=hashlib.sha256((root/'ntvdm.exe').read_bytes()).hexdigest()
assert digest=='767408291e8497ba09a7ab711855d9904098ed35bd8a3a44291322d52dd0991d'
matrix=list(csv.DictReader((root/'qualification.tsv').open(),delimiter='\t'))
assert sorted(x['case'] for x in matrix)==sorted('dos input dosvga corrupt 101 203 30R 30S 303 31S 313 95 98 ME ccpu'.split())
out=['probe\tseconds\tengine\tresult\tlast_sample_groups\tlast_sample_bytes\tobserved_delay_loop']
def check(key,kind,elapsed=''):
 nine=key in ['95','98','ME']
 app=kind=='app'
 label='app-'+key if app else key if nine else 'result-'+key
 trace=(root/(label+'.trace')).read_text()
 log=(root/(label+('.out' if app or nine else '.log'))).read_text()
 engine='ccpu' if key=='ccpu' else 'whp'
 assert 'engine '+engine in trace
 assert not re.search(r'^(?:divide at|stop |AV |failure )',trace,re.M)
 assert 'Sound Blaster warning' not in log
 if app:
  assert 'key 0 in' in log and 'key 1 in' in log
  assert all((root/(label+'-'+str(k)+'.bmp')).stat().st_size>54 for k in [0,1])
 if nine or key.startswith('3'):
  assert 'boot True ready ' in log
  if nine:assert re.search(r'^worker \d+ 0x0$',log,re.M)
  b=ast.literal_eval(log.strip().split('ready ')[-1])
  assert len(b)==10 and b[:4]==b'W31C' and any(b[8:])
  flags=int.from_bytes(b[4:8],'little')
  assert bool(flags&32)==(nine or key[-1]=='3')
  assert bool(flags&16)==(not nine and key[-1]=='S')
  result=f'shell flags={flags:04x}, hwnd={int.from_bytes(b[8:],"little"):04x}'
  if app:result+=' + Notepad + Shift down/up + close'
 elif key in ['101','203']:
  assert ' 0 True boot' in log and (root/(key+'-6.bmp')).exists()
  result='End Session + BACK'
 elif key=='dos':
  assert 'DPMI16 PASS' in log and 'direct 42' in log
  result='DOS, BAT, COM, MZ and DPMI16'
 elif key=='input':
  assert 'exit 39' in log and "saved b'whptest\\r\\n'" in log and 'exit 0' in log
  result='keyboard, mouse, EDIT and saved bytes'
 else:
  code=73 if key=='corrupt' else 42
  assert 'rc '+str(code) in log
  result='VGA rc '+str(code)
 hits=re.findall(r'^plane (\d+) bytes (\d+)',trace,re.M)
 groups,n=hits[-1] if hits else ('','')
 spin=','.join(re.findall(r'^spin (\S+)',trace,re.M))
 out.append('\t'.join([label,elapsed,engine,result,groups,n,spin]))
for item in matrix:
 assert item['sha256']==digest and item['checks']=='PASS' and item['return']=='0'
 check(item['case'],'matrix',item['seconds'])
for key in '30R 30S 303 31S 313 95 98 ME'.split():
 check(key,'app')
(here/'evidence.tsv').write_text('\n'.join(out)+'\n')
print(len(out)-1,'receipts verified',digest)
