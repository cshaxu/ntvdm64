import assert from 'node:assert/strict';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { gateProgress } from '../../support/gate-budget.mjs';

export function media(wants) {
    return ['win16-desktop', 'win16-documents', 'win16-messages'].some(name => wants(name)) ? ['WIN31'] : [];
}

export function prepare(wants, graph) {
    if (wants('win16-desktop')) graph('x64', 'monitor', 'monitor-rpc-test.exe', 'monitor-session-test.exe');
}

// A child can return spare capacity only after a peer actually exits.
// The final slot remains owned through cleanup, including failure paths.
const progress = releaseSlot => gateProgress('slot-released', releaseSlot);

export function register({ productManifest, setupGate, node, join, report, integration, sourceArgs, WindowObserver, insideBuild, options, wants }) {
    if (wants('win16-controls')) {
        const provider = path.join(repo, 'build/.ninja/msvc-x86-release/wow32/wow32.dll');
        const admitted = productManifest.published.find(row => row.name.toLowerCase() === 'wow32.dll');
        assert.equal(hashFile(provider), admitted.sha256, 'WOW32 provider differs from the admitted runtime');
    }
    setupGate('win16-desktop', lease => join([
        lease(releaseSlot => node(integration + 'win16/desktop.mjs', [
            ...sourceArgs, '--window-observer', WindowObserver, '--monitor', insideBuild(options.MonitorRpc),
            '--output-root', report('win16-desktop')
        ], progress(releaseSlot)), 'win16-recovery', 3),
        lease(() => node(integration + 'win16/interop.mjs', sourceArgs), 'win16-interop')
    ]), {group: true});
    const widths = { controls: 1, messages: 1, media: 1, documents: 1, lfn: 2, idle: 2 };
    for (const [kind, width] of Object.entries(widths)) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        const verify = hooks => node(integration + 'win16/session.mjs', [
            ...sourceArgs, '--output-root', report(name), '--case', kind
        ], { ...hooks, ownDesktop: ['documents', 'controls', 'messages'].includes(kind) });
        if (width > 1) {
            setupGate(name, lease => lease(releaseSlot => verify(progress(releaseSlot)), name, width), { group: true });
        } else setupGate(name, () => verify());
    }
}
