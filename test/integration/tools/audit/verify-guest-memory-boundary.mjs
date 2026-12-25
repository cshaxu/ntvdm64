import assert from 'node:assert/strict';
import { buildRoots, compilerDependencies, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const { WorkerBuildRoot, WowBuildRoot } = buildRoots(['WorkerBuildRoot', 'WowBuildRoot']);
const shared = 'src/compat/include/guest_memory_access.h';
const wowForbidden = [shared, 'src/compat/include/guest_memory_lease.h', 'src/ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h'];
const redirPrivate = ['src/ntvdm-exe/redir/include/mvdm_redirector_worker_copy.h', 'src/common/guest-memory/redirector_interface.h'];
const wow = compilerDependencies(WowBuildRoot, readGraph(WowBuildRoot), 'wow32.dll', 'src/compat/wow/callback.c');
const redir = compilerDependencies(WorkerBuildRoot, readGraph(WorkerBuildRoot), 'VDMREDIR.dll', 'src/compat/redirector/redirector_copy.c');

function check(text, forbidden) {
    for (const header of forbidden) assert(!text.includes(header), 'Unexpected guest-memory dependency: ' + header);
}

assert(wow.includes('src/compat/xp-abi/wow_callback_frame_lease.h'), 'Missing WOW callback control contract');
assert(redir.includes('src/compat/include/mvdm_redirector_guest_copy.h'), 'Missing redirector copy contract');
for (const [text, forbidden] of [[wow, wowForbidden], [redir, redirPrivate]]) {
    check(text, forbidden);
    for (const header of forbidden) {
        assert.throws(() => check(text + '\n' + header, forbidden), /Unexpected guest-memory dependency/);
    }
}
console.log('PASS WOW callback control and redirector compiler dependencies with five negative controls');
