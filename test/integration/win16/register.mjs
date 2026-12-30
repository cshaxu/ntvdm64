export function media(wants) {
    return ['win16-desktop', 'win16-documents', 'win16-messages'].some(name => wants(name)) ? ['WIN31'] : [];
}

export function prepare(wants, graph) {
    if (wants('win16-desktop')) graph('x64', 'monitor', 'monitor-rpc-test.exe', 'monitor-session-test.exe');
}

// A child can return spare capacity only after a peer actually exits.
// The final slot remains owned through cleanup, including failure paths.
function progress(releaseSlot) {
    let partial = '';
    return { onOutput(chunk) {
        const rows = (partial + chunk).split(/\r?\n/);
        partial = rows.pop();
        for (const row of rows) if (row === 'slot-released') releaseSlot();
    } };
}

export function register({ setupGate, node, join, report, integration, sourceArgs, WindowObserver, insideBuild, options, wants }) {
    setupGate('win16-desktop', lease => join([
        lease(releaseSlot => node(integration + 'win16/desktop.mjs', [
            ...sourceArgs, '--window-observer', WindowObserver, '--monitor', insideBuild(options.MonitorRpc),
            '--output-root', report('win16-desktop')
        ], progress(releaseSlot)), 'win16-recovery', 3),
        lease(() => node(integration + 'win16/interop.mjs', sourceArgs), 'win16-interop')
    ]), {group: true});
    // A pair owns two slots briefly. Let longer single-slot workflows
    // take free capacity before reserving it for a short rendezvous.
    const widths = { media: 1, messages: 1, documents: 1, controls: 1, lfn: 2, idle: 2 };
    for (const [kind, width] of Object.entries(widths)) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        const script = kind === 'media' || kind === 'lfn' ? 'files' : 'messages';
        const verify = (mode = kind, hooks) => node(integration + 'win16/' + script + '.mjs', [
            ...sourceArgs, '--output-root', report('win16-' + mode), '--case', mode
        ], hooks);
        if (kind === 'media') {
            // Provider identity needs a fresh process. No dependency on playback.
            setupGate(name, lease => join([
                lease(() => verify()),
                lease(() => verify('providers'), 'win16-providers')
            ]), { group: true });
        } else if (width > 1) {
            setupGate(name, lease => lease(releaseSlot => verify(kind, progress(releaseSlot)), name, width, undefined, width - 1), { group: true });
        } else setupGate(name, () => verify());
    }
}
