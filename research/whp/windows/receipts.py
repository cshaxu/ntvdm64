from pathlib import Path
import re,hashlib
root=Path(__file__).resolve().parents[3]/'build'
out=['build\treceipt\tresult']
for i in range(94,111):
 d=root/f'p{i}'
 for f in sorted(d.iterdir()):
  if not re.fullmatch(r'.+\.out|(?:check-.+|30R|vga-.+|bench|neg|verify-final|console-.+|3.-enh|3. .-direct)\.log',f.name):continue
  text=' '.join(f.read_text(errors='replace').split())[-260:]
  out.append(f'{d.name}\t{f.name}\t{text}')
Path(__file__).with_name('runs.tsv').write_text('\n'.join(out)+'\n')
d=root/'p109'
assert hashlib.sha256((d/'ntvdm.exe').read_bytes()).hexdigest().upper()=='C6030BE842CF8B15AD750503BDF5C17640445096D39C69294E2F56EF3488BAA4'
for name,marker in [('verify-final','DPMI16 PASS\nPASS'),('console-input','MOUSEWAIT\nexit 39'),('console-edit',"saved b'whptest\\r\\n'\nseen Save As\nexit 0"),('vga-1','rc 42'),('neg','rc 73')]:
 assert (d/(name+'.log')).read_text().strip().endswith(marker),name
failed=[]
for ver in ['101','203','30 R','30 S','31 S','30 3','31 3','95','98','ME']:
 name=ver+'.out' if ver in ['95','98','ME'] else ver[:2]+'-enh.log' if ver.endswith(' 3') else 'check-'+ver+'.log'
 text=(d/name).read_text()
 if ver in ['101','203']:
  ok=ver+'  0 True' in text and (d/(ver+'-6.bmp')).is_file()
 else:
  ok='boot True ready b\'W31C' in text and (' 0 True boot' in text or ' 0 boot' in text)
 if not ok or 'Sound Blaster warning' in text:failed.append(ver)
 print(ver,'NO SHELL' if not ok else 'AUDIO ERROR' if 'Sound Blaster warning' in text else 'RECEIPT')
raise SystemExit(int(bool(failed)))
