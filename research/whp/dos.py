from pathlib import Path
import subprocess
p=Path('pass16')
(p/'hbt.c').write_text((p/'nt_timer.c').read_text().replace('dwRet = Win32_host_timer();','{extern int compat_worker_monitor_bind_current_thread(void); if(!compat_worker_monitor_bind_current_thread()) return ERROR_INVALID_STATE;}\n      dwRet = Win32_host_timer();'))
(p/'hbt.rsp').write_text((p/'group.rsp').read_text().splitlines()[0]+'\nhbt.c')
subprocess.run(['cl','@hbt.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp').read_text()
for a,b in [('linktest/boot',r'outer\505_mvdm_standalone_worker'),('linktest/main',r'pass12\main'),('linktest/config',r'pass15\config'),('linktest/ntvdm',r'pass7\softpc.new\obj.vdm\ntvdm'),('linktest/nt_hosts',r'pass17\nt_hosts'),('linktest/nt_reset',r'pass16\nt_reset'),('linktest/nt_msscs',r'pass16\nt_msscs'),('tcmdconf',r'addr\cmdconf'),('tcmddisp','cmddisp'),('timer2','hbt'),('mouse2','mouse_io'),('tracemon','monitor'),('tracecpu','whp_cpu')]:
 r=r.replace(a+'.obj',b+'.obj')
Path('linktest/dos.rsp').write_text(r.replace('/map:linktest/boot.map /out:linktest/trace.exe','/map:linktest/dos.map /out:linktest/ntvdm.exe'))
subprocess.run(['link.exe','@linktest/dos.rsp'],check=True)
