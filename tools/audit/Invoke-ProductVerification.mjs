import { verifyHostManifest } from '../../test/integration/observation/pe-image.mjs';
import { buildUnitTargets } from '../../test/support/unit/unit-targets.mjs';
import { gatePlan, dispatch, fixturePlan } from './gate-plan.mjs';
import { passedGates } from './retry-gates.mjs';
import assert from 'node:assert/strict';
import { includesOwner, scope } from '../../test/support/unit/layers.mjs';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { homedir } from 'node:os';
import { performance } from 'node:perf_hooks';
import { withScratchDirectory, buildEnvironment, buildFixture, buildRunnerOptions, cmdLine, fixtureReceipt, fixtureOptions, freshEvidence, hashBytes, hashFile, repo, runOwned, writeJson } from '../../test/support/fixture-process.mjs';
import { headlessRun } from '../build/headless-run.mjs';
import { packageBinaryRoot, retirePhysicalRuntimeUsers, runtimePackageUsers, verifiedPackageManifest,
    withPhysicalRuntimeStage } from '../../test/integration/observation/runtime-package.mjs';
import { defaultGuestInstallRoots } from '../../test/integration/prepare-guest-probe-copy.mjs';

const options = fixtureOptions(['RuntimeRoot', 'BuildCache', 'Observer', 'LogRoot'], [
    'Suite', 'PrepareDelivery', 'Win30InstallRoot', 'Win31InstallRoot', 'Win95InstallRoot', 'Win95ProbeRoot', 'OnlyGates',
    'GuestFixture', 'XpGuestMedia', 'Dos4gwFixtureRoot', 'Dos4gwPif', 'WindowObserver', 'TerminalObserver',
    'NativeHook64', 'NativeWorker', 'NativeFrontend', 'NativeMonitor', 'NativeLauncher', 'NativeService',
    'MonitorRpc', 'Node', 'WowBaselineRoots', 'InputPolicy', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests', 'PreviousReport'
]);
const { Suite = 'Full', Win30InstallRoot = defaultGuestInstallRoots['30'], Win31InstallRoot = defaultGuestInstallRoots['31'],
    Win95InstallRoot = defaultGuestInstallRoots['95'],
    Win95ProbeRoot, InputPolicy = 'Observed', Node = process.execPath, Dos4gwFixtureRoot = 'O:/WINNT',
    Dos4gwPif = 'O:/WINNT/DOS4GW.PIF', WindowObserver, TerminalObserver, NativeHook64 } = options;
assert(['Full', 'Product', 'Control'].includes(Suite), 'Invalid verification suite');
assert(['Observed', 'Paced'].includes(InputPolicy), 'Invalid input policy');
for (const opt of ['PrepareDelivery', 'XpGuestMedia', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests']) assert(options[opt] === undefined || /^[01]$/.test(options[opt]), opt + ' expects 0 or 1');
const skipUnits = options.SkipUnitTests === '1';
assert(!skipUnits || Suite === 'Full', 'Skipping units requires the Full integration suite');
const xp = options.XpGuestMedia ?? '0';
const fullDeadlines = options.FullDeadlines ?? '0';
const windowOwned = options.WindowOwnedConsole ?? '0';
const baselineRoots = options.WowBaselineRoots?.split(';');
const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'test/environment-requirements.json'), 'utf8'));
const requirementsByGate = manifest.gates;
const { requested, planned } = gatePlan(manifest, Suite, options.OnlyGates, skipUnits, includesOwner('compat'));
const start = performance.now();
const ms = since => Math.round(performance.now() - since);
const sourceRuntime = fs.realpathSync(options.RuntimeRoot);
const cache = fs.realpathSync(options.BuildCache);
const log = freshEvidence('LogRoot', ['--log-root', options.LogRoot]);
const report = name => path.join(log, name);
const commands = report('commands');
fs.mkdirSync(commands);
const cmd = process.env.ComSpec || 'cmd.exe';
const win = process.env.SystemRoot;
const sys = path.join(win, 'System32');
function whereApplication(file) {
    if (file.includes('/') || file.includes('\\')) return fs.realpathSync(file);
    const resolver = path.join(sys, 'where.exe');
    const results = execFileSync(resolver, [file], { encoding: 'utf8', windowsHide: true, timeout: 5000 });
    const binary = results.split(/\r?\n/).find(name => /\.exe$/i.test(name));
    assert(binary, 'Cannot locate executable: ' + file);
    return fs.realpathSync(binary);
}
const nodeExe = whereApplication(Node);
const build = fs.realpathSync(path.join(repo, 'build'));
const release = path.join(repo, 'assets/release');
const capabilities = new Map([['private-desktop', 1], ['input-desktop', 2], ['clipboard', 4], ['wave-output', 8], ['midi-output', 16]]);
const contract = { Suite, InputPolicy, WindowOwnedConsole: windowOwned === '1',
    RequestedGates: requested,
    FromLayer: scope, UnitsOmitted: skipUnits,
    PackageSha256: hashFile(path.join(sourceRuntime, 'product-system32-manifest.json')) };
const prior = options.PreviousReport;
const previous = prior && { Attempt: path.basename(path.dirname(path.dirname(prior))), Sha256: hashFile(prior) };
const retained = prior ? passedGates(JSON.parse(text(prior)), contract, previous.Attempt) : new Map();
const timings = [...retained.values()];
const schedule = dispatch(planned, retained);
const { wants } = schedule;
const needGuest = wants('Console-17', 'Window-17', 'mixed-batch-hooks');
const needVersions = wants('version-negatives');
const needMonitor = wants('rpc', 'native-gui', 'session-isolation');
const controls = [];
if (wants('rpc')) controls.push('frontend-request-client-test.exe', 'broker-frontend-bootstrap-test.exe');
if (wants('native-gui')) controls.push('native-gui-startup-probe.exe');
writeJson(report('plan.json'), { ...contract, Planned: [...planned], Retained: [...retained.keys()],
    Scheduled: [...planned].filter(name => wants(name)) });

function insideBuild(file) {
    const resolved = fs.realpathSync(file);
    const relative = path.relative(build, resolved);
    assert(relative && !relative.startsWith('..') && !path.isAbsolute(relative), 'Require a build-owned input: ' + file);
    return resolved;
}

function text(file) {
    return fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
}

