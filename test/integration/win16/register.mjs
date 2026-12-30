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

export function register({ setupGate, node, join, report, integration, sourceArgs, WindowObserver, insideBuild, options, wants }) {
    // Brief pairs release capacity early. Rank other groups by slot
    // demand, leaving short independent probes to fill remaining gaps.
    const pair = -2, recovery = -1, shortProbe = 1;
    setupGate('win16-desktop', lease => join([
        lease(releaseSlot => node(integration + 'win16/desktop.mjs', [
            ...sourceArgs, '--window-observer', WindowObserver, '--monitor', insideBuild(options.MonitorRpc),
            '--output-root', report('win16-desktop')
        ], progress(releaseSlot)), 'win16-recovery', 3, undefined, recovery),
        lease(() => node(integration + 'win16/interop.mjs', sourceArgs), 'win16-interop', 1, undefined, shortProbe)
    ]), {group: true});
    const widths = { controls: 1, media: 1, messages: 1, documents: 1, idle: 2, lfn: 2 };
    for (const [kind, width] of Object.entries(widths)) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        const verify = hooks => node(integration + 'win16/session.mjs', [
            ...sourceArgs, '--output-root', report(name), '--case', kind
        ], { ...hooks, ownDesktop: kind === 'documents' || kind === 'controls' });
        if (width > 1) {
            setupGate(name, lease => lease(releaseSlot => verify(progress(releaseSlot)), name, width, undefined, pair), { group: true });
        } else setupGate(name, () => verify());
    }
}
