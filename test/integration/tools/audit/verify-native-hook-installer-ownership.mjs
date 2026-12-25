import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildRoots, compilerDependencies, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const { WorkerX86BuildRoot, WorkerX64BuildRoot } = buildRoots(['WorkerX86BuildRoot', 'WorkerX64BuildRoot']);
function check(text) {
    assert(/src\/common\/native-hook\/installer_interface\.h/i.test(text) && !/src\/nthook-dll\/hook\.h/i.test(text),
        'Private installer header reached worker');
}
for (const [root, source, product] of [
    [WorkerX86BuildRoot, 'src/ntvdm-exe/win32/command_process_compat.c', 'ntvdm.exe'],
    [WorkerX64BuildRoot, 'src/ntvwm-exe/execution.c', 'ntvwm.exe']
]) {
    const graphText = fs.readFileSync(path.join(root, 'build.ninja'), 'utf8').replaceAll('\\', '/');
    const link = graphText.split(/\r?\n/).find(line => line.toLowerCase().startsWith('build ' + product));
    assert(/common-native-hook-installer\.lib/i.test(link ?? '') && !/src\/nthook-dll\/installer\.cpp/i.test(graphText),
        'Installer not shared for ' + product);
    const dependencies = compilerDependencies(root, readGraph(root), product, source);
    check(dependencies);
    assert.throws(() => check(dependencies + '\nsrc/nthook-dll/hook.h'), /Private installer header/);
}
console.log('PASS both worker installer ownership and private-header negative controls');