let commandIndex = 0;
async function run(file, args, { env, stdout, timeout = 300000, windowsVerbatimArguments = false, supervise = false } = {}) {
    const output = stdout ?? path.join(commands, String(++commandIndex).padStart(3, '0') + '-' + path.basename(file) + '.txt');
    const command = supervise ? headlessRun(file, args, timeout) : { executable: file, args };
    const result = await runOwned(command.executable, command.args, {
        env, stdout: output, timeout: supervise ? timeout + 10000 : timeout, windowsVerbatimArguments
    });
    if (supervise && result.exit === 124) throw Error('Command deadline: ' + path.basename(file) + ' (see ' + output + ')');
    assert.equal(result.exit, 0, 'Command failed: ' + path.basename(file) + ' (see ' + output + ')');
}

async function batch(relative, args, options = {}) {
    if (relative === 'tools/build-addon.cmd' || relative === 'test/integration/setup/prepare-test-inputs.cmd')
        options = { ...options, env: { ...await buildEnvironment('x64'), ...options.env } };
    return run(cmd, ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, relative), args)], { ...options, windowsVerbatimArguments: true });
}

function node(relative, args, options) {
    const command = [path.join(repo, relative), ...args];
    // Controlled guest environments have a different PATH and must stay isolated.
    if (runner && !options?.env) return run(nodeExe, [...runner.args, ...command],
        { ...options, env: { ...process.env, ...runner.env,
            NTVDM_TEST_FIXTURES: relative.startsWith('test/integration/') ? runner.fixtures : undefined }, supervise: true });
    return run(nodeExe, command, { ...options, supervise: true });
}

async function buildTest(arch, target, ...args) {
    const output = path.join(commands, String(++commandIndex).padStart(3, '0') + '-build-' + target + '-' + arch + '.txt');
    const result = await buildFixture([arch, target, ...args], { stdout: output });
    assert.equal(result.exit, 0, 'Fixture build failed: ' + output);
}

async function preflight(requirements, file) {
    const mask = requirements.reduce((mask, key) => {
        assert(capabilities.has(key), 'Unknown test environment requirement: ' + key);
        return mask | capabilities.get(key);
    }, 0);
    const status = await runOwned(observer, ['--environment-check', String(mask), report(file)], {
        stdout: report(file + '.stdout'), timeout: 15000
    });
    if (status.exit === 42) throw Error('ENVIRONMENT_BLOCKED [' + requirements.join(',') + ']: ' + report(file));
    assert.equal(status.exit, 0, 'Environment observer failed: ' + report(file));
}

async function prepareDelivery() {
    assert.equal(insideBuild(cache), path.join(path.dirname(log), 'cache'), 'Require the delivery cache beside its log');
    const runner = await buildRunnerOptions();
    const worker = path.join(build, '.ninja/msvc-x86-release/worker');
    await batch('tools/build/bootstrap.cmd', [], { env: await buildEnvironment('x64') });
    assert(fs.existsSync(path.join(build, '.ninja/build-tools/prepare-test-inputs.cmd')), 'Guest input copier missing');
    process.env.NTVDM_TEST_INPUTS_READY = '1';
    const inputs = {};
    const groups = fixturePlan(wants, needGuest && !options.GuestFixture);
    await join(Object.entries(groups).map(async ([arch, targets]) => {
        if (!targets.length) return;
        const result = await buildUnitTargets(arch, 'fixtures', targets, report('prepare-' + arch));
        assert.equal(result.exit, 0, 'Guest fixture preparation failed: ' + arch);
        for (const target of targets) {
            const receipt = fixtureReceipt(arch, target, result);
            if (receipt) inputs[arch + '/' + target] = receipt;
        }
    }));
    if (wants('win95-startup-audio', 'win98-startup-audio', 'winme-startup-audio')) {
        const copy = await buildFixture(['x64', 'guest-tree-copy'], {stdout: report('prepare-guest-tree-copy.txt')});
        inputs['x64/guest-tree-copy'] = fixtureReceipt('x64', 'guest-tree-copy', copy);
    }
    writeJson(report('fixtures.json'), inputs);
    runner.fixtures = JSON.stringify(inputs);
    if (controls.length) await buildTest('x86', 'win101-control-fixtures', worker);
    if (needMonitor) await buildTest('x64', 'monitor-rpc-test.exe');
    for (const file of [options.Observer, WindowObserver, TerminalObserver]) assert(fs.existsSync(file), 'Missing observer ' + file);
    for (const name of controls)
        fs.copyFileSync(path.join(worker, name), path.join(cache, name));
    return runner;
}

const runner = options.PrepareDelivery === '1' ? await prepareDelivery() : null;
const observer = fs.realpathSync(options.Observer);
let guestFixture = options.GuestFixture;
const fixtureBuilds = [];
if (needGuest && !guestFixture) {
    if (!runner) fixtureBuilds.push(buildTest('x86', 'guest-command'));
    guestFixture = path.join(build, '.ninja/fixtures-x86/guest-probes/command/G7.COM');
}
if (wants('rpc')) {
    await buildTest('x86', 'package-rpc-client');
    await buildTest('x64', 'ntsrv-scenarios');
}
if (needVersions) fixtureBuilds.push(buildTest('x64', 'version-negatives'));
const fixtureFailures = (await Promise.allSettled(fixtureBuilds))
    .filter(result => result.status === 'rejected').map(result => result.reason);
if (fixtureFailures.length) throw new AggregateError(fixtureFailures, fixtureFailures.map(error => error.message).join('\n'));

