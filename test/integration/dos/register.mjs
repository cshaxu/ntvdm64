import { checkTools } from '../../support/tool-catalog.mjs';
import path from 'node:path';
import fs from 'node:fs';
import { verifyTools } from './tools.mjs';
import { projectTerminal } from './terminals.mjs';
import { checkPair } from './user-shell.mjs';

export function media(wants) {
    return wants('dos-shell') ? ['DOS'] : [];
}

export function prepare(wants, graph) {
    graph('x64', 'monitor', 'monitor-rpc-test.exe');
    graph('x86', 'worker', 'native-gui-startup-probe.exe', 'broker-frontend-bootstrap-test.exe');
    graph('x64', 'frontend', 'native-vt-fidelity.exe');
    graph('x64', 'worker', 'ntvwm-presentation-test.exe');
}

export function register({ setupGate, node, join, report, integration, sourceArgs, observer, insideBuild, options }) {
    // Overlap the file transactions with the two live guest desktops.
    // These are ready-queue weights, never dependencies between cases.
    const priority = {pair: -5, transaction: -4, session: -3, deadline: -2, lifecycle: -1};
    setupGate('basic-tools', async lease => {
        await join([checkTools(lease, priority, join), lease(verifyTools, 'tool-cli')]);
    }, {group: true});
    setupGate('dos-shell', async lease => {
        const out = report('dos-shell');
        fs.mkdirSync(out);
        // Each shell owns a private work directory, job and ID.
        const starts = {};
        const surface = async name => {
            starts[name] = await node(integration + 'dos/user-shell.mjs', [
                ...sourceArgs, '--surface', name, '--output-root', path.join(out, name)
            ]);
        };
        // Overlap is the assertion. Independent leases can serialize under a cold L0.
        // Reserve both peers atomically, then lend the first retired slot back.
        // Multi-stage shell sessions compete before independent tool commands.
        const {session} = priority;
        await join([lease(release => {
            let returned = false;
            return join(['console', 'window'].map(name => surface(name).finally(() => {
                if (!returned) { returned = true; release(); }
            })));
        }, 'dos-pair', 2, null, priority.pair),
            lease(() => node(integration + 'dos/user-shell.mjs', [
                ...sourceArgs, '--surface', 'native', '--output-root', path.join(out, 'native'),
                '--monitor', insideBuild(options.MonitorRpc)
            ]), 'dos-native', 1, undefined, session),
            lease(() => node(integration + 'dos/terminals.mjs', [
                ...sourceArgs, '--output-root', path.join(out, 'bridge'),
                '--full-deadlines', options.FullDeadlines ?? '0'
            ]), 'dos-bridge', 1, null, session),
            ...['vt', 'presentation', 'return'].map(name =>
                lease(() => projectTerminal(observer, out, name), 'dos-' + name, 1, null))]);
        checkPair(starts);
    }, { group: true });
}
