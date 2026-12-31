import assert from 'node:assert/strict';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';

export function media(wants) {
    return ['win16-desktop', 'win16-documents', 'win16-messages'].some(name => wants(name)) ? ['WIN31'] : [];
}

export function prepare(wants, graph) {
    if (wants('win16-desktop')) graph('x64', 'monitor', 'monitor-rpc-test.exe', 'monitor-session-test.exe');
}

export function register({ productManifest, setupGate, node, join, report, integration, sourceArgs, WindowObserver, insideBuild, options, wants }) {
    if (wants('win16-controls')) {
        const provider = path.join(repo, 'build/.ninja/msvc-x86-release/wow32/wow32.dll');
        const admitted = productManifest.published.find(row => row.name.toLowerCase() === 'wow32.dll');
        assert.equal(hashFile(provider), admitted.sha256, 'WOW32 provider differs from the admitted runtime');
    }
    setupGate('win16-desktop', lease => join([
        lease(() => node(integration + 'win16/desktop.mjs', [
            ...sourceArgs, '--window-observer', WindowObserver, '--monitor', insideBuild(options.MonitorRpc),
            '--output-root', report('win16-desktop')
        ], { ownDesktop: true }), 'win16-recovery'),
        lease(() => node(integration + 'win16/interop.mjs', sourceArgs), 'win16-interop')
    ]), {group: true});
    for (const kind of ['controls', 'messages', 'media', 'documents', 'lfn', 'idle']) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        setupGate(name, () => node(integration + 'win16/session.mjs', [
            ...sourceArgs, '--output-root', report(name), '--case', kind
        ], { ownDesktop: ['documents', 'controls', 'messages'].includes(kind) }));
    }
}