if (needGuest) assert(guestFixture, 'Selected gate requires guest fixture');
if (Suite !== 'Control' && wants('wow-frontiers')) assert(WindowObserver, 'WOW requires Window observer');
const monitorRpc = needMonitor && options.MonitorRpc && insideBuild(options.MonitorRpc);
const stageOptions = { retireOwnedUsers: true };
if (needMonitor || needVersions) {
    const fixtures = needMonitor ? [...controls, 'monitor-rpc-test.exe'] : controls;
    const versionBuild = process.env.NTVDM_BROKER_PRODUCT_BUILD ?? path.join(build, '.ninja/msvc-x64-release/service');
    const inputPairs = fixtures.flatMap(name => [
        name === 'monitor-rpc-test.exe' && monitorRpc ? monitorRpc : path.join(cache, name), name
    ]);
    if (needVersions) for (const variant of ['old-app', 'wrong-protocol', 'reply-app', 'reply-protocol', 'legacy-interface']) {
        inputPairs.push(path.join(versionBuild, 'diagnostics/version-' + variant, 'ntsrv.exe'), 'version-negative-' + variant + '.exe');
    }
    const inputRoot = report('control-inputs');
    await batch('test/integration/setup/prepare-test-inputs.cmd', [inputRoot, ...inputPairs],
        runner ? { env: { NTVDM_TEST_INPUTS_READY: '1' } } : {});
    stageOptions.testFiles = inputPairs.filter((_value, index) => index % 2 === 1).map(name => path.join(inputRoot, name));
    stageOptions.testBesideBinary = true;
    stageOptions.replaceTestFiles = true;
}

const nativeOptions = [
    ['NativeWorker', 'ntvwm.exe'], ['NativeFrontend', 'ntcon.exe'], ['NativeMonitor', 'ntmon.exe'],
    ['NativeLauncher', 'run16.exe'], ['NativeService', 'ntsrv.exe']
];
let precedingNative = NativeHook64;
const native = new Map();
for (const [key, name] of nativeOptions) {
    if (options[key]) {
        assert(precedingNative, key + ' requires the preceding native build input');
        native.set(name, insideBuild(options[key]));
    }
    precedingNative = options[key];
}

function verifyPackage(root) {
    const binary = packageBinaryRoot(root);
    const rows = new Map(verifiedPackageManifest(root).map(row => [row.name.toLowerCase(), row]));
    const names = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL'];
    function matchCache(name, input = path.join(cache, name)) {
        const row = rows.get(name.toLowerCase());
        assert(row, 'Package manifest lacks build input: ' + name);
        assert.equal(hashFile(input), row.sha256.toUpperCase(), 'Build cache/manifest input mismatch: ' + name);
    }
    for (const name of names) matchCache(name, native.get(name));
    verifyHostManifest(fs.readFileSync(path.join(binary, 'ntvdm.exe')), 'ntvdm.exe');
    if (fs.existsSync(path.join(cache, 'nthook32.dll'))) {
        matchCache('nthook32.dll');
        names.push('nthook32.dll');
    }
    const hook64 = fs.existsSync(path.join(binary, 'nthook64.dll'));
    if (hook64) {
        assert(NativeHook64 && names.includes('nthook32.dll'), 'Hook64 runtime requires matching build input and Hook32');
        matchCache('nthook64.dll', NativeHook64);
        names.push('nthook64.dll');
    } else assert(!NativeHook64, 'Hook64 build input missing from runtime');
    for (const name of ['VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL']) {
        if (fs.existsSync(path.join(cache, name)) || fs.existsSync(path.join(binary, name))) {
            matchCache(name);
            names.push(name);
        }
    }
    return names.map(name => {
        const file = path.join(binary, name);
        const bytes = fs.readFileSync(file);
        const machine = name === 'nthook64.dll' || native.has(name) ? 0x8664 : 0x14c;
        assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), machine, 'Wrong runtime machine: ' + name);
        return { Name: name, Sha256: hashBytes(bytes), Machine: machine };
    });
}

const installRoots = new Map([
    ['win30-enhanced', Win30InstallRoot], ['win31-standard', Win31InstallRoot], ['win31-enhanced', Win31InstallRoot],
    ['win95', Win95InstallRoot]
]);
const integration = 'test/integration/';
const observerArgs = ['--observer', observer];
const sourceArgs = ['--package-root', sourceRuntime, ...observerArgs];

async function runSetupGates(gate, failures, runtime) {
    if (Suite !== 'Control') await gate('guest-media', () => node('test/integration/observation/verify-guest-media.mjs', [
        runtime, path.join(repo, 'assets/winnt-guest-manifest.json'),
        ...(xp === '1' ? ['h001-h008-package22.csv', 'h032-guest.csv'].map(name => path.join(repo, 'docs/etc/evidence/t485-s1', name)) : [])
    ], { stdout: report('guest-media.txt') }));
    if (Suite !== 'Full') return runGuestControls(gate);
    async function desktops() {
        await runDesktopGates(gate, failures);
        await runGuestControls(gate);
    }
    await join([desktops(), runStorageGates(gate), runAudioGates(gate, failures)]);
}

async function join(tasks) {
    const jobs = await Promise.allSettled(tasks);
    const errors = jobs.filter(job => job.status === 'rejected').map(job => job.reason);
    if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));
}

async function runDesktopGates(gate, failures) {
    const roots = {...defaultGuestInstallRoots, '30': Win30InstallRoot,
        '31': Win31InstallRoot, '95': Win95InstallRoot};
    const editors = [
        ...Object.entries(roots).map(([v, root]) => ['win' + v + '-windowed-editors', v, root]),
        ...['30','31','32'].map(v => ['win' + v + '-vdmboot-windowed-editors', v, 'O:/VBOOT' + v, true]),
        ...['95','98','me'].map(v => ['win' + v + '-vdmboot-windowed-editors', v,
            path.join(homedir(), 'AppData/Local/NTVDM64/VDMBOOT', v), true])
    ];
    await failures(editors.filter(([name]) => wants(name)), ([name, v, root, boot]) => {
        return gate(name, () => node(integration + 'ntvdm64-386/verify-win95-editors.mjs', [
            ...sourceArgs, '--install-source', root, '--output-root', report(name), '--editor-version', v,
            ...(boot ? ['--vdmboot-root', release] : []),
            '--driver-image', path.join(release, 'MLTITASK.386'), '--instance-driver', path.join(release, 'INSIGNIA.386'),
            '--guest-user-input', '--save-witness', '--read-write-witness', '--frontend-keyboard',
            '--frontend-mouse-probe-root', path.join(build, '.ninja/fixtures-x64/mouse-tools'),
            ...(v === '95' ? ['--dismiss-welcome-title-hex', 'bbb6d3ad'] :
                boot && v === '98' ? ['--dismiss-welcome-title-hex', 'bbb6d3adbdf8c8eb2057696e646f7773203938'] : [])
        ], { timeout: 900000 }));
    });
    const desktopCases = [...installRoots].filter(([name]) => wants(name));
    await failures(desktopCases, ([name, root]) => gate(name, () => node(integration + 'verify-guest-desktop-startup.mjs', [
        ...sourceArgs, '--case', name, '--install-source', root, '--output-root', report(name),
        '--dos-fullscreen-roundtrip', name === 'win31-standard' ? '0' : '1',
        ...(name === 'win95' && Win95ProbeRoot ? ['--probe-install-root', Win95ProbeRoot] : [])
    ], { timeout: 480000 })));
}

