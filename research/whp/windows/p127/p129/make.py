from pathlib import Path
import subprocess,json,shutil
p=Path('build/p129')
d=Path('test/integration/private-drives')
asm=(d/'multivol-win.asm').read_text()
for x in ('data','actions'):
 f='multivol-win-'+x+'.inc'
 asm=asm.replace((d/f).as_posix(),(p/f).as_posix())
 s=(d/f).read_text()
 if x=='data':
  s+="\nmv_dump db 'C:\\WINDOWS\\PATCH\\FAT'\nmv_n db '0','.RAW',0\n"
 else:
  m='.mv_root:\ncall mv_read_lba\n'
  assert s.count(m)==1
  s=s.replace(m,m+'''inc byte [mv_n-data]
push ds
push word mv_dump-data
push word 0
api 1,83
cmp ax,-1
je fatal
mov [mv_file-data],ax
push ax
push word [mv_selector-data]
push word 0
push word 512
api 1,86
cmp ax,512
jne fatal
push word [mv_file-data]
api 1,81
''')
 (p/f).write_text(s)
(p/'multivol-win.asm').write_text(asm)
a=json.loads(Path('build/p127/hME/probe.json').read_text())['args']
subprocess.run(['nasm.exe',*a[:-3],str(p/'multivol-win.asm'),'-o',str(p/'test.exe')],check=True)
s=Path('src/addon/win9x-drv/w9xfat/dll/w9xfat.c').read_text()
m='            memcpy(p, block, 512);'
assert s.count(m)==1
s=s.replace(m,m+r'''
            if (t->lba+i>=316 && t->lba+i<348 && log_path[0]) {
                WCHAR file[MAX_PATH]; FILE *f=0;
                if(swprintf_s(file,MAX_PATH,L"%s.raw",log_path)>0&&!_wfopen_s(&f,file,L"ab")){
                    fwrite(&t->buffer,4,1,f);
                    fwrite(&t->lba,4,1,f);
                    fwrite(block,512,1,f);
                    fclose(f);
                }
            }''')
(p/'w9xfat.c').write_text(s)
lines=Path('build/p90/vdd2.cmd').read_text().splitlines()
(p/'go.cmd').write_text('\n'.join(lines[:6]+['cd /d "%~dp0"',r'cl /nologo /MT /LD /O2 /I . /I ..\..\src w9xfat.c /link /EXPORT:FatInit /EXPORT:FatDispatch >fat.log 2>&1'])+'\n')
