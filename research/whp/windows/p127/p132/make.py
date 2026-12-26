from pathlib import Path
import shutil,hashlib,json
b=Path('build/p127')
d=Path('build/p132')
for name in ['pkg','tracepkg','addon']:
 src=b/name
 dst=d/name
 if not dst.exists():shutil.copytree(src,dst)
 shutil.copyfile('build/p131/w9xfat.dll',dst/('' if name=='addon' else 'system32')/'W9XFAT.DLL')
 if name!='addon':
  rows=json.loads((dst/'product-system32-manifest.json').read_text())
  assert all(hashlib.sha256((dst/a['RelativePath']).read_bytes()).hexdigest().upper()==a['Sha256'] for a in rows)
  print(name,len(rows),rows[3]['Sha256'])
print('fat',hashlib.sha256((d/'addon/W9XFAT.DLL').read_bytes()).hexdigest())
s=(b/'whp.mjs').read_text().replace('build/p127/addon','build/p132/addon').replace("'p127', 'addon'","'p132', 'addon'")
s=s.replace("path.join(repo,'build/p127/mapperchoice.py')", "path.join(repo,path.basename(path.dirname(destination)).toLowerCase().startsWith('w98c')?'build/p130/fixed.py':'build/p127/mapperchoice.py')")
(d/'whp.mjs').write_text(s)
s=(b/'series.py').read_text().replace("root/('tracepkg'", "Path('build/p132').resolve()/('tracepkg'").replace('root/\'addon','Path("build/p132").resolve()/\'addon').replace('p127/whp.mjs','p132/whp.mjs')
(d/'series.py').write_text(s)