async function runStorageGates(gate) {
    function verifyAddon(id) {
        const rows = JSON.parse(text(path.join(release, 'addon-manifest.json'))).drivers.filter(row => row.id === id);
        assert.equal(rows.length, 1, 'Missing addon identity: ' + id);
        const [entry] = rows;
        for (const input of entry.sources) {
            const relative = input.path || path.join(path.dirname(entry.source), input.name);
            assert.equal(hashFile(path.join(repo, relative)), input.sha256.toUpperCase(), 'Stale addon input: ' + relative);
        }
        assert.equal(hashFile(path.join(release, entry.file)), entry.sha256.toUpperCase(), 'Stale addon image: ' + id);
    }
    // Either gate can run alone. Share only this invocation's build result.
    let coreBuild;
    const buildCoreTests = () => coreBuild ??= batch('tools/build-addon.cmd', ['w9xcore-sys-tests'],
        { stdout: report('w9xcore-sys-build.txt') });
    await gate('w9xcore-sys-version', async () => {
        verifyAddon('w9xcore-sys');
        await buildCoreTests();
        await node(integration + 'private-drives/run-dos-version.mjs', ['--package-root', sourceRuntime,
            '--driver', path.join(release, 'w9xcore.sys'), '--output-root', report('w9xcore-sys-version')], { stdout: report('w9xcore-sys-version.txt') });
    });
    await gate('w9xcore-sys-xms', async () => {
        verifyAddon('w9xcore-sys');
        await buildCoreTests();
        await node(integration + 'private-drives/run-xms.mjs', ['--package-root', sourceRuntime,
            '--driver', path.join(release, 'w9xcore.sys'), '--output-root', report('w9xcore-sys-xms')], { stdout: report('w9xcore-sys-xms.txt') });
    });
    await gate('w9xfat', () => withScratchDirectory('fat-check-full', async work => {
        for (const id of ['w9xfat-sys', 'w9xfat-dll']) verifyAddon(id);
        await batch(integration + 'private-drives/build-fat-addon.cmd', [work], { stdout: report('w9xfat-build.txt') });
        await run(path.join(build, '.ninja/addon-w9xfat-x86/w9xfat-contract.exe'),
            [path.relative(repo, path.join(work, 'files'))], { stdout: report('w9xfat-native.txt') });
        // All profiles own their runtime, desktop and drives. Only Win95 uses
        // the installed guest copy and host audio, so it can overlap DOS.
        const dosCases = [['dos', []], ['missing', ['--missing-dll']],
            ['missing-duplicate', ['--missing-dll', '--duplicate-driver']], ['duplicate', ['--duplicate-driver']]];
        const cases = dosCases.map(([suffix, flags]) => ({
            name: suffix, script: 'run-multivol.mjs', args: [
                '--package-root', sourceRuntime, '--fixture-root', work, '--output-root', report('w9xfat-' + suffix), ...flags
            ]
        }));
        cases.push({name: 'win95', script: 'run-win95.mjs', timeout: 480000, args: [
            ...sourceArgs, '--install-source', Win95InstallRoot, '--output-root', report('w9xfat-win95'), '--w9xfat', '1'
        ]});
        const results = await Promise.allSettled(cases.map(({name, script, args, timeout}) =>
            node(integration + 'private-drives/' + script, args, {stdout: report('w9xfat-' + name + '.txt'), timeout})));
        const errors = results.flatMap((result, index) => result.status === 'rejected' ?
            [new Error(cases[index].name + ': ' + result.reason.message, {cause: result.reason})] : []);
        if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));
        const dosJobs = dosCases.map(([suffix]) => {
            const folder = name => report(path.join('w9xfat-' + suffix, name));
            const {run16Id} = JSON.parse(text(folder('instance.json')));
            assert(run16Id > 0);
            const {stageRemoved, scopeStopped} = JSON.parse(text(folder('cleanup.json')));
            assert(stageRemoved && scopeStopped, 'Incomplete FATCMP95 DOS cleanup: ' + suffix);
            const {started, finished} = JSON.parse(text(folder('run.json')));
            return {case: suffix, run16Id, started, finished};
        });
        const {run16Id: win95Run16Id} = JSON.parse(text(report('w9xfat-win95/matrix/386-dosonly0.inputs.json')));
        assert(win95Run16Id > 0);
        assert.equal(new Set([...dosJobs.map(job => job.run16Id), win95Run16Id]).size, cases.length,
            'FATCMP95 DOS and Win95 sessions must use distinct instances');
        writeJson(report('w9xfat-dos-jobs.json'), dosJobs);
    }));
    await gate('guest-lfn', async () => {
        await node(integration + 'verify-guest-lfn.mjs', [...sourceArgs, '--build-root', report('guest-lfn')]);
    });
}

async function runAudioGates(gate, failures) {
    // These cases observe one host audio endpoint and must not overlap each other.
    await gate('guest-audio', async () => {
        // The timer probe only observes callbacks in its own WOW session.
        const results = await Promise.allSettled([
            node(integration + 'verify-guest-audio-output.mjs', [...sourceArgs, '--build-root', report('audio-output')]),
            node(integration + 'verify-win16-multimedia-timer-probe.mjs', [...sourceArgs, '--build-root', report('audio-timer')])
        ]);
        const failures = results.filter(result => result.status === 'rejected').map(result => result.reason);
        if (failures.length) throw new AggregateError(failures, failures.map(error => error.message).join('\n'));
    });
    const audioKinds = ['desktop', 'both', 'wav', 'midi'];
    await failures(['31', '95'].flatMap(version => audioKinds.map(kind => [version, kind])), ([version, kind]) => {
        const name = 'win' + version + '-' + (kind === 'desktop' ? 'desktop-audio' : kind === 'both' ? 'audio' : kind);
        return gate(name, () => node(integration + 'verify-guest-windows-audio.mjs', [
            ...sourceArgs, '--version', version, '--kind', kind === 'desktop' ? 'both' : kind,
            ...(kind === 'desktop' ? ['--fullscreen-roundtrip', '1'] : []),
            '--install-source', version === '95' ? Win95InstallRoot : Win31InstallRoot,
            '--output-root', report(name), ...(version === '95' && Win95ProbeRoot ? ['--probe-install-root', Win95ProbeRoot] : [])
        ], { timeout: 480000 }));
    });
}

