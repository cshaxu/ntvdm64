import { winpathChecks } from './winpath.mjs';
import assert from 'node:assert/strict';
import { guestMedia } from '../../support/test-media.mjs';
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
    if (!wants('dos-shell')) return;
    graph('x64', 'monitor', 'monitor-rpc-test.exe');
    graph('x86', 'worker', 'native-gui-startup-probe.exe', 'broker-frontend-bootstrap-test.exe');
    graph('x64', 'frontend', 'native-vt-fidelity.exe');
    graph('x64', 'worker', 'ntvwm-presentation-test.exe');
}

export function register({ setupGate, release, node, join, report, integration, sourceArgs, observer, insideBuild, options, sourceRuntime }) {
    setupGate('basic-tools', async lease => {
        assert(fs.existsSync(path.join(sourceRuntime, 'system32/COMMAND.COM')));
        for (const {path:file} of guestMedia.test_files)
            assert(!fs.existsSync(path.join(sourceRuntime, file.slice(file.indexOf('/') + 1))), file);
        await join([checkTools(lease, join), ...winpathChecks(path.join(release, 'addon.tools'), lease),
            lease(verifyTools, 'tool-cli')]);
    }, {group: true});
    setupGate('dos-shell', async lease => {
        const out = report('dos-shell');
        fs.mkdirSync(out);
        // Each shell owns a private work directory, job and ID.
        const starts = {};
        const surface = async name => {
            starts[name] = await node(integration + 'dos/user-shell.mjs', [
                ...sourceArgs, '--surface', name
            ]);
        };
        // Both shells are participants in one simultaneous-prompt assertion.
        await join([lease(() => join(['console', 'window'].map(surface)), 'dos-pair', null),
            lease(() => node(integration + 'dos/user-shell.mjs', [
                ...sourceArgs, '--surface', 'native',
                '--monitor', insideBuild(options.MonitorRpc)
            ]), 'dos-native'),
            lease(() => node(integration + 'dos/terminals.mjs', [
                ...sourceArgs, '--output-root', path.join(out, 'bridge'),
                '--full-deadlines', options.FullDeadlines ?? '0'
            ]), 'dos-bridge', null),
            lease(() => node(integration + 'dos/user-shell.mjs', [
                ...sourceArgs, '--surface', 'streams'
            ]), 'dos-streams', null),
            ...['vt', 'presentation', 'return'].map(name =>
                lease(() => projectTerminal(observer, out, name), 'dos-' + name, null))]);
        checkPair(starts);
    }, { group: true,
        // A stale directory from an older installation must not prevent COMMAND from starting.
        profile: ['ntvdm64.ini', '[Drives]\r\nC=' + path.join(sourceRuntime, 'removed') + '\r\n']
    });
}
