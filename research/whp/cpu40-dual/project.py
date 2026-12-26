from pathlib import Path
d=Path('build/p89').resolve()
g=Path('build/.ninja/p89launch')
p=Path('src/run16-exe/main.c').resolve()
s=p.read_text().replace('#include "admission.h"','#include "run16-exe/admission.h"')
s=s.replace('    run16_exe_launch_options opt;',r'''    if(!wcsncmp(command,L"--cpu=",6)){
        size_t n=wcscspn(command,L" \t");
        PCWSTR engine=n==9&&!wcsncmp(command+6,L"whp",3)?L"whp":
            n==12&&!wcsncmp(command+6,L"ccpu40",6)?L"ccpu":NULL;
        if(!engine)return ERROR_INVALID_PARAMETER;
        if(!SetEnvironmentVariableW(L"WHP_EXPERIMENT_CPU",engine))return GetLastError();
        command+=n;
    }
    run16_exe_launch_options opt;''').replace('[--id=N]','[--cpu=whp|ccpu40] [--id=N]')
(d/'launch.c').write_text(s)
src=(g/'build.ninja').read_text()
def esc(x):return str(x).replace(':','$:')
key=esc(p)+' | obj'
assert key in src
(g/'dual.ninja').write_text(src.replace(key,esc(d/'launch.c')+' | obj'))