async function runProductGates(gate, runtime, binary, controlled) {
    if (Suite === 'Control') return;
    await gate('wow-frontiers', async () => {
        await node('test/integration/observation/observe-wow-frontiers.mjs', [
            ...observerArgs, '--window-observer', WindowObserver, '--prefix', 'wow-restored', '--package-root', runtime,
            '--process-package-root', runtime, '--log-root', log, '--wait-target', '1'
        ], { env: { ...controlled, MVDM_OBSERVER_SHORT_HISTORY: '1' }, timeout: 480000 });
        const signatures = {
            winmine: /visible=1 class=(?:00C900A800C000D7 text=00C900A800C000D7|004D0069006E00650073007700650065007000650072 text=004D0069006E00650073007700650065007000650072)/,
            sol: /visible=1 class=(?:005300740061007400690063 text=(?:00C400DA00B400E600B200BB00B900BB|004F007500740020006F00660020006D0065006D006F00720079)|0053006F006C006900740061006900720065 text=0053006F006C006900740061006900720065)/,
            write: /visible=1 class=(?:005300740061007400690063 text=004E006F0074[0-9A-F]+|004D005300570052004900540045005F004D0045004E0055 text=005700720069007400650020002D002000280055006E007400690074006C006500640029)/
        };
        const retained = JSON.parse(text(path.join(repo,
            'docs/etc/evidence/t492-s1/s3-wow-native-capture-and-frontiers.json'))).frontiers;
        for (const [guest, pattern] of Object.entries(signatures)) {
            const current = text(report('wow-restored-' + guest + '-windows.txt')).split('sample-ms=').at(-1);
            const outcome = text(report('wow-restored-' + guest + '.txt'));
            const saved = retained.filter(row => row.name === guest);
            assert(saved.length === 1 && pattern.test(saved[0].signature) && saved[0].alive === true,
                'Invalid retained WOW baseline: ' + guest);
            assert(current.includes(saved[0].signature) && current.includes('alive=1'), 'WOW frontier changed: ' + guest);
            assert(outcome.includes('result=' + saved[0].observerResult) &&
                outcome.includes('exit=' + saved[0].observerCode), 'WOW observation changed: ' + guest);
            for (const root of baselineRoots ?? []) {
                const baseline = ['wow-restored-', 'closure-wow-r001-', 'wow-'].map(prefix =>
                    path.join(root, prefix + guest + '-windows.txt')).find(file => fs.existsSync(file));
                assert(baseline, 'Missing WOW baseline for ' + guest + ' in ' + root);
                const signature = pattern.exec(text(baseline))?.[0];
                assert(signature && current.includes(signature) && current.includes('alive=1'), 'WOW frontier changed: ' + guest);
                const prior = text(baseline.replace(/-windows\.txt$/, '.txt'));
                for (const marker of ['result=timeout', 'exit=0x53504354']) {
                    assert(prior.includes(marker) && outcome.includes(marker), 'WOW observation changed: ' + guest);
                }
            }
        }
    });
    for (const mode of ['Console', 'Window']) {
        const name = mode + '-17';
        await gate(name, () => {
            const env = { ...controlled };
            if (mode === 'Window') {
                env.MVDM_OBSERVER_WINDOW_INPUT = '1';
                if (windowOwned === '1') {
                    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
                    env.MVDM_OBSERVER_CAF_OWNED_CONSOLE = '1';
                    env.MVDM_OBSERVER_CAF_OUTER_COMMAND = '"' + path.join(binary, 'run16.exe') + '"';
                }
            }
            if (InputPolicy === 'Observed') env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
            return node('test/integration/Verify-CommandExitStatus.mjs', [
                ...observerArgs, '--package-root', runtime, '--process-package-root', runtime, '--log-root', log, '--log-prefix', name,
                '--xp-guest-media', xp, '--guest-fixture-path', guestFixture
            ], { env, timeout: 480000 });
        });
    }
}

function controlledEnvironment(binary) {
    const env = { ...process.env, PATH: binary + ';' + sys, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' };
    for (const key of ['MVDM_OBSERVER_MILESTONE_INPUT', 'MVDM_OBSERVER_WINDOW_INPUT', 'MVDM_OBSERVER_SHORT_HISTORY']) delete env[key];
    return env;
}

async function runIsolatedProductGates(gate) {
    if (Suite === 'Control' || !wants('wow-frontiers', 'Console-17', 'Window-17')) return;
    await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
        const rows = recordIsolatedInputs(runtime, 'product-lane-manifest.json');
        const stage = {root: runtime, source: sourceRuntime};
        await runProductGates((name, perform) => gate(name, perform, stage), runtime, binary, controlledEnvironment(binary));
        assert.deepEqual(verifiedPackageManifest(runtime), rows, 'Parallel product stage changed');
    }, {retireOwnedUsers: true});
}

function recordIsolatedInputs(runtime, evidence) {
    const published = verifiedPackageManifest(sourceRuntime);
    const rows = verifiedPackageManifest(runtime);
    assert.deepEqual(rows, published, 'Parallel stage differs from the published package');
    assert.notEqual(fs.realpathSync(runtime), sourceRuntime, 'Private lane reused writable release directory');
    writeJson(report(evidence), rows);
    return rows;
}

