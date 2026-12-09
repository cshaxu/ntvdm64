import assert from 'node:assert/strict';
import { buildRoots, compilerDependencies, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const { WorkerBuildRoot, WowBuildRoot } = buildRoots(['WorkerBuildRoot', 'WowBuildRoot']);
const shared = 'src/compat/include/guest_memory_access.h';
const wowPrivate = ['src/compat/include/guest_memory_lease.h', 'src/ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h'];
const redirPrivate = ['src/ntvdm-exe/redir/include/mvdm_redirector_worker_copy.h', 'src/common/guest-memory/redirector.h'];
const wow = compilerDependencies(WowBuildRoot, readGraph(WowBuildRoot), 'wow32.dll', 'src/compat/wow_callback_frame_lease.c');
const redir = compilerDependencies(WorkerBuildRoot, readGraph(WorkerBuildRoot), 'VDMREDIR.dll', 'src/compat/mvdm_redirector_guest_copy.c');

function check(text, privateHeaders) {
    assert(text.includes(shared), 'Missing shared contract: ' + shared);
    for (const header of privateHeaders) assert(!text.includes(header), 'Private guest-memory contract leaked: ' + header);
}

check(wow, wowPrivate);
check(redir, redirPrivate);
for (const [text, header] of [[wow, wowPrivate[0]], ...redirPrivate.map(header => [redir, header])]) {
    assert.throws(() => check(text + '\n' + header, [header]), /Private guest-memory contract leaked/);
}
console.log('PASS shared guest-memory compiler dependencies and three forbidden-header negative controls');
