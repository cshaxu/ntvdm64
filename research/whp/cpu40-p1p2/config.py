from pathlib import Path
import re
root=Path.cwd()
w=(root/'tools/build/worker').as_posix()
b=Path('tools/build/worker/CMakeLists.txt').read_text().replace('include(native-inputs.cmake)','').replace('$'+'{CMAKE_CURRENT_LIST_DIR}',w)
b=re.sub(r'include\(([\w./-]+\.cmake)\)',lambda m:'include("'+w+'/'+m[1]+'")',b)
b=b.replace('configure_file(run-ninja-parallel.cmd.in','configure_file("'+w+'/run-ninja-parallel.cmd.in"').replace('"../wow32/', '"'+w+'/../wow32/')
d=Path('build/c40')
(d/'CMakeLists.txt').write_text(b)
for arch in ['386','486','64']:
 g='build/.ninja/p'+arch
 flags='-DSPC486='+('OFF' if arch=='386' else 'ON')
 if arch=='64':flags+=' -DWHP_WORKER_ONLY=ON -DCMAKE_C_COMPILER=cl -DCMAKE_C_COMPILER_FORCED=TRUE -DCMAKE_SIZEOF_VOID_P=8'
 pre=Path('build/whp/gen.cmd').read_text().split('cmake -G')[0].replace('TEMP=%CD%','TEMP=%CD%\\build\\c40').replace('TMP=%CD%','TMP=%CD%\\build\\c40')
 if arch!='64':pre=pre.replace('vcvars64.bat','vcvarsamd64_x86.bat')
 (d/(arch+'.cmd')).write_text(pre+f'''cmake -G Ninja -S build/c40 -B {g} -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=OFF {flags} >build/c40/config{arch}.log 2>&1 || exit /b 1
ninja -C {g} -t commands ntvdm.exe >build/c40/commands{arch}.log || exit /b 2
ninja -C {g} -j6 -k 0 ntvdm.exe >build/c40/build{arch}.log 2>&1
''')

for f in (root/'tools/build/worker').glob('*.cmake'):
 (d/f.name).write_text('include("'+f.as_posix()+'")\n')
if not (d.parent/'SourceProjection.cmake').exists():
 (d.parent/'SourceProjection.cmake').write_text('include("../../tools/build/SourceProjection.cmake")\n')
