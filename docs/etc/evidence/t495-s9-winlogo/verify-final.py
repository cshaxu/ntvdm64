from pathlib import Path
import json,hashlib,subprocess
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest().upper()
r=json.loads(Path('docs/etc/evidence/t495-s9-winlogo/result.json').read_text(encoding='utf-8'))
m=json.loads(Path('assets/release/addon-manifest.json').read_text(encoding='utf-8'))
for name,digest in r['published'].items():
 assert sha('assets/release/'+name)==digest
 entry=next(x for x in m['drivers']+m['utilities'] if x['file'].lower()==name.lower())
 assert entry['sha256'].upper()==digest
u=json.loads(Path('build/t495-s9/addon-units/result.json').read_text(encoding='utf-8'))
case=next(c for c in u['cases'] if c['name']=='winlogo')
assert case['inputs'][0]['sha256']==r['published']['winlogo.exe']
old=json.loads(subprocess.check_output(['git','show','HEAD:assets/release/addon-manifest.json']))
oldhash={x['file'].lower():x['sha256'] for x in old['drivers']+old['utilities']}
changed=[x['file'] for x in m['drivers']+m['utilities'] if oldhash.get(x['file'].lower())!=x['sha256']]
assert sorted(n.lower() for n in changed)==['compat95.sys','winlogo.exe'],changed
assert not Path('assets/release/LOGO.SYS').exists()
print('PASS final tool/driver identities; only COMPAT95 and new WINLOGO binary differ; no release artwork')
