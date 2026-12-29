import path from 'node:path';
import fs from 'node:fs';
import { projectTerminal } from './terminals.mjs';
import { runNative, checkPair } from './user-shell.mjs';

export function prepare(wants, graph) {
    graph('x64', 'monitor', 'monitor-rpc-test.exe');
    graph('x86', 'worker', 'native-gui-startup-probe.exe', 'frontend-gui-boundary-test.exe', 'broker-frontend-bootstrap-test.exe');
    graph('x64', 'frontend', 'native-vt-fidelity.exe');
    graph('x64', 'worker', 'ntvwm-presentation-test.exe');
}

export function register({ setupGate, control, node, join, report, integration, sourceArgs, observer, insideBuild, options }) {
    setupGate('dos-shell', async lease => {
        const out = report('dos-shell');
        fs.mkdirSync(out);
        // Each surface owns its stage and ID. Only Window consumes playback.
        const surface = name => lease(() => node(integration + 'dos/user-shell.mjs', [
            ...sourceArgs, '--surface', name, '--output-root', path.join(out, name)
        ]), 'dos-' + name, 1, null);
        await join([surface('console'), surface('window'),
            lease(() => control((root, bin, retire) =>
                runNative(root, bin, observer, out, retire, insideBuild(options.MonitorRpc))), 'dos-native'),
            lease(() => node(integration + 'dos/terminals.mjs', [
                ...sourceArgs, '--output-root', path.join(out, 'bridge'),
                '--full-deadlines', options.FullDeadlines ?? '0'
            ]), 'dos-bridge', 1, null),
            ...['vt', 'presentation', 'return'].map(name =>
                lease(() => projectTerminal(observer, out, name), 'dos-' + name, 1, null))]);
        checkPair(out);
    }, { group: true });
}
