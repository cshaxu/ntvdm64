from pathlib import Path
import subprocess
p=Path('pass3/dos/command')
s=(p/'group.rsp').read_text().splitlines()
r=Path('linktest/debug.rsp')
q=r.read_text()
for f,old in [('cmdmisc','cmd64'),('cmdexec','addr/cmdexec'),('cmdredir','cmdredir')]:
 src=next(Path(k) for k in s if Path(k).name==f+'.c')
 b=((p/'cmd64.c') if f=='cmdmisc' else src).read_text()
 i=b.index('#include "cmd.h"')+len('#include "cmd.h"')
 b=b[:i]+'''
extern PREDIRCOMPLETE_INFO whp_lookup(ULONG);
extern ULONG whp_cookie(PREDIRCOMPLETE_INFO);
'''+b[i:]
 if f=='cmdredir':
  i=b.index('BOOL cmdCheckCopy')
  b=b[:i]+'''
typedef struct redirect { REDIRCOMPLETE_INFO info; ULONG cookie; struct redirect *next; } redirect;
static redirect *pending;
static ULONG serial;
static PREDIRCOMPLETE_INFO whp_alloc(void){
 redirect *r=calloc(1,sizeof *r);
 if(!r)return NULL;
 r->cookie=++serial;
 r->next=pending;pending=r;return &r->info;
}
ULONG whp_cookie(PREDIRCOMPLETE_INFO p){return p?((redirect*)p)->cookie:0;}
PREDIRCOMPLETE_INFO whp_lookup(ULONG id){
 for(redirect *r=pending;r;r=r->next)if(r->cookie==id)return &r->info;
 return NULL;
}
static void whp_free(PREDIRCOMPLETE_INFO p){
 for(redirect **r=&pending;*r;r=&(*r)->next)if(&(*r)->info==p){*r=(*r)->next;free(p);return;}
}
''' + b[i:]
  b=b.replace('malloc (sizeof (REDIRCOMPLETE_INFO))','whp_alloc()').replace('free (pRdrInfo);','whp_free(pRdrInfo);').replace('    switch (iStdHandle)', '    if (!pRdrInfo){setCF(1);return;}\n    switch (iStdHandle)')
 b=b.replace('(ULONG)pRdrInfo);','whp_cookie(pRdrInfo));').replace('(PREDIRCOMPLETE_INFO) FETCHDWORD(pCMDInfo->pRdrInfo)','whp_lookup(FETCHDWORD(pCMDInfo->pRdrInfo))').replace('(PREDIRCOMPLETE_INFO) (((ULONG)get','whp_lookup(((ULONG)get')
 (p/('r'+f+'.c')).write_text(b)
 q=q.replace(str(p/(old+'.obj')),str(p/('r'+f+'.obj')))
(p/'red.rsp').write_text('/I. '+s[0]+' /I"'+str(src.parent)+'"\nrcmdmisc.c rcmdexec.c rcmdredir.c')
subprocess.run(['cl','@red.rsp'],cwd=p,check=True)
r.write_text(q)
