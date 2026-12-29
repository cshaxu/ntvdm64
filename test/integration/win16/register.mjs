import path from 'node:path';
import assert from 'node:assert/strict';
import { runDesktop } from './desktop.mjs';
import { buildFixture } from '../../support/fixture-process.mjs';

export function prepare(wants, graph) {
    if (wants('win16-desktop')) graph('x64', 'monitor', 'monitor-rpc-test.exe', 'monitor-session-test.exe');
}

export function register({ setupGate, node, join, report, integration, sourceArgs, sourceRuntime, observer, WindowObserver, insideBuild, options, prepareTask, wants, build, systemFile }) {
    setupGate('win16-desktop', lease => join([
        runDesktop(lease, sourceRuntime, observer, WindowObserver, insideBuild(options.MonitorRpc), report('win16-desktop')),
        lease(() => node(integration + 'win16/interop.mjs', [
                ...sourceArgs, '--output-root', report('win16-interop')
        ]), 'win16-interop')
    ]), {group: true});
    // Admit paired workloads before single-slot work can fragment the tier tail.
    const widths = { media: 2, messages: 1, documents: 1, controls: 1, lfn: 2, idle: 2 };
    for (const [kind, width] of Object.entries(widths).sort((a,b) => b[1] - a[1])) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        const dependsOn = [];
        if (kind === 'controls') {
            dependsOn.push(prepareTask('L2', 'prepare-win16-ole', async () => {
                const provider = path.join(build, '.ninja/msvc-x86-release/wow32');
                const result = await buildFixture(['x86', 'win16-ole-peer', provider],
                    { stdout: report('prepare-win16-ole.log') });
                assert.equal(result.exit, 0, 'WOW32 OLE peer build failed');
            }));
        }
        const script = kind === 'media' || kind === 'lfn' ? 'files' : 'messages';
        const verify = (mode = kind) => node(integration + 'win16/' + script + '.mjs', [
            ...sourceArgs, '--output-root', report('win16-' + mode), '--case', mode,
            ...(kind === 'documents' ? ['--windows-root', systemFile('31', '')] : []),
            ...(kind === 'messages' ? ['--ddeml-image', systemFile('31', 'SYSTEM/DDEML.DLL')] : [])
        ]);
        if (kind === 'media') {
            // Provider identity needs a fresh process. No dependency on playback.
            setupGate(name, lease => join([
                lease(() => verify()),
                lease(() => verify('providers'), 'win16-providers')
            ]), { group: true });
        } else setupGate(name, () => verify(), { width, dependsOn });
    }
}
