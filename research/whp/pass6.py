from pathlib import Path
import re,subprocess
xp=Path('O:/repos.external/winxpscodes/Source/XPSP1/NT/base/mvdm')
i=xp/'v86/monitor/i386'
d=Path('pass6').resolve()
d.mkdir(exist_ok=True)
(d/'vdm.h').write_text('#include "../../../src/compat/xp-abi/vdm.h"\n')
vint=(xp/'inc/vint.h').read_text().replace('((PULONG)FIXED_NTVDMSTATE_LINEAR)','((PULONG)whp_vdm_state)')
(d/'vint.h').write_text(vint)
(d/'nt_mon.h').write_text((xp/'softpc.new/host/inc/nt_mon.h').read_text().replace('typedef BOOL boolean;', ''))
(d/'monitorp.h').write_text((i/'monitorp.h').read_text().replace('extern CONTEXT InitialContext','extern WOW64_CONTEXT InitialContext'))
src=Path('monitor.c').read_text().replace('CONTEXT InitialContext','WOW64_CONTEXT InitialContext').replace('NtGetContextThread(', 'whp_initial_context(').replace('CONTEXT_FULL','WOW64_CONTEXT_FULL').replace('CONTEXT_FLOATING_POINT','WOW64_CONTEXT_FLOATING_POINT').replace('CONTEXT_DEBUG_REGISTERS','WOW64_CONTEXT_DEBUG_REGISTERS')
src=src[:src.index('extern PVOID NTVDMpLockPrefixTable;')]+src[src.index('// Bop dispatch table'):]
(d/'monitor.c').write_text(src)
(d/'defs.h').write_text('''#include <float.h>
#define NtCurrentThread GetCurrentThread
typedef WOW64_CONTEXT *PX86CONTEXT;
#define VDM_NUMBER_OF_LPT 3
#define VDM_INT_HARDWARE 1
#define VDM_INT_TIMER 2
#define VDM_INTERRUPT_PENDING 3
#define PM_CLI_CONTROL_CHECK 2
#define PM_CLI_CONTROL_SET 3
#define VdmFeatures ((VDMSERVICECLASS)4)
#define VdmPrinterDirectIoClose ((VDMSERVICECLASS)8)
#define VdmPrinterInitialize ((VDMSERVICECLASS)9)
#define _load_config_used whp_legacy_config
NTSTATUS whp_initial_context(HANDLE,WOW64_CONTEXT *);
''')
flags=Path('xp64/v86/monitor/i386/group.rsp').read_text().splitlines()[0]
flags='/I. '+flags+' /FIdefs.h'
(d/'mon.rsp').write_text(flags+'\nmonitor.c\n')
with (d/'mon.log').open('w') as log:subprocess.run(['cl','@mon.rsp'],cwd=d,stdout=log,stderr=subprocess.STDOUT)
