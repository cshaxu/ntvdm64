from pathlib import Path
import subprocess,json
base=Path('build/p127'); prior=Path('build/p129');p=Path('build/p131')
asm=(prior/'multivol-win.asm').read_text().replace('p129/multivol-win-actions','p131/multivol-win-actions')
(p/'multivol-win.asm').write_text(asm)
src=(prior/'multivol-win-actions.inc').read_text().replace('push word 512\napi 1,184','push word 8192\napi 1,184')
# Select a 512-byte region in the allocated DOS block that has exactly 192 bytes in its first page.
src=src.replace('mv_int13:\npush ds\npop es\nmov ax,[mv_segment-data]\nmov [mv_regs+34-data],ax', '''mv_int13:
mov ax,[mv_segment-data]
mov dx,ax
and dx,0ffh
sub ax,dx
add ax,1f4h
mov [mv_regs+34-data],ax
sub ax,[mv_segment-data]
shl ax,4
push ax
push ds
push word [mv_selector-data]
pop es
push es
pop ds
xor si,si
mov di,ax
mov cx,256
cld
rep movsw
pop ds
push ds
pop es''')
src=src.replace('jnz fatal\nret\nmv_done:', '''jnz fatal
pop si
push ds
push word [mv_selector-data]
pop es
push es
pop ds
xor di,di
mov cx,256
cld
rep movsw
pop ds
ret
mv_done:''')
assert 'pop si' in src and 'push ax\npush ds\npush word [mv_selector-data]' in src
(p/'multivol-win-actions.inc').write_text(src)
a=json.loads((base/'hME/probe.json').read_text())['args']
subprocess.run(['nasm.exe',*a[:-3],str(p/'multivol-win.asm'),'-o',str(p/'test.exe')],check=True)
s=Path('src/addon/win9x-drv/w9xfat/dll/w9xfat.c').read_text()
old=(prior/'w9xfat.c').read_text()
piece=old[old.index('            if (t->lba+i>=316'):old.index('        }\n    }\n    return TRUE;',old.index('            if (t->lba+i>=316'))]
start=s.index('    }\n    return TRUE;',s.index('static BOOL transfer_blocks('))
(p/'diag.c').write_text(s[:start]+piece.replace('if (t->lba','if (!t->write && t->lba')+s[start:])
cmd=(prior/'go.cmd').read_text().replace('p90','p131').splitlines()
cmd[-1]=cmd[-1].replace(' w9xfat.c ',r' ..\..\src\addon\win9x-drv\w9xfat\dll\w9xfat.c ')
(p/'go.cmd').write_text('\n'.join(cmd+['if errorlevel 1 exit /b 1',cmd[-1].replace(r'..\..\src\addon\win9x-drv\w9xfat\dll\w9xfat.c','diag.c').replace('>fat.log','>diag.log')])+'\n')
loader=(prior/'diag.mjs').read_text().replace('p129/W9XFAT.DLL','p131/diag.dll').replace('p129/multivol-win.asm','p131/multivol-win.asm')
(p/'diag.mjs').write_text(loader)
(p/'series.py').write_text((prior/'series.py').read_text().replace('p129/diag.mjs','p131/diag.mjs'))
