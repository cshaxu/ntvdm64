import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildRoots, graphNodes, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const repo = fileURLToPath(new URL('../../../../', import.meta.url));
const { BuildRoot, Hook64BuildRoot, NativeBuildRoot } = buildRoots(['BuildRoot'], ['Hook64BuildRoot', 'NativeBuildRoot']);
const workerPreset = path.dirname(BuildRoot);
const native = NativeBuildRoot ?? path.join(path.dirname(workerPreset), 'msvc-x64-release');

function check(graph, target) {
    const nodes = graphNodes(graph, target);
    for (const node of nodes) assert(!/(^|\/)src\/ntsrv-exe\//i.test(node), target + ' depends on NTSRV-private source: ' + node);
    const count = nodes.filter(node => /\.(?:c|cpp|cxx|asm)$/i.test(node)).length;
    assert(count, 'No source providers reached: ' + target);
    return count;
}

for (const [root, target] of [
    [BuildRoot, 'ntvdm.exe'], [BuildRoot, 'nthook32.dll'],
    [path.join(workerPreset, 'wow32'), 'wow32.dll'],
    [path.join(native, 'launcher'), 'run16.exe'], [path.join(native, 'frontend'), 'ntcon.exe'],
    [path.join(native, 'worker'), 'ntvwm.exe'], [path.join(native, 'monitor'), 'ntmon.exe'],
    [Hook64BuildRoot ?? path.join(native, 'hook'), 'nthook64.dll']
]) {
    const graph = readGraph(root);
    console.log('PASS ' + target + ' sources=' + check(graph, target));
    const altered = new Map(graph);
    altered.set(target, [...graph.get(target), 'injected-private.obj']);
    altered.set('injected-private.obj', ['O:/repo/src/ntsrv-exe/private.c']);
    assert.throws(() => check(altered, target), /NTSRV-private source/);
}
for (const owner of ['lib', 'kvm', 'lib-win32', 'common', 'frontend-base', 'worker-base', 'run16-exe',
    'ntcon-exe', 'ntvdm-exe', 'ntvwm-exe', 'ntmon-exe', 'nthook-dll', 'wow32-dll', 'vdmredir-dll']) {
    for (const entry of fs.readdirSync(path.join(repo, 'src', owner), { recursive: true, withFileTypes: true })) {
        if (!entry.isFile() || !/\.(?:c|h|cpp)$/i.test(entry.name)) continue;
        const file = path.join(entry.parentPath, entry.name);
        assert(!/#include\s*[<"]ntsrv-exe\//i.test(fs.readFileSync(file, 'utf8')), 'NTSRV-private include in ' + file);
    }
}
console.log('PASS BaseSrv source ownership and eight negative controls');
