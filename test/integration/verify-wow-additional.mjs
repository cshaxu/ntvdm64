import assert from 'node:assert/strict';
import path from 'node:path';
import { probeTools } from './observation/win16-inputs.mjs';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const { PackageRoot, Observer, BuildRoot, WindowsRoot, ProviderBuildRoot, Lane } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot', 'WindowsRoot', 'ProviderBuildRoot', 'Lane']);
assert(['ui', 'services'].includes(Lane));
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const plan = [];
function schedule(name, script, args = [], outputOption = '--build-root') {
    plan.push({ name, script, args, outputOption });
}

schedule('directory', 'win16-directory-probe');
schedule('gdi', 'wow-output-contracts');
schedule('print-dialog', 'win16-printdlg', ['--case', 'all']);
for (const mode of ['AttachFailure', 'MissingInit'])
    schedule(mode, 'wow-host-attach-failure', ['--failure-mode', mode, '--provider-build-root', ProviderBuildRoot]);
schedule('tabstop', 'wow-edit-tabstop-guest', [
    '--wow-map', path.join(ProviderBuildRoot, 'wow32.dll.map'),
    '--wow-dll', path.join(ProviderBuildRoot, 'wow32.dll')
], '--output-root');
for (const name of ['dc', 'dialog', 'common-dialog'])
    schedule(name, 'win16-guest-contracts', ['--case', name]);
for (const name of ['discovery', 'normal', 'mismatch'])
    schedule('boundary-' + name, 'win16-boundary-probes', ['--case', name]);
for (const name of ['Fixed', 'Completion', 'Cancel', 'TaskLoss', 'AsyncSelect', 'AsyncSelectTaskLoss', 'ToolHelp'])
    schedule(name, 'win16-service-probes', ['--case', name]);
for (const mode of ['user-timer', 'load-only', 'mci-ole', 'ole-server', 'no-timer', 'app-local-mmsystem'])
    schedule(mode, 'win16-multimedia-timer-probe', ['--' + mode, '1']);
for (const name of ['shell', 'word', 'caret', 'keyboard'])
    schedule(name, 'win16-shell-hook-probe', ['--case', name]);
schedule('hook-cleanup', 'win16-shell-hook-probe', ['--case', 'hook', '--leave-hook-installed']);
schedule('sol', 'wow-app-interaction', ['--case', 'sol']);
for (const mode of ['notepad', 'progman', 'winmine', 'calc-arithmetic', 'write']) {
    const source = ['winmine', 'write'].includes(mode) ? PackageRoot : WindowsRoot;
    schedule(mode, 'wow-app-interaction', [
        '--case', 'dialog', '--mode', mode, '--guest', path.join(source, mode.split('-')[0] + '.EXE'),
        ...(mode === 'calc-arithmetic' ? ['--rounds', '2'] : [])
    ]);
}
schedule('write-lifecycle', 'wow-write-lifecycle');
for (const name of ['cbt', 'dialog', 'shared', 'separate'])
    schedule('idle-' + name, 'wow-idle-shared', ['--case', name]);

// Each child owns its instance, runtime slot, desktop and receipts. Keep UI
// probes serial, overlap independent timer, service and idle witnesses only.
const services = new Set(['win16-service-probes', 'win16-multimedia-timer-probe', 'wow-idle-shared']);
const rows = [];
let tools;
try {
    for (const { name, script, args, outputOption } of plan) {
        if (services.has(script) !== (Lane === 'services')) continue;
        const stdout = path.join(out, name + '.log');
        if (script === 'win16-shell-hook-probe' || script === 'win16-multimedia-timer-probe')
            args.push('--lane-tools', tools ??= JSON.stringify(probeTools()));
        const result = await runOwned(process.execPath, [
            path.join(repo, 'test/integration/verify-' + script + '.mjs'),
            '--package-root', PackageRoot, '--observer', Observer, outputOption, path.join(out, name), ...args
        ], { stdout, timeout: 450000 });
        rows.push({ name, ...result });
        assert.equal(result.exit, 0, name + ' failed, see ' + stdout);
        console.log('PASS WOW ' + name);
    }
} finally {
    writeJson(path.join(out, 'results.json'), rows);
}
