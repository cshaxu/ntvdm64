from pathlib import Path
import subprocess,re
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
d=Path('pass5').resolve()
video=xp/'softpc.new/base/video/gfx_updt.c'
b=video.read_text()
def repl(m):
 x=m[0]
 dst,src,count=('tmpcopy','tmpvram','count') if 'tmpcopy' in x else ('to','from','dwords_to_compare')
 if 'movsd' in x:return f'memcpy({dst},{src},(size_t){count}*4);'
 assert 'cmpsd' in x
 return f'{count}=whp_repe_remaining({dst},{src},{count});'
b,n=re.subn(r'_asm\s*\{[^}]*\}',repl,b)
assert n==9
b='''#include <string.h>
static unsigned whp_repe_remaining(const void *dst,const void *src,unsigned n) {
    const unsigned char *a=dst,*b=src;
    while(n) {
        --n;
        if(memcmp(a,b,4)) break;
        a+=4;b+=4;
    }
    return n;
}
'''+b
(d/video.name).write_text(b)
flags=Path('xp64/softpc.new/base/video/group.rsp').read_text().splitlines()[0]
(d/'video.rsp').write_text(flags+' /O2\ngfx_updt.c\n')
with (d/'video.log').open('w') as log:subprocess.run(['cl','@video.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT,check=True)