async function runIndependentControlGates(gate) {
    if (Suite === 'Product') return;
    if (Suite === 'Full') {
        await gate('wow-controls', () => node('test/integration/observation/verify-wow-control-boundaries.mjs',
            ['--evidence-root', report('wow-controls')], { stdout: report('wow-controls.txt'), timeout: 900000 }));
        await gate('wow-window-borrow', () => node('test/integration/observation/verify-wow-task-lifecycle.mjs',
            ['--case', 'window-borrow', '--build-root', report('wow-window-borrow')],
            { stdout: report('wow-window-borrow.txt'), timeout: 900000 }));
        await gate('wow-bitmap', () => node('test/support/unit/verify-native-contracts.mjs',
            ['--suite', 'wow-bitmap', '--only', 'binding-run', '--output-root', report('wow-bitmap')],
            { stdout: report('wow-bitmap.txt'), timeout: 420000 }));
    }
    await gate('native-worker', () => node(integration + 'verify-component-fixtures.mjs', [
        ...observerArgs, '--suite', 'native-worker', '--release-root', sourceRuntime, '--output-root', report('native-worker')
    ], { stdout: report('native-worker.txt'), timeout: 300000 }));
    await gate('nested-recovery', async () => {
        await node(integration + 'verify-dos-native-loss.mjs', [
            ...sourceArgs, '--output-root', report('nested-recovery')
        ], { stdout: report('nested-recovery.txt'), timeout: 300000 });
        await node(integration + 'verify-broker-io-handoff.mjs', [
            ...observerArgs, '--runtime-root', sourceRuntime, '--report-prefix', report('native-chain'),
            '--case', 'native-native-dos', '--native-machine', 'AMD64'
        ]);
    });
    await gate('native-monitor', () => node(integration + 'verify-native-monitor.mjs', [
        ...sourceArgs, '--log-prefix', 'ntmon', '--log-root', report('native-monitor'), '--mode', 'console',
        '--expected-kind', native.has('ntmon.exe') ? 'WIN64' : 'WIN32'
    ]));
    await gate('ntvdmd-live', async () => {
        const fixture = 'ntvdm-export-live-vdd.dll';
        const buildResult = await buildUnitTargets('x86', 'worker', [fixture], report('ntvdmd-live-build'));
        assert.equal(buildResult.exit, 0, 'Live VDD build failed');
        await node(integration + 'verify-ntvdm-export-live.mjs', [...sourceArgs,
            '--vdd-binary', path.join(build, '.ninja/msvc-x86-release/worker', fixture),
            '--build-root', report('ntvdmd-live')]);
    });
}

async function runRelocation(gate) {
    if (Suite === 'Full') await gate('patch-relocation', async () => {
        const cases = [
            ['link', []],
            ['ini', ['--grp', path.join(Win31InstallRoot, 'MAIN.GRP')]],
            ['multisz', ['--system', path.join(Win95InstallRoot, 'SYSTEM.DAT')]]
        ];
        for (const [kind, args] of cases) await node(integration + 'tools/win-path/verify-relocation.mjs', [
            kind, '--bin', release, '--out', report('relocate-' + kind), ...args
        ]);
    });
}

async function runGuestControls(gate) {
    if (Suite === 'Product') return;
    await gate('dos-install-drivers', () => node(integration + 'verify-sftcon.mjs', [
        ...sourceArgs, '--case', 'DOSALL', '--output-root', report('dos-install-drivers')
    ]));
    await gate('dos-redirector-netapi', () => {
        assert(TerminalObserver, 'Redirector gate requires the retained Terminal observer');
        return node(integration + 'verify-redirector-guest.mjs', [
            ...sourceArgs, '--case', 'guest-boundary', '--modes', 'netapi',
            '--terminal-observer', TerminalObserver, '--output-root', report('dos-redirector-netapi')
        ]);
    });
    await gate('dos-vdd-devices', async () => {
        await node(integration + 'verify-dos-guest-state.mjs', [
            '--package-root', sourceRuntime, ...observerArgs,
            '--suite', 'devices', '--output-root', report('dos-vdd-devices')
        ]);
    });
    if (Suite === 'Full') await gate('mixed-batch-hooks', async () => {
        if (!runner) await join(['x86', 'x64'].map(arch => buildTest(arch, 'native-payload-probes')));
        await node(integration + 'verify-mixed-batch.mjs', [
            ...observerArgs, '--runtime-root', sourceRuntime, '--guest-fixture', guestFixture,
            '--probe32', path.join(build, '.ninja/fixtures-x86/mixed-batch-cui.exe'),
            '--probe64', path.join(build, '.ninja/fixtures-x64/mixed-batch-cui.exe'),
            '--shells', 'COMMAND', '--modes', 'Console', '--log-root', report('mixed-batch-hooks')
        ]);
    });
    if (Suite === 'Full') {
        await gate('wow-window-lifetime', async () => {
            await node(integration + 'observation/verify-wow-task-lifecycle.mjs', [
                '--case', 'task-order', '--build-root', report('wow-task-order')
            ], { timeout: 900000 });
            await node(integration + 'verify-win16-shell-hook-probe.mjs', [
                ...sourceArgs, '--case', 'hook', '--build-root', report('wow-cbt')
            ]);
            await node(integration + 'verify-wow-mine-gameplay.mjs', [
                ...sourceArgs, '--retiring-sibling', '--compiler-driver', path.join(repo, 'tools/build/msvc.cmd'),
                '--build-root', report('wow-retiring-sibling')
            ]);
        });
        await gate('wow-messages', () => node(integration + 'verify-wow-external-native.mjs', [
            '--package-root', sourceRuntime, '--manifest-path', path.join(sourceRuntime, 'product-system32-manifest.json'),
            '--build-root', report('wow-messages')
        ], { timeout: 3600000 }));
        await gate('wow-dde', async () => {
            for (const loss of [false, true]) await node(integration + 'verify-win16-message-probe.mjs', [
                ...sourceArgs, '--thread-client-view', '--structured-payloads', '--classic-dde',
                ...(loss ? ['--classic-dde-task-loss'] : []), '--build-root', report(loss ? 'wow-dde-loss' : 'wow-dde')
            ]);
            for (const name of ['init', 'register']) await node(integration + 'verify-win16-ddeml-probe.mjs', [
                ...sourceArgs, '--ddeml-image', path.join(Win31InstallRoot, 'SYSTEM/DDEML.DLL'),
                '--expected-ddeml-sha256', '6D86DE3A979AB3F4EEAC37EBFD8F43B33F7DC80E50EDE7112903E41DA77FC95B',
                '--case', name, '--window-word-control', name === 'register' ? '1' : '0',
                '--build-root', report('wow-ddeml-' + name)
            ]);
        });
        await gate('wow-ole-descriptors', () => node(integration + 'verify-win16-shell-hook-probe.mjs', [
            ...sourceArgs, '--case', 'ole-descriptors', '--build-root', report('wow-ole-descriptors'),
            '--provider-build-root', path.join(build, '.ninja/msvc-x86-release/wow32')
        ], { timeout: 1200000 }));
        await gate('wow-guest-controls', () => node(integration + 'verify-wow-guest-api.mjs', [
            ...sourceArgs, '--case', 'controls', '--output-root', report('wow-guest-controls')
        ]));
        await gate('wow-native-launch', () => node(integration + 'verify-win16-native-launch.mjs', [
            ...sourceArgs, '--build-root', report('wow-native-launch')
        ]));
        await gate('wow-sol-options', () => node(integration + 'verify-wow-sol-options.mjs', [
            ...sourceArgs, '--build-root', report('sol-options'), '--no-trace', '1'
        ]));
    }
}

