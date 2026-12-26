from pathlib import Path
import csv,json,hashlib,sys,re
current='--p133' in sys.argv
base=Path('build/p127') if current else Path(__file__).resolve().parent
def load(f):return json.loads(f.read_text(encoding='utf-8-sig'))
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
exe=base/'pkg/system32/ntvdm.exe'
if current:
 assert sha(exe)==sha(Path('build/p124/ntvdm.exe'))==sha(Path('build/p132/pkg/system32/ntvdm.exe'))
else:assert sha(exe)=='767408291e8497ba09a7ab711855d9904098ed35bd8a3a44291322d52dd0991d'
rows=[json.loads(s) for s in (base/'results.jsonl').read_text().splitlines()]
if current:
 prefix='p134' if '--p134' in sys.argv else ''
 names={prefix+leg+v for leg in ('disk','qc','qa','qu','qf') for v in ('95','98','ME')}
 rows=[row for row in rows if row['name'] in names]
receipts=[]
for row in rows:
 n,k,v=row['name'],row['case'],row['os']
 d=base/n
 note='';status='FAIL' if row['whp'] else 'PREP'
 if not row['exit'] and row['whp'] and not row['ccpu']:
  trace=(base/(n+'.cpu')).read_bytes()
  assert trace.count(b'engine whp')==row['whp'] and b'engine ccpu' not in trace
  assert b'divide at ' not in trace, n
  status='PASS'
  if k=='diagfat':
   assert v in ('98','ME')
   assert re.search(rb'return54 ([0-9a-f]+):199d ax=0 bx=1 cx=3 dx=1970 ds=\1 near=2e000000 0e197ea3 1970ba1f 0154c4c4',trace),n
   assert load(d/'result.json')['resets']==0
   assert (d/'guest-result.txt').read_text().splitlines()==['WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE','INDICATOR_SYNC=1']
   for drive in ('80','81'):
    for code in ('02','03'):
     assert re.search('bios='+drive+' dx=.... kind=0013 ax='+code+'.. .* status=0 ',(d/'w9xfat.log').read_text())
   assert (d/'source-unchanged.txt').read_text().startswith('PASS')
   note='P128 APM 5307h BX=1 CX=3 C/D read and write, 0 resets'
  if k=='mpu':
   assert load(d/'copy/mapper-receipt.json')['device']=='Roland MPU-401'
   assert load(d/'routing.json')['defaultMapper']
  if k=='start':
   a=load(d/'continuity.json')
   assert not a['dips'] and a['similarity']>=0.95 and abs(a['expectedMs']-a['observedMs'])<=120
   note='source/captured %d/%dms cosine %.6f, no dips, capture only'%(a['expectedMs'],a['observedMs'],a['similarity'])
  if k in ('api','timed-api'):
   a=load(d/'api-result.json')
   assert a['passed'] and a['version']==dict(major=4,minor={'95':0,'98':10,'ME':90}[v])
   assert a['unicodeMappingRoot'] and a['exactBytes'] and a['deletedFileAbsent']
   note='version 4.%02d Unicode root + LFN + exact bytes'%a['version']['minor']
   if k=='timed-api':
    t=load(d/'timing.json')
    assert not load(d/'observation.json')['interruptedAfterReceipt'] and (d/'returned.txt').read_text().strip()=='0'
    note+=' launch-to-receipt %.3fs receipt-to-return %.3fs exit 0'%((t['mtimeMs']-t['started'])/1000,(t['returnedMs']-t['mtimeMs'])/1000)
   else:note+=', capture only'
  if k in ('combo','mpu','port','desk','fat','diagfat','mouse','mouse0'):
   a=load(d/('matrix' if k in ('fat','diagfat') else 'runtime')/'matrix-results.json')[0]
   assert a['passed'] and a['normalExit'] and a['probeStarted'] and a['progmanAndMode'] and not a['knownExitOne']
   note=(note+' hwnd=%04x exit 0'%a['hwnd']).strip()
   if k in ('combo','mpu','port','desk'):
    assert 'second-fullscreen=1 same-window=1' in Path(a['observer']+'.roundtrip.txt').read_text()
    note+=' fullscreen twice, same window'
   if k in ('combo','mpu','port'):
    audio=load(d/'result.json')['cases']
    assert len(audio)==2 and all(x['result']=='pass' and x['normalExit'] for x in audio)
    note+=' WAV+MIDI, IOS, PDB, RMM, instance, LFN '+str(load(d/'win95-lfn.json')['regressions']['mappedSourceBytes'])+' bytes'
   if k=='fat':
    b=load(d/'result.json')
    assert b['passed'] and b['normalExit']
    note+=' '+(d/'guest-result.txt').read_text().splitlines()[0]
   if k.startswith('mouse'):
    b=load(d/'result.json')
    assert [x['pressed'] for x in b['states']]==[False,True,False]
    note+=' MT='+b['Multitask']+' up/down/up'
  if k=='sched':
   a=load(d/'matrix.json')
   assert len(a)==4 and all(x['passed'] and x['normalExit'] and x['startup'] for x in a)
   note='four DOSONLY x MLTITASK combinations, exit 0'
 receipts.append([n,v,k,status,row['sec'],row['whp'],note])
with (base/'matrix.tsv').open('w',newline='',encoding='utf-8') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow(['run','os','scenario','status','total_sec','whp_activations','observed'])
 w.writerows(receipts)
print('passed',sum(r[3]=='PASS' for r in receipts),'of',len(receipts),'matrix cases' if current else 'including preparation attempts')
