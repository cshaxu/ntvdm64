import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildRoots, graphSources, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

const repo = fileURLToPath(new URL('../../../../', import.meta.url));
const { BuildRoot, NativeBuildRoot } = buildRoots(['BuildRoot', 'NativeBuildRoot']);
const read = file => fs.readFileSync(path.resolve(repo, file), 'utf8');

function* sources(owner, recursive = true, cpp = false) {
    const root = path.join(repo, 'src', owner);
    for (const entry of fs.readdirSync(root, { recursive, withFileTypes: true })) {
        if (entry.isFile() && (cpp ? /\.(?:c|h|cpp)$/i : /\.(?:c|h)$/i).test(entry.name)) {
            yield path.join(entry.parentPath, entry.name);
        }
    }
}

function workerRole(text) {
    assert(!/#include\s*[<"](?:frontend-base\/|common\/base-srv\/frontend_client_interface\.h)/i.test(text) &&
        !/\bcommon_base_srv_client_(?:register_embedded_frontend|register_frontend_root|frontend_request|attach_frontend_request|frontend_notice|close_frontend_instance|unregister_frontend_instance)\s*\(/i.test(text),
        'Worker Base cannot compose a frontend role');
}
for (const file of sources('worker-base')) workerRole(read(file));
for (const sample of ['#include "frontend-base/service_interface.h"', '#include "common/base-srv/frontend_client_interface.h"',
    'common_base_srv_client_register_embedded_frontend(location,key,notify,changed);']) {
    assert.throws(() => workerRole(sample), /cannot compose a frontend role/);
}
assert(!/\bClient_FrontendNotice\b/i.test(read('src/common/base-srv/worker_control.c')) &&
    /\bClient_FrontendNotice\b/.test(read('src/common/base-srv/frontend_client.c')),
    'Frontend release acknowledgement belongs to frontend_client');
assert(!/^DWORD common_base_srv_client_(?:register_embedded_frontend|register_frontend_root|frontend_request|attach_frontend_request|frontend_notice|close_frontend_instance)\s*\(/im
    .test(read('src/common/base-srv/base_rpc_client_core.c')), 'Frontend role implementation belongs to frontend_client.c');
for (const owner of ['ntcon-exe', 'ntsrv-exe', 'ntvwm-exe']) {
    for (const file of sources(owner)) {
        assert(!/#include\s*[<"][^>"\r\n]*run16-exe\/[^>"]+\.h[>"]/i.test(read(file)),
            'Launcher-private header escaped ownership: ' + file);
    }
}
for (const owner of ['lib-win32', 'lib', 'kvm']) {
    for (const file of sources(owner, true, true)) {
        assert(!/#include\s*[<"](?:common|frontend-base|worker-base|ntsrv-exe|run16-exe|ntcon-exe|ntvdm-exe|ntvwm-exe|ntmon-exe|nthook-dll)\//i.test(read(file)),
            'Generic library depends on product code: ' + file);
    }
}
function privateNames(source) {
    assert(!/\b(?:run16_native_frontend|run16_console_(?:channel|frontend|video|dispatch|prepare_text)|frontend_native_keyboard|FRONTEND_NATIVE_KEY_RECORDS)(?:\b|_)|\bnative_console_frontend\.h\b/i.test(source),
        'Retired launcher/worker-owned spelling in frontend-private API');
}
for (const file of sources('ntcon-exe', false)) privateNames(read(file));
for (const spelling of ['run16_native_frontend', 'run16_console_channel', 'frontend_native_keyboard',
    'FRONTEND_NATIVE_KEY_RECORDS', 'native_console_frontend.h', 'run16_native_frontend_create']) {
    assert.throws(() => privateNames(spelling), /Retired launcher/);
}
const service = ['base_service.c', 'service_core.c', 'worker_registry.c', 'frontend_registry.c',
    'native_commands.c', 'lifecycle.c', 'management.c'].map(name => 'src/ntsrv-exe/opennt/source/' + name);
for (const file of ['src/common/protocol/service.idl', 'src/common/base-srv/base_rpc_client_core.c',
    'src/common/base-srv/frontend_client.c', 'src/common/base-srv/base_rpc_client_launch.c',
    ...service, 'src/common/base-srv/native_submit.c', 'src/common/base-srv/launcher.c', 'src/common/base-srv/vdm_launch.c']) {
    assert(!/SubmitFrontendChannel|TakeFrontendChannel/i.test(read(file)), 'Retired frontend execution entry remains: ' + file);
}
for (const file of ['src/common/protocol/frontend_protocol_interface.h', ...service, 'src/ntvwm-exe/execution.c']) {
    assert(!/native_request_completion|broker_native_completion_status|QueueNativeChannel|TakeWorkerChannel|native_request_header|native_request_reply|frontend_bootstrap_reply/i.test(read(file)),
        'Retired native/bootstrap control pipe protocol or test seam remains: ' + file);
}
const request = read('src/common/base-srv/native_submit.c') + read('src/common/base-srv/launcher.c');
assert(/common_base_srv_client_submit_native_request/i.test(request) &&
    !/CreateNamedPipe|CreateFile|native_request_transfer|WriteFile|ReadFile/i.test(request),
    'Launcher native submission must remain a service client');

const owners = new Set(['ntcon-exe', 'nthook-dll', 'ntmon-exe', 'ntsrv-exe', 'ntvdm-exe', 'ntvwm-exe',
    'run16-exe', 'vdmredir-dll', 'wow32-dll']);
function checkProduct(graph, target, owner) {
    const selected = graphSources(graph, target);
    for (const source of selected) {
        const label = target + ': ' + source;
        assert(!/\/test\//i.test(source), 'Test provider entered ' + label);
        const provider = /\/src\/([^/]+)\//i.exec(source)?.[1].toLowerCase();
        assert(!owners.has(provider) || provider === owner, 'Private provider entered ' + label);
        assert(provider !== 'worker-base' || ['ntvdm-exe', 'ntvwm-exe'].includes(owner), 'Worker provider entered ' + label);
        assert(owner === 'ntcon-exe' || (provider !== 'kvm' && !/\/src\/lib\/console-broker\//i.test(source)),
            'Frontend provider entered ' + label);
        assert(!['run16-exe', 'ntcon-exe'].includes(owner) || !/\/src\/ntvwm-exe\/native_process\.c$/i.test(source),
            'Execution provider entered ' + label);
    }
    if (owner === 'ntcon-exe') {
        for (const provider of ['kvm/window', 'kvm/console', 'kvm/session', 'lib/console-broker']) {
            assert(selected.some(source => source.toLowerCase().includes('/src/' + provider + '/')),
                'NTCON omits shared ' + provider);
        }
    }
    if (owner === 'ntvwm-exe') assert(selected.some(source => /\/src\/ntvwm-exe\/native_process\.c$/i.test(source)), 'NTVWM omits native execution provider');
    return selected.length;
}

const products = [
    [BuildRoot, 'ntvdm.exe', 'ntvdm-exe'], [BuildRoot, 'nthook32.dll', 'nthook-dll'],
    [BuildRoot, 'VDMREDIR.dll', 'vdmredir-dll'], [BuildRoot, 'VCDEX.DLL', 'mvdm-host'],
    [path.join(path.dirname(BuildRoot), 'wow32'), 'wow32.dll', 'wow32-dll'],
    ...[['launcher', 'run16.exe', 'run16-exe'], ['frontend', 'ntcon.exe', 'ntcon-exe'],
        ['worker', 'ntvwm.exe', 'ntvwm-exe'], ['monitor', 'ntmon.exe', 'ntmon-exe'],
        ['service', 'ntsrv.exe', 'ntsrv-exe'], ['hook', 'nthook64.dll', 'nthook-dll']]
        .map(([folder, target, owner]) => [path.join(NativeBuildRoot, folder), target, owner])
];
for (const [root, target, owner] of products) {
    const graph = readGraph(root);
    console.log('PASS ' + target + ' sources=' + checkProduct(graph, target, owner));
    if (target === 'wow32.dll') {
        assert(graphSources(graph, target).some(s => s.endsWith('/mvdm-host/wow32/wcall16.c')));
        assert.throws(() => checkProduct(graph, 'WOW32.dll', owner), /Test provider.*wow_callback_abort_provider\.c/);
    }
    const foreign = owner === 'ntcon-exe' ? 'run16-exe' : 'ntcon-exe';
    for (const [source, failure] of [
        ['test/integration/ntsrv/base_service_fixture.c', /Test provider/],
        ['src/' + foreign + '/private.c', /Private provider/]
    ]) {
        const altered = new Map(graph);
        altered.set(target, [...graph.get(target), 'audit-leak.lib']);
        altered.set('audit-leak.lib', ['audit-leak.obj']);
        altered.set('audit-leak.obj', ['O:/repo/' + source]);
        assert.throws(() => checkProduct(altered, target, owner), failure);
    }
}
console.log('PASS native product ownership and 22 archive-hidden contamination controls');
