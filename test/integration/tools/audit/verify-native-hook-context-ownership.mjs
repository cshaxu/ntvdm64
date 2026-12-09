import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildRoots, compilerDependencies, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const { LauncherBuildRoot } = buildRoots(['LauncherBuildRoot']);
const graphText = fs.readFileSync(path.join(LauncherBuildRoot, 'build.ninja'), 'utf8').replaceAll('\\', '/');
assert(/src\/common\/native-hook\/context\.c/i.test(graphText) &&
    !/src\/nthook-dll\/context\.cpp/i.test(graphText), 'Launcher context provider is not common-owned');
const line = /^build run16\.exe[^\r\n]*/im.exec(graphText)?.[0] ?? '';
assert(/common-native-hook-context\.lib/i.test(line), 'Launcher does not select the shared context archive');
const dependencies = compilerDependencies(LauncherBuildRoot, readGraph(LauncherBuildRoot), 'run16.exe', 'src/run16-exe/frontend_scope.c');
function check(value) {
    assert(/src\/common\/native-hook\/context\.h/i.test(value) && !/src\/nthook-dll\/hook\.h/i.test(value),
        'Private NTHook context reached launcher');
}
check(dependencies);
assert.throws(() => check(dependencies + '\nsrc/nthook-dll/hook.h'), /Private NTHook context/);
console.log('PASS launcher shared context ownership and private-header negative control');
