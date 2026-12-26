from pathlib import Path
import csv,sys,json,hashlib,re,struct
root=Path("build/p127")
b=Path("build/p132")
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load(p):return json.loads(p.read_text(encoding="utf-8-sig"))
def write(p,obj):p.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
current_run='--p133' in sys.argv
for pack in (['pkg'] if current_run else ['pkg','tracepkg']):
 paths=b/pack
 for r in load(paths/'product-system32-manifest.json'):
  assert sha(paths/r['RelativePath']).upper()==r['Sha256']
 assert sha(paths/'system32/W9XFAT.DLL')==sha(Path('build/p124/w9xfat.dll' if current_run else 'build/p131/w9xfat.dll'))==sha(b/'addon/W9XFAT.DLL')
if not current_run:
 obs=[]
 for n,failure in [('rootME',True),('splitME',False)]:
  d=root/n
  raw=(d/'w9xfat.log.raw').read_bytes()
  assert len(raw)==520*(3 if failure else 2)
  for j in range(len(raw)//520):
   buf,lba=struct.unpack_from('<II',raw,j*520)
   addr=(buf>>16)*16+(buf&65535)
   guest=(d/('FAT%d.RAW'%(j+1))).read_bytes()
   disk=raw[j*520+8:j*520+520]
   first=next((k for k,x in enumerate(zip(disk,guest)) if x[0]!=x[1]),None)
   assert len(guest)==512 and addr%4096==3904 and first==(192 if failure else None)
   if j==0:assert disk.find(b'MARKER  TXT')==256 and guest.find(b'MARKER  TXT')==(-1 if failure else 256)
   obs.append(dict(run=n,address=hex(addr),lba=lba,boundary=4096-addr%4096,firstMismatch=first,vddMarker=disk.find(b'MARKER  TXT'),guestMarker=guest.find(b'MARKER  TXT'),vddSha256=hashlib.sha256(disk).hexdigest(),guestSha256=sha(d/('FAT%d.RAW'%(j+1)))))
 write(b/'split.json',obs)
records=[json.loads(l) for l in (root/'results.jsonl').read_text().splitlines()]
from collections import Counter
assert all(c==1 for c in Counter(r['name'] for r in records).values())
files=[]
legs=[]
with (root/'matrix.tsv').open(encoding='utf8') as f:result={r['run']:r for r in csv.DictReader(f,delimiter='\t')}
scenarios=['disk','qc','qa','qu','qf']
for v in ('95','98','ME'):
 out=dict(guest=v)
 for scenario in scenarios:
  n=('p134' if '--p134' in sys.argv else '')+scenario+v
  if n not in result:continue
  row=result[n]
  if row['status']!='PASS':
   print(n,'not accepted',row['status']);continue
  d=root/n
  t=(root/(n+'.cpu')).read_bytes()
  assert t.count(b'engine whp')==1 and not any(k in t for k in (b'engine ccpu',b'divide at ',b'\nstop ',b'\nAV ')),n
  assert row['os']==v
  current=dict(detail=row['observed'],cpuSha256=sha(root/(n+'.cpu')),elapsedSec=float(row['total_sec']),timerMask=t.count(b'timer-only '),loopSamples=t.count(b'spin '))
  if current_run:
   assert row['scenario']==dict(disk='fat' if v=='95' else 'diagfat',qc='start',qa='timed-api',qu='mouse',qf='combo' if v=='95' else 'mpu')[scenario]
   events=[x.decode() for x in t.splitlines() if x.startswith(b'clock ')]
   if v!='95':
    assert len(events)==3,(n,events)
    ip=events[0].split()[2]
    assert events[0]=='clock arm '+ip+' count 100000'
    # c_main.c bit 15 is SIGALRM. The PIC may already have raised bit 0.
    assert events[1].startswith('clock enter '+ip+' ecx 100000 ')
    assert events[1].endswith((' map 8000',' map 8001'))
    assert events[2]=='clock irq 50 at '+ip+' ecx 100000'
   current['events']=events
   if scenario in ('qa','qu'):
    fault=load(d/'fault-check.json')
    assert not fault['changed'] and fault['before']==fault['after']
    current['faults']=fault
   if scenario=='qa':
    assert load(d/'runtime-manifest.json')==load(b/'pkg/product-system32-manifest.json')
    current['synchronization']={k:load(d/'timing.json')[k] for k in ('indicator','initialIndicator')}
   if scenario=='qu':
    assert load(d/'result.json')['Multitask']=='1'
    current['indicator']=load(d/'result.json')['waitIndicator']
  if scenario=='disk':
   a=load(d/'result.json')
   assert a['passed'] and a['guestFile'] and a['normalExit'] and not a['knownExitOne']
   assert (d/'source-unchanged.txt').read_text().startswith('PASS')
   assert (d/'guest-result.txt').read_text().splitlines()[1]=='INDICATOR_SYNC=1'
   assert a['resets']==(2*a['biosDisks'] if v=='95' else 0)
   trace=(d/'w9xfat.log').read_text()
   for unit in ['80','81']:
    for op in ['02','03']:
     assert re.search(r'bios='+unit+' dx=.... kind=0013 ax='+op+'.. .* status=0 ',trace)
   current['apm']=[x.decode() for x in t.splitlines() if x.startswith(b'return54 ') and b'bx=1 cx=3 dx=1970 ' in x]
   if v!='95':assert current['apm']
   current['resetCount']=a['resets']
  if scenario=='qa':
   current['lfn']=load(d/'api-result.json')
   assert (d/'source-inputs.json').read_bytes()==(d/'source-unchanged.json').read_bytes()
  if scenario=='qu':
   current['states']=load(d/'result.json')['states']
   assert current['states'][0]['x']!=current['states'][1]['x']
  if scenario=='qc':current['sound']=load(d/'continuity.json')
  if scenario=='qf':
   assert load(d/'routing.json')=={'midiPort':-1,'defaultMapper':True}
   if v!='95':
    settings=load(d/'copy/mapper-receipt.json')
    assert settings['before'].split('\t')[1].lower()==sha(Path('O:/W'+v+'C/WINDOWS/USER.DAT'))
    current['privateSettings']=settings
   a=load(d/'result.json')
   assert a['guestStarts']==1 and a['fullscreenRoundtrip']
   assert [r['kind'] for r in a['cases']]==['wav','midi']
   for r in a['cases']:
    assert r['mciOperations']==8 and r['reopenRounds']==2 and r['midiPort']==-1 and r['normalExit']
    assert 'audio-output result=PASS' in (d/r['kind']/'audio-output.txt').read_text()
   lfn=load(d/'win95-lfn.json')
   assert lfn['volume']['passed'] and lfn['regressions']=={'mappedSourceBytes':65566,'renamedShortPath':True,'singleFileDelete':True}
   dr=load(d/'win95-drivers.json')
   assert dr['mouseInstance']['registered'] and dr['mouseInstance']['callback']
   assert dr['rmm']=={'ddt':1,'list':1}
   assert dr['ios']['canariesIntact'] and dr['ios']['publications']==1
   assert dr['pdb']['readiness']==63 and dr['pdb']['faults']==0
   current['rendered']=a['cases']
   current['drivers']=dr
  out[scenario]=current
  legs.append(n)
 files.append(out)
write(b/'observed.json',files)
print(len(legs),'/15',', '.join(legs))
if '--final' in sys.argv:assert len(legs)==15
