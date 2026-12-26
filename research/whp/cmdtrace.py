from pathlib import Path
import subprocess
p=Path('pass3/dos/command')
s=(p/'group.rsp').read_text().splitlines()
for name in ['cmdconf','cmddisp']:
 src=next(Path(f) for f in s if f.endswith(name+'.c'))
 b=src.read_text().replace('TerminateVDM();','{whp_boot_trace("terminate",__LINE__); TerminateVDM();}')
 if name=='cmdconf':
  b=b.replace('RcErrorDialogBox(', 'whp_boot_trace("error",__LINE__); RcErrorDialogBox(').replace('     ExpandConfigFiles(TRUE);','     whp_boot_trace("expand",0); ExpandConfigFiles(TRUE); whp_boot_trace("expanded",0);').replace('     OemString.MaximumLength = 64;','     whp_boot_trace("dest",(ULONG_PTR)OemString.Buffer); OemString.MaximumLength = 64;')
 if name=='cmddisp':
  i=b.index('{',b.index('BOOL CmdDispatch'))
  print(b[i-60:i])
  b=b[:i+1]+'\nwhp_boot_trace("CMD",iSvc);\n'+b[i+1:]
 (p/('t'+name+'.c')).write_text('extern void whp_boot_trace(const char *,unsigned __int64);\n'+b)
 (p/'t.rsp').write_text('/I. '+s[0]+' /I"'+str(src.parent)+'"\nt'+name+'.c')
 subprocess.run(['cl','@t.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(r'command\addr\cmdconf.obj',r'command\tcmdconf.obj').replace(r'command\cmddisp.obj',r'command\tcmddisp.obj'))
subprocess.run(['link','@linktest/debug.rsp'],check=True)