async function runControlGates(gate, runtime, binary, controlled) {
    if (Suite === 'Product') return;
    const boundArgs = [...observerArgs, '--package-root', runtime];
    const ownedArgs = [...boundArgs, '--process-package-root', runtime, '--log-root', log];
    await gate('native-gui', () => node(integration + 'verify-native-gui-routing.mjs', [
        ...boundArgs, '--report-prefix', report('gui'), '--full-deadlines', fullDeadlines, ...(monitorRpc ? ['--monitor-rpc', monitorRpc] : [])
    ], { env: controlled }));
    const env = { ...controlled, MVDM_OBSERVER_SHORT_HISTORY: '1' };
    await gate('version-negatives', () => node('test/integration/tools/audit/Verify-ProductVersions.mjs', [
        '--build-root', report('version-negative'), '--log-root', report('version-negative/logs'), '--runtime', runtime
    ], { env }));
    if (!TerminalObserver && wants('strict-dir')) throw Error('Control gate requires the retained Terminal observer');
    await gate('strict-dir', () => run(TerminalObserver, ['80', '30', report('strict-dir.txt'), '--s34-full-dir'], {
        env: { ...env, TEST_RUNTIME_ROOT: runtime, MVDM_TEST_DIRECT_CMD: '1', MVDM_TEST_S34_REPEAT_DIR: '1' }
    }));
    // Restrict the observer's PATH to its private package and System32.
    await gate('modern-edit-return', () => node(integration + 'verify-command-native-edit-return.mjs', [
        ...boundArgs, '--report-path', report('modern-edit.txt'), '--logon-environment', '1'
    ], { env: { ...env, PATH: process.env.PATH, NTVDM_TEST_FIXTURES: runner?.fixtures } }));
    for (const [name, output] of [['cooked-return', 'cooked-return.txt'], ['rapid-relaunch', 'rapid.txt'], ['interactive-relaunch', 'interactive.txt']]) {
        await gate(name, () => node(integration + 'verify-frontend-relaunch.mjs', ['--case', name, ...boundArgs, '--report-path', report(output)], { env }));
    }
    await gate('session-isolation', () => node(integration + 'verify-ntvwm-session-management.mjs', [
        ...ownedArgs, '--monitor-rpc', path.join(binary, 'monitor-rpc-test.exe'), '--log-prefix', 'isolation', '--two-sessions', '1'
    ], { env }));
    await gate('retirement-wiring', async () => {
        await buildTest('x64', 'frontend-lifetime');
        await node(integration + 'verify-broker-retirement.mjs', [
            ...ownedArgs, '--log-prefix', 'retirement', '--full-deadlines', fullDeadlines
        ], { env, timeout: 480000 });
    });
    await gate('keyb-tsr-exit', () => node(integration + 'verify-original-dos-programs.mjs', [
        ...sourceArgs, '--case', 'tsr', '--program', 'KB16', '--environment-probe', path.join(build, '.ninja/fixtures-x64/logon-environment.exe'),
        '--log-root', report('keyb-tsr')
    ], { env: { ...env, NTVDM_TEST_FIXTURES: runner?.fixtures } }));
    await gate('nested-window-handoff', async () => {
        await node(integration + 'verify-frontend-transport-contracts.mjs', [
            ...observerArgs, '--worker-neutral-input', '--only', 'frontend-window-controller-test', '--only', 'console-frontend-test',
            '--log-root', report('window-controls'), '--log-prefix', 'window'
        ]);
        await node(integration + 'verify-broker-io-handoff.mjs', [
            ...observerArgs, '--runtime-root', runtime, '--report-prefix', report('handoff'), '--case', 'nested-window',
            '--window-owned-console', windowOwned, '--guest-path', sys + ';' + win
        ], { env });
    });
    await gate('dos4gw-nesticle', () => node(integration + 'verify-dos4gw-nesticle.mjs', [
        ...observerArgs, '--runtime-root', sourceRuntime, '--fixture-root', Dos4gwFixtureRoot, '--pif-path', Dos4gwPif,
        '--report-root', report('dos4gw-nesticle')
    ], { env }));
}

