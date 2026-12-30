export function media(wants) {
    return ['win16-desktop', 'win16-documents', 'win16-messages'].some(name => wants(name)) ? ['WIN31'] : [];
}

export function prepare(wants, graph) {
    if (wants('win16-desktop')) graph('x64', 'monitor', 'monitor-rpc-test.exe', 'monitor-session-test.exe');
}

export function register({ setupGate, node, join, report, integration, sourceArgs, WindowObserver, insideBuild, options, wants }) {
    setupGate('win16-desktop', lease => join([
        lease(releaseSlot => {
            let partial = '';
            return node(integration + 'win16/desktop.mjs', [
                ...sourceArgs, '--window-observer', WindowObserver, '--monitor', insideBuild(options.MonitorRpc),
                '--output-root', report('win16-desktop')
            ], { onOutput(chunk) {
                const rows = (partial + chunk).split(/\r?\n/);
                partial = rows.pop();
                for (const row of rows) if (row === 'slot-released') releaseSlot();
            } });
        }, 'win16-recovery', 3),
        lease(() => node(integration + 'win16/interop.mjs', [
                ...sourceArgs, '--output-root', report('win16-interop')
        ]), 'win16-interop')
    ]), {group: true});
    // Admit paired workloads before single-slot work can fragment the tier tail.
    const widths = { media: 2, messages: 1, documents: 1, controls: 1, lfn: 2, idle: 2 };
    for (const [kind, width] of Object.entries(widths).sort((a,b) => b[1] - a[1])) {
        const name = 'win16-' + kind;
        if (!wants(name)) continue;
        const script = kind === 'media' || kind === 'lfn' ? 'files' : 'messages';
        const verify = (mode = kind) => node(integration + 'win16/' + script + '.mjs', [
            ...sourceArgs, '--output-root', report('win16-' + mode), '--case', mode
        ]);
        if (kind === 'media') {
            // Provider identity needs a fresh process. No dependency on playback.
            setupGate(name, lease => join([
                lease(() => verify()),
                lease(() => verify('providers'), 'win16-providers')
            ]), { group: true });
        } else setupGate(name, () => verify(), { width });
    }
}
