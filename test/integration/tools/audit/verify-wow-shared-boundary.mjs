import assert from 'node:assert/strict';
import { buildRoots, compilerDependencies, graphSources, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const { WowBuildRoot } = buildRoots(['WowBuildRoot']);
const graph = readGraph(WowBuildRoot);
const sources = graphSources(graph, 'wow32.dll').filter(source => /\/src\/(?:mvdm-host\/wow32|wow32-dll)\/.+\.c$/i.test(source));
assert(sources.length >= 70, 'Too few selected WOW sources: ' + sources.length);
const forbidden = [
    'ntvdm-exe/session/session.h', 'compat/include/guest_memory_lease.h',
    'ntvdm-exe/softpc/include/mvdm_softpc_firmware.h',
    'ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h',
    'compat/include/mvdm_softpc_wow_page_domain.h', 'ntvdm-exe/wow/include/wow_gdi_alias.h',
    'ntvdm-exe/wow/include/wow_user_runtime.h', 'compat/wow/wow_user_session_binding_interface.h',
    'ntvdm-exe/softpc/include/mvdm_shadow_registry.h'
];
function check(dependencies) {
    for (const header of forbidden) assert(!dependencies.includes(header), 'Private WOW dependency: ' + header);
    assert(!/src\/ntvdm-exe\//i.test(dependencies), 'Unexpected NTVDM private dependency');
}
for (const source of sources) {
    const relative = source.slice(source.toLowerCase().indexOf('/src/') + 1);
    check(compilerDependencies(WowBuildRoot, graph, 'wow32.dll', relative));
}
for (const header of forbidden) assert.throws(() => check(header), /Private WOW dependency/);
console.log('PASS ' + sources.length + ' selected WOW compiler sources and ' + forbidden.length + ' private-header negative controls');