const preparationMs = ms(start);
try {
    const manifest = verifyPackage(sourceRuntime);
    writeJson(report('runtime-manifest.json'), manifest);
    await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
        const controlInputs = recordIsolatedInputs(runtime, 'control-lane-manifest.json');
        const stage = { root: runtime, source: sourceRuntime };
        const controlled = controlledEnvironment(binary);

        async function gate(name, perform, gateStage = stage) {
            if (!schedule.start(name)) return;
            console.log('RUN ' + name);
            const requirements = [...requirementsByGate[name]];
            const root = installRoots.get(name);
            if (root && name !== 'win95' && /^\s*(Wave|MIDI\d*)\s*=\s*[^;\s]/im.test(fs.readFileSync(path.join(root, 'SYSTEM.INI'), 'latin1'))) {
                requirements.push('wave-output');
            }
            const begin = performance.now();
            let status = 'failed', failure = null, environmentFailure = null, entered = false;
            try {
                await preflight(requirements, name + '.environment.txt');
                entered = true;
                await perform();
                status = 'passed';
            } catch (error) {
                failure = error.message;
                if (failure.startsWith('ENVIRONMENT_BLOCKED')) status = 'environment-blocked';
                if (entered) {
                    try { await preflight(requirements, name + '.environment-after-failure.txt'); } catch (environmentError) {
                        environmentFailure = environmentError.message;
                        if (environmentFailure.startsWith('ENVIRONMENT_BLOCKED')) status = 'environment-changed';
                    }
                }
                throw error;
            } finally {
                const cleanup = performance.now();
                let cleaned = false;
                try {
                    if (gateStage && runtimePackageUsers(observer, gateStage.root)) retirePhysicalRuntimeUsers(gateStage, observer);
                    cleaned = true;
                } finally {
                    timings.push({ Gate: name, StartMs: Math.round(begin - start), ElapsedMs: Math.round(cleanup - begin), CleanupMs: ms(cleanup),
                        Passed: cleaned && status === 'passed', Status: cleaned ? status : 'cleanup-failed',
                        EnvironmentRequirements: requirements, Failure: failure, EnvironmentFailure: environmentFailure });
                    writeJson(report('completed-gates.json'), timings);
                }
            }
            console.log('PASS ' + name);
        }

        async function group(items, perform) {
            const errors = [];
            for (const item of items) {
                try { await perform(item); } catch (error) { errors.push(item.join('/') + ': ' + error.message); }
            }
            if (errors.length) throw Error(errors.join('\n'));
        }

        async function controls() {
            await gate('console-input-batch', () => node('test/integration/observation/verify-console-input-batch.mjs', [
                '--build-root', report('console-input-batch'), '--log-path', report('console-input-batch/run.log')
            ], { stdout: report('console-input-batch.txt') }));
            await gate('ntvdm-export-ordinals', async () => {
                const verifier = 'test/integration/observation/verify-ntvdm-export-ordinals.mjs';
                await node(verifier, [
                    path.join(binary, 'ntvdm.exe'), path.join(repo, 'src/ntvdm-exe/export_ordinals.csv'), '15,17,18,155,156,157,158,159,160,161,162,165,167,169,171,172,173,175,177,178,179,181,182,183,184,186,189,190,191,192,194,195,196,199,200,275,311,312,313,314,315,316,317,318,319,320,321,322,323'
                ], { stdout: report('ntvdm-export-ordinals.txt') });
                await node(verifier, [
                    path.join(binary, 'WOW32.DLL'), path.join(repo, 'src/wow32-dll/export_ordinals.csv'),
                    '1,4,5,6,7,8,9,10,11,12,13,14,15,16,17,20,21,22,23,24'
                ], { stdout: report('wow32-export-ordinals.txt') });
            });
            await runControlGates(gate, runtime, binary, controlled);
        }

        // Setup stages from the immutable publication, while the product
        // and control lanes each own a different stamped package.
        const setupGate = (name, perform) => gate(name, perform, null);
        // Units use the compiler trees, never the staged control runtime.
        // Leave its cleanup to controls. Wait for units before building
        // the live VDD in the same worker graph and starting the matrices.
        async function checkedLanes() {
            if (!skipUnits) await join([rpc, setupGate('unit-tests', () => node('test/support/unit/verify-audited-unit-checkpoint.mjs', [
                '--output-root', report('unit-tests')
            ], { stdout: report('unit-tests.txt'), timeout: 600000 }))]);
            else await rpc;
            await join([runIsolatedProductGates(gate), runIndependentControlGates(setupGate)]);
        }
        const rpc = Suite === 'Product' ? Promise.resolve() : gate('rpc', async () => {
            const service = path.join(build, '.ninja/msvc-x64-release/service');
            await run(path.join(service, 'worker-wait-test.exe'), [], { stdout: report('worker-wait.txt') });
            await node(integration + 'ntsrv/verify-service-fixtures.mjs', [
                ...observerArgs, '--fixture', path.join(service, 'basesrv-service-reservation-test.exe'),
                '--log-root', report('service-fixtures')
            ]);
            await node(integration + 'verify-s7-rpc-fixtures.mjs', [
            ...observerArgs, '--package-root', binary, '--report-prefix', report('rpc'),
            '--cases', 'client,bootstrap,startup-rejections,native-worker-failure,native-completed-worker-loss,monitor-rpc'
            ], { env: controlled });
            await node(integration + 'broker/verify-broker-packages.mjs', [
                'fresh-stage', ...observerArgs, '--package-root', runtime, '--temp-root', runtime,
                '--rpc-probe', path.join(build, '.ninja/msvc-x86-release/worker/package-rpc-client.exe'),
                '--output-root', report('rpc-instances')
            ], { stdout: report('rpc-instances.txt') });
        });
        // Relocation reads immutable install files and uses only its own output.
        await join([runRelocation(setupGate), checkedLanes(),
            rpc.then(() => join([runSetupGates(setupGate, group, runtime), controls()]))]);
        // Shared integration owns the MIDI endpoint and both CTest build trees.
        if (Suite === 'Full' && includesOwner('compat')) await setupGate('library-boundary', async () => {
            await node('tools/audit/verify-library-build-boundary.mjs', [], { stdout: report('library-boundary.txt') });
            if (includesOwner('kvm')) await node('test/integration/verify-shared-kvm.mjs',
                [...observerArgs, '--output-root', report('shared-kvm')], { stdout: report('shared-kvm.txt'), timeout: 900000 });
        });
        // Keep startup playback off the other audio and compiler lanes.
        for (const [version, root] of [['95', path.dirname(Win95InstallRoot)],
            ['98', path.dirname(defaultGuestInstallRoots['98'])], ['me', 'O:/WMEC']]) {
            const name = 'win' + version + '-startup-audio';
            await setupGate(name, () => node(integration + 'verify-startup-audio.mjs', [
                ...sourceArgs, '--install-root', root, '--output-root', report(name)
            ], {timeout: 480000}));
        }
        assert.deepEqual(verifiedPackageManifest(runtime), controlInputs, 'Parallel control stage changed');
        assert.deepEqual(verifyPackage(sourceRuntime), manifest, 'Published runtime changed');
        schedule.verify(timings);
        console.log('PASS ' + (requested.length ? 'targeted gates only (not complete ' + Suite + ')' :
            skipUnits ? 'Full integration gates, units omitted' : Suite + ' selected gates') +
            '; identical ' + manifest.length + '-file package');
    }, stageOptions);
} finally {
    writeJson(report('timings.json'), { ...contract, Previous: previous, ElapsedMs: ms(start),
        PreparationMs: preparationMs, Gates: timings });
}
