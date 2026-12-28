import { ensureDesktop } from '../../test/support/integration-desktop.mjs';
import { AsyncLocalStorage } from 'node:async_hooks';
import { readLogonEnvironment } from '../../test/integration/observation/logon-environment.mjs';
import { verifyRedirector } from '../../test/integration/verify-redirector-guest.mjs';
import { limitGates } from '../../test/support/gate-budget.mjs';
import { verifyHostManifest } from '../../test/support/pe-image.mjs';
import { buildUnitTargets, unitProductRoot } from '../../test/support/unit/unit-targets.mjs';
import { gatePlan, testTiers, tierTimes, dispatch, fixturePlan, controlPlan } from './gate-plan.mjs';
import { passedGates } from './retry-gates.mjs';
import assert from 'node:assert/strict';
import { scope } from '../../test/support/unit/layers.mjs';
import { execFileSync, privateDesktop } from '../../test/support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { buildEnvironment, buildRunnerOptions, prepareBuildEnvironments, cmdLine, fixtureReceipt, fixtureOptions, freshEvidence, withScratchDirectory, hashBytes, hashFile, repo, runOwned, writeJson } from '../../test/support/fixture-process.mjs';
import { headlessRun } from '../build/headless-run.mjs';
import { packageBinaryRoot, retirePhysicalRuntimeUsers, runtimePackageUsers, verifiedPackageManifest,
    withPhysicalRuntimeStage } from '../../test/integration/observation/runtime-package.mjs';
const gateLimit = Number(process.env.NTVDM_GATE_LIMIT ?? 4);
assert(Number.isInteger(gateLimit) && gateLimit >= 1 && gateLimit <= 4, 'Suite requires 1..4 slots');
// Bootstrap the desktop fixture with the same two build environments as
// the isolated verifier. Only the builder receives live compiler variables.
if (!process.env.NTVDM_SUITE_DESKTOP) {
    const prepared = await buildRunnerOptions(Math.min(2, gateLimit));
    ensureDesktop(true, await buildEnvironment('x64'), prepared.env);
}
ensureDesktop(true);
const witness = headlessRun(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'), ['--verify'], 10000);
execFileSync(witness.executable, witness.args);
console.error('Verified private desktop, console, dedicated, implicit, negative and supervised child',
    process.env.NTVDM_SUITE_DESKTOP);
const options = fixtureOptions(['RuntimeRoot', 'BuildCache', 'Observer', 'LogRoot'], [
    'Suite', 'PrepareDelivery', 'Level', 'OnlyGates',
    'GuestFixture', 'XpGuestMedia', 'Dos4gwFixtureRoot', 'Dos4gwPif', 'WindowObserver', 'TerminalObserver',
    'NativeHook64', 'NativeWorker', 'NativeFrontend', 'NativeMonitor', 'NativeLauncher', 'NativeService',
    'MonitorRpc', 'Node', 'WowBaselineRoots', 'InputPolicy', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests', 'PreviousReport'
]);
const { Suite = 'Full', Level = 'large', InputPolicy = 'Observed', Node = process.execPath, Dos4gwFixtureRoot = 'O:/assets/nesticle',
    Dos4gwPif, WindowObserver, TerminalObserver, NativeHook64 } = options;
assert(['Full', 'Product', 'Control'].includes(Suite), 'Invalid verification suite');
assert(['Observed', 'Paced'].includes(InputPolicy), 'Invalid input policy');
for (const opt of ['PrepareDelivery', 'XpGuestMedia', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests']) assert(options[opt] === undefined || /^[01]$/.test(options[opt]), opt + ' expects 0 or 1');
const skipUnits = options.SkipUnitTests === '1';
assert(!skipUnits || Suite === 'Full', 'Skipping units requires the Full integration suite');
const xp = options.XpGuestMedia ?? '0';
const leases = [];
const fullDeadlines = options.FullDeadlines ?? '0';
const windowOwned = options.WindowOwnedConsole ?? '0';
const baselineRoots = options.WowBaselineRoots?.split(';');
const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'test/environment-requirements.json'), 'utf8'));
const requirementsByGate = manifest.gates;
const { requested, planned } = gatePlan(manifest, Suite, options.OnlyGates, skipUnits, Level);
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
    const results = execFileSync(resolver, [file], { encoding: 'utf8', timeout: 5000 });
    const binary = results.split(/\r?\n/).find(name => /\.exe$/i.test(name));
    assert(binary, 'Cannot locate executable: ' + file);
    return fs.realpathSync(binary);
}
const nodeExe = whereApplication(Node);
const build = fs.realpathSync(path.join(repo, 'build'));
const release = path.join(repo, 'assets/release');
const capabilities = new Map([['private-desktop', 1], ['input-desktop', 2], ['clipboard', 4], ['wave-output', 8], ['midi-output', 16]]);
const contract = { Suite, Level, InputPolicy, WindowOwnedConsole: windowOwned === '1',
    RequestedGates: requested,
    FromLayer: scope, UnitsOmitted: skipUnits,
    PackageSha256: hashFile(path.join(sourceRuntime, 'product-system32-manifest.json')) };
const prior = options.PreviousReport;
const previous = prior && { Attempt: path.basename(path.dirname(path.dirname(prior))), Sha256: hashFile(prior) };
const retained = prior ? passedGates(JSON.parse(text(prior)), contract, previous.Attempt) : new Map();
const timings = [...retained.values()];
const schedule = dispatch(planned, retained);
const { wants } = schedule;
const needGuest = wants('dos-command-console', 'mixed-batch-hooks', 'dos-batch', 'host-batch', 'dos-recovery');
const needVersions = wants('version-negatives');
const { controls, needMonitor } = controlPlan(wants);
writeJson(report('plan.json'), { ...contract, Planned: [...planned], Retained: [...retained.keys()],
    Scheduled: [...planned].filter(name => wants(name)) });

function insideBuild(file) {
    const resolved = fs.realpathSync(file);
    const relative = path.relative(resolved.startsWith(build + path.sep) ? build : process.env.NTVDM_TEMP, resolved);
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
    if (result.exit !== 0) {
        // Standalone runs reclaim command files. Preserve the assertion in
        // the gate receipt without echoing arbitrary guest output.
        const reason = fs.readFileSync(output, 'utf8').match(/^(?:\w*Error\b|FAIL\b)[^\r\n]*/m);
        throw Error('Command failed: ' + path.basename(file) + ' exit ' + result.exit +
            ' (see ' + output + ')' + (reason ? '\n' + reason[0].slice(0, 512) : ''));
    }
}

async function batch(relative, args, options = {}) {
    if (relative === 'tools/build-addon.cmd' || relative === 'test/integration/setup/prepare-test-inputs.cmd')
        options = { ...options, env: { ...await buildEnvironment('x64'), ...options.env } };
    return run(cmd, ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, relative), args)], { ...options, windowsVerbatimArguments: true });
}

// Share prerequisites only inside one verification run. Keep the actual desktop, process
// environment and observer job private to each invocation.
const desktop = new AsyncLocalStorage();
const logons = new Map();
let desktopReady;
async function node(relative, args, options = {}, arch) {
    const command = [path.join(repo, relative), ...args];
    const prepared = runner && !options.env;
    const env = prepared ? { ...process.env, ...runner.env,
        NTVDM_TEST_FIXTURES: relative.startsWith('test/integration/') ? runner.fixtures : undefined } :
        { ...(options.env ?? process.env) };
    if (desktop.getStore()) env.NTVDM_TEST_DESKTOP = desktop.getStore();
    if (arch) {
        const image = path.join(build, '.ninja/fixtures-' + arch + '/logon-environment.exe');
        const receipt = report('logon-' + arch + '.json');
        if (!logons.has(arch)) logons.set(arch, readLogonEnvironment(image, receipt));
        env.NTVDM_TEST_LOGON = JSON.stringify({ receipt, entries: await logons.get(arch) });
    }
    return run(nodeExe, prepared ? [...runner.args, ...command] : command, { ...options, env, supervise: true });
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

const groups = fixturePlan(schedule, needGuest && !options.GuestFixture);
async function prepareFixtures() {
    const inputs = {};
    await join(Object.entries(groups).map(async ([arch, targets]) => {
        if (!targets.length) return;
        const result = await buildUnitTargets(arch, 'fixtures', targets, report('prepare-' + arch));
        assert.equal(result.exit, 0, 'Guest fixture preparation failed: ' + arch);
        for (const target of targets) {
            const receipt = fixtureReceipt(arch, target, result);
            if (receipt) inputs[arch + '/' + target] = receipt;
        }
    }));
    return inputs;
}

const preparationBreakdown = {};
let boundary = start;
function prepared(stage) {
    const now = performance.now();
    preparationBreakdown[stage] = Math.round(now - boundary);
    boundary = now;
}

async function prepareDelivery() {
    assert.equal(insideBuild(cache), path.join(path.dirname(log), 'cache'), 'Require the delivery cache beside its log');
    prepared('plan');
    const earlyOnly = schedule.only(...manifest.tiers.L3);
    let runner;
    if (earlyOnly) {
        // L3 uses its fixture graph directly. Its two JS lanes compile nothing
        // and extract original ZIPs without the generated input copier.
        await prepareBuildEnvironments(['x86', 'x64'], Math.min(2, gateLimit));
        runner = { args: [], env: {} };
    } else runner = await buildRunnerOptions();
    prepared('toolchains');
    if (!earlyOnly && !schedule.only(...manifest.tiers.L4)) {
        await batch('tools/build/bootstrap.cmd', [], { env: await buildEnvironment('x64') });
        assert(fs.existsSync(path.join(build, '.ninja/build-tools/prepare-test-inputs.cmd')), 'Guest input copier missing');
        process.env.NTVDM_TEST_INPUTS_READY = '1';
        prepared('bootstrap');
    }
    const inputs = await prepareFixtures();
    writeJson(report('fixtures.json'), inputs);
    runner.fixtures = JSON.stringify(inputs);
    const observers = groups.x64.includes('observation-tools') ? [options.Observer, WindowObserver, TerminalObserver] :
        groups.x64.includes('worker-window-snapshot') ? [options.Observer, WindowObserver] : [options.Observer];
    for (const file of observers) assert(fs.existsSync(file), 'Missing observer ' + file);
    return runner;
}

const runner = options.PrepareDelivery === '1' ? await prepareDelivery() : null;
if (!runner) await prepareFixtures();
prepared('fixtures');
// Each build graph has one writer. Only control peers go into the staged package.
const workerTargets = [...controls], serviceTargets = [];
if (wants('rpc','dos-instances')) {
    workerTargets.push('package-rpc-client');
    if (wants('rpc')) serviceTargets.push('ntsrv-scenarios');
}
if (wants('ntvdmd-live')) workerTargets.push('ntvdm-export-live-vdd.dll');
if (wants('native-worker')) workerTargets.push('frontend-gui-boundary-test.exe', 'broker-frontend-bootstrap-test.exe');
if (wants('native-monitor', 'dos-recovery')) workerTargets.push('native-gui-startup-probe.exe');
if (wants('dos-recovery')) workerTargets.push('frontend-chain-cui.exe', 'frontend-chain-input.exe');
if (wants('nested-recovery')) workerTargets.push('ntvwm-surviving-client-test.exe');
if (wants('dos-guest-state')) workerTargets.push('ntvwm-geometry-handoff-probe.exe');
if (wants('dos-redirector-netapi')) workerTargets.push('remote-provider-test.exe');
if (needVersions) serviceTargets.push('version-negatives');
const prepareGraph = limitGates(async (arch, graph, targets) => {
    if (!targets.length) return;
    const result = await buildUnitTargets(arch, graph, targets, report('prepare-' + graph + '-' + arch));
    assert.equal(result.exit, 0, 'Fixture build failed: ' + graph);
}, gateLimit);
await join([
    prepareGraph('x86', 'worker', [...new Set(workerTargets)]),
    prepareGraph('x64', 'service', serviceTargets),
    prepareGraph('x64', 'frontend', wants('native-worker') ? ['native-vt-fidelity.exe'] : []),
    prepareGraph('x64', 'launcher', wants('native-worker') ? ['run16-image-classification-test.exe'] : []),
    prepareGraph('x64', 'monitor', needMonitor || wants('dos-guest-state') ? ['monitor-rpc-test.exe'] : [])
]);
const peers = wants('wow-messages') ? ['wow-message-external', 'wow-message-cross', 'wow-message-pending'] : [];
if (wants('library-boundary')) peers.push('lib-win32-matrix');
if (peers.length) await join(['x86', 'x64'].map(arch => prepareGraph(arch, 'ctest', peers)));
prepared('graphs');
const observer = fs.realpathSync(options.Observer);
const guestFixture = options.GuestFixture ?? path.join(build, '.ninja/fixtures-x86/guest-probes/command/G7.COM');
if (Suite !== 'Control' && wants('wow-frontiers')) assert(WindowObserver, 'WOW requires Window observer');
const monitorRpc = needMonitor && insideBuild(options.MonitorRpc ??
    path.join(build, '.ninja/msvc-x64-release/monitor/monitor-rpc-test.exe'));
const stageOptions = { retireOwnedUsers: true };
if (needMonitor || needVersions) {
    const versionBuild = process.env.NTVDM_BROKER_PRODUCT_BUILD ?? path.join(build, '.ninja/msvc-x64-release/service');
    const inputPairs = controls.flatMap(name => [path.join(repo, unitProductRoot('x86'), 'worker', name), name]);
    if (needMonitor) inputPairs.push(monitorRpc, 'monitor-rpc-test.exe');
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

const bootDisk = version => path.join(process.env.NTVDM_TEMP, 'fixtures', 'vdmboot', version);
const systemFile = (version, file) => path.join(bootDisk(version), 'WINDOWS', file);
const integration = 'test/integration/';
const observerArgs = ['--observer', observer];
const sourceArgs = ['--package-root', sourceRuntime, ...observerArgs];

async function runSetupGates(gate, runtime, prepareTask) {
    if (Suite !== 'Control' && wants('guest-media')) await gate('guest-media', () => node('test/integration/observation/verify-guest-media.mjs', [
        runtime, path.join(repo, 'assets/winnt-guest-manifest.json'),
        ...(xp === '1' ? ['h001-h008-package22.csv', 'h032-guest.csv'].map(name => path.join(repo, 'docs/etc/evidence/t485-s1', name)) : [])
    ], { stdout: report('guest-media.txt') }), { priority: 116 });
    if (Suite !== 'Full') return;
    await join([runEarlyWindows(gate), runVdmBoot(gate, prepareTask), runWindows9x(gate),
        runAudioGates(gate), runStorageGates(gate)]);
}

async function join(tasks) {
    const jobs = await Promise.allSettled(tasks);
    const errors = jobs.filter(job => job.status === 'rejected').map(job => job.reason);
    if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));
}

function runEarlyWindows(gate) {
    // Real installation and script contracts have separate media, outputs and leases.
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';
        const priority = v === '101' ? 51 : 24;
        return gate(name, lease => join([
            lease(() => node(integration + 'verify-early-desktop.mjs', [
                ...sourceArgs, '--version', v, '--output-root', report(name)
            ], { timeout: 300000 }), 'desktop', 1, priority),
            lease(() => withScratchDirectory('setup' + v, async scratch => {
                const dir = path.join(scratch, 'r');
                try {
                    await node(integration + 'tools/setup/verify-early-windows-setup.mjs', [
                        '--version', v, '--build-root', dir
                    ]);
                } finally {
                    if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                }
            }), 'scripts', 1, 7)
        ]), { group: true, priority });
    }));
}

function runVdmBoot(gate, prepareTask) {
    // Only selected consumers request installation. Even a retry owns fresh images.
    const win3Versions = ['31', '30', '32'];
    const installs = new Map();
    const installLog = v => report('win' + v + '-install');
    const installed = v => path.join(installLog(v), 'installed');
    function install(v) {
        if (!installs.has(v)) installs.set(v, prepareTask('L4', 'install-' + v, async () => {
            const begin = performance.now();
            await node(integration + 'vdmboot/verify-win3.mjs', [
                ...sourceArgs, '--boot-root', release, '--version', v,
                '--dos-root', bootDisk('dos622'), '--run-root', installLog(v)
            ], { timeout: 600000 });
            writeJson(report('install-' + v + '.json'), { StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
        }, v === '30' ? 83 : 110));
        return installs.get(v);
    }

    async function modes(lease) {
        const profiles = [['31', 's', 18], ['32', 's', 9], ['31', 's-vga', 7], ['30', 'r', 6], ['30', 's', 6]];
        const rows = [];
        await join(profiles.map(async ([v, mode, priority]) => {
            await install(v);
            const label = 'win' + v + '-' + mode;
            await lease(async () => {
                const begin = performance.now();
                await node(integration + 'vdmboot/verify-win3.mjs', [
                    ...sourceArgs, '--boot-root', release, '--installed', installed(v), '--version', v, '--mode', mode,
                    '--run-root', report(label)
                ], { timeout: 300000 });
                rows.push({ Version: v, Mode: mode, StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
            }, label, 1, priority);
        }));
        writeJson(report('win3-vdmboot-modes.json'), rows.sort((a, b) => a.StartMs - b.StartMs));
    }

    return join([
        ...win3Versions.map(v => editors(gate, v, installed(v), {
            before: () => install(v), priority: v === '32' ? 37 : 47
        })),
        gate('dos-vdmboot', () => node(integration + 'vdmboot/verify-directory-boot.mjs', [
            '--system32-root', sourceRuntime, ...observerArgs, '--window-reader', WindowObserver,
            '--boot-root', release, '--dos-root', bootDisk('dos622'), '--dos330-root', bootDisk('dos330'),
            '--dos-family-root', bootDisk('dos'), '--run-root', report('dos-vdmboot')
        ], { timeout: 900000 }), { priority: 77 }),
        gate('win3-vdmboot-modes', modes, { group: true, priority: 18 }),
        gate('patch-relocation', async () => {
            await addonProfile('medium');
            await relocate('link');
            await relocate('ini', '--grp', report('addon-medium/MAIN.GRP'));
        }, { before: () => join([install('31'), install('30')]), priority: 20 })
    ]);
}

function runWindows9x(gate) {
    const me = editors(gate, 'me', bootDisk('me'));
    // Separate the two long startup captures without reserving a slot
    // or blocking 98 through the entire Me editor and shutdown sequence.
    async function afterMeAudio() {
        const receipt = report('winme-vdmboot-windowed-editors/runtime/continuity.json');
        // The suite tree receives unrelated bursts and recursive change
        // notifications can be lost. Observe only the durable capture receipt.
        const { promise: captured, resolve } = Promise.withResolvers();
        const ready = stat => { if (stat.size) resolve(); };
        try {
            fs.watchFile(receipt, { interval: 250 }, ready);
            if (fs.statSync(receipt, { throwIfNoEntry: false })?.size) return;
            // A skipped or failed Me gate must also release the dependency.
            // The outer join owns its verdict.
            await Promise.race([captured, me.catch(() => {})]);
        } finally {
            fs.unwatchFile(receipt, ready);
        }
    }
    return join([
        me, editors(gate, '95', bootDisk('95')),
        editors(gate, '98', bootDisk('98'), { before: afterMeAudio }),
        gate('patch-relocation-95', async () => {
            for (const profile of ['win9x', 'media-win9x']) await addonProfile(profile);
            await relocate('multisz', '--system', systemFile('95', 'SYSTEM.DAT'));
            await relocate('links9x', '--win95', systemFile('95', ''), '--win98', systemFile('98', ''), '--win-me', systemFile('me', ''));
            await node('test/addon/win9x-drv/verify-baseline.mjs', []);
        })
    ]);
}

function editors(gate, v, source, options) {
    const name = 'win' + v + '-vdmboot-windowed-editors';
    return gate(name, () => node(integration + 'ntvdm64-386/verify-win95-editors.mjs', [
        ...sourceArgs, '--install-source', source, '--output-root', report(name), '--editor-version', v,
        '--vdmboot-root', release, '--fullscreen-transitions',
        ...(['95', '98', 'me'].includes(v) ? ['--startup-audio'] : []),
        ...(['31', '95'].includes(v) ? ['--mci-audio'] : []),
        '--driver-image', path.join(release, 'MLTITASK.386'), '--instance-driver', path.join(release, 'INSIGNIA.386'),
        '--guest-user-input', '--save-witness', '--read-write-witness', '--frontend-keyboard',
        '--frontend-mouse-probe-root', path.join(build, '.ninja/fixtures-x64/mouse-tools'),
        ...(v === '95' ? ['--dismiss-welcome-title-hex', 'bbb6d3ad'] :
            v === '98' ? ['--dismiss-welcome-title-hex', 'bbb6d3adbdf8c8eb2057696e646f7773203938'] : [])
    ], { timeout: 900000 }), options);
}

const relocate = (kind, ...args) => node(integration + 'tools/win-path/verify-relocation.mjs', [
    kind, '--bin', release, '--out', report('relocate-' + kind), ...args
]);
const addonProfile = profile => node('test/addon/verify-integration.mjs', [
    '--profile', profile, '--output-root', report('addon-' + profile),
    ...(profile === 'medium' ? ['--installed-root', log] : []),
    ...(profile.startsWith('media-') ? ['--media-root', path.join(process.env.NTVDM_TEMP, 'fixtures/media')] : [])
], { timeout: 600000 });

async function runStorageGates(gate) {
    await gate('guest-lfn', async () => {
        await node(integration + 'verify-guest-lfn.mjs', [...sourceArgs, '--build-root', report('guest-lfn')], {}, 'x64');
    });
}

async function runAudioGates(gate) {
    // The endpoint is exclusive, but neither tier consumes the other's result.
    await join([gate('dos-audio', () => node(integration + 'verify-guest-audio-output.mjs',
        [...sourceArgs, '--case', 'dosaudio', '--build-root', report('dos-audio')], {}, 'x64')),
    gate('guest-audio', async () => {
        await node(integration + 'verify-guest-audio-output.mjs', [...sourceArgs, '--case', 'media', '--build-root', report('audio-output')], {}, 'x64');
        await node(integration + 'verify-win16-multimedia-timer-probe.mjs', [...sourceArgs, '--build-root', report('audio-timer')], {}, 'x64');
    })]);
}

async function runWowFrontiers(gate) {
    if (Suite === 'Control') return;
    await gate('wow-frontiers', async lease => {
        const signatures = {
            winmine: /visible=1 class=(?:00C900A800C000D7 text=00C900A800C000D7|004D0069006E00650073007700650065007000650072 text=004D0069006E00650073007700650065007000650072)/,
            sol: /visible=1 class=(?:005300740061007400690063 text=(?:00C400DA00B400E600B200BB00B900BB|004F007500740020006F00660020006D0065006D006F00720079)|0053006F006C006900740061006900720065 text=0053006F006C006900740061006900720065)/,
            write: /visible=1 class=(?:005300740061007400690063 text=004E006F0074[0-9A-F]+|004D005300570052004900540045005F004D0045004E0055 text=005700720069007400650020002D002000280055006E007400690074006C006500640029)/
        };
        // One physical stage and observer per application. The parent
        // waits without occupying a slot, including on a one-slot run.
        await join(Object.keys(signatures).map(guest => lease(() =>
            withPhysicalRuntimeStage(sourceRuntime, observer, (root, bin) =>
                node('test/integration/observation/observe-wow-frontiers.mjs', [
                    ...observerArgs, '--window-observer', WindowObserver, '--prefix', 'wow-restored',
                    '--package-root', root, '--guests', guest + '.EXE', '--log-root', log, '--wait-target', '1'
                ], { env: { ...controlledEnvironment(bin), MVDM_OBSERVER_SHORT_HISTORY: '1' }, timeout: 480000 }),
            { retireOwnedUsers: true }), guest)));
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
    }, { group: true, priority: 22 });
}

async function runProductGates(gate, runtime, binary, controlled) {
    await join(['Console', 'Window'].flatMap(mode => [false, true].map(nativeOnly => {
        const name = nativeOnly ? mode + '-native' : 'dos-command-' + mode.toLowerCase();
        return gate(name, () => {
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
                ...(mode === 'Window' && !nativeOnly && windowOwned !== '1' && InputPolicy === 'Observed' &&
                    planned.has('dos-recovery') ? ['--window-recovery', '1'] : []),
                '--xp-guest-media', xp, ...(nativeOnly ? ['--cases','direct-seven'] : mode === 'Window' ? [] : ['--guest-fixture-path', guestFixture])
            ], { env, timeout: 480000 });
        // Window follows Console on this runtime. Rank the remaining chain.
        }, { resource: 'product-runtime', priority: nativeOnly ? 2 : mode === 'Console' ? 32 : 12 });
    })));
}

function controlledEnvironment(binary) {
    const env = { ...process.env, PATH: binary + ';' + sys, ...privateDesktop };
    for (const key of ['MVDM_OBSERVER_MILESTONE_INPUT', 'MVDM_OBSERVER_WINDOW_INPUT', 'MVDM_OBSERVER_SHORT_HISTORY']) delete env[key];
    return env;
}

async function runIsolatedProductGates(gate) {
    if (Suite === 'Control' || !wants('dos-command-console', 'dos-command-window', 'Console-native', 'Window-native')) return;
    await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
        const rows = recordIsolatedInputs(runtime, 'product-lane-manifest.json');
        const stage = {root: runtime, source: sourceRuntime};
        await runProductGates((name, perform, options) => gate(name, perform, stage, options), runtime, binary, controlledEnvironment(binary));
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

// A DOS group owns at most two independent guests. Return each lease before
// taking the next job, including when one lane reaches the end first.
async function runDosLanes(lease, jobs) {
    const pending = Object.entries(jobs).values();
    await join(Array.from({ length: Math.min(2, gateLimit) }, async () => {
        for (const [name, run] of pending) await lease(run, name);
    }));
}

async function runIndependentControlGates(gate) {
    if (Suite === 'Product') return;
    const worker = path.join(build, '.ninja/msvc-x86-release/worker');
    const fixtures = path.join(build, '.ninja/fixtures-x86');
    const runtimeArgs = ['--runtime-root', sourceRuntime, ...observerArgs];
    // Each group leases its own package, instance, desktop and logs.
    // Its graph inputs are complete before these processes can start.
    async function routing() {
        await join([gate('native-worker', async () => {
            await node(integration + 'verify-component-fixtures.mjs', [
                ...observerArgs, '--suite', 'native-worker', '--release-root', sourceRuntime, '--output-root', report('native-worker')
            ], { stdout: report('native-worker.txt'), timeout: 300000 });
            await run(path.join(build, '.ninja/msvc-x64-release/launcher/run16-image-classification-test.exe'),
                ['System32/notepad.exe', 'SysWOW64/cmd.exe', 'System32/kernel32.dll', 'System32/cmd.exe'].map(file => path.join(win, file)),
                { stdout: report('run16-image-classification.txt'), supervise: true });
            await node(integration + 'verify-native-vt-fidelity.mjs', [
                ...observerArgs, '--build-root', report('native-vt'), '--verifier', path.join(build, '.ninja/msvc-x64-release/frontend/native-vt-fidelity.exe')
            ]);
            for (const [mode, ...probes] of [
                ['host-root', '--probe', path.join(fixtures, 'native-host-root-probe.exe')],
                ['redirection'],
                ['root-console', '--gui-probe', path.join(worker, 'frontend-gui-boundary-test.exe'),
                    '--identity-probe', path.join(worker, 'broker-frontend-bootstrap-test.exe')]
            ]) await node(integration + 'verify-native-console-routing.mjs', [
                ...sourceArgs, '--case', mode, '--output-root', report('native-' + mode), ...probes,
                ...(mode === 'host-root' ? ['--selected-cases', 'direct'] : [])
            ], { timeout: 420000 });
        }, { priority: 38 }),
        gate('dos-routing', async () => {
            await node(integration + 'verify-native-console-routing.mjs', [
                ...sourceArgs, '--case', 'host-root', '--probe', path.join(fixtures, 'native-host-root-probe.exe'),
                '--selected-cases', 'dos-native,nested-dos-native', '--output-root', report('dos-host-root')
            ], { timeout: 420000 });
            await node(integration + 'verify-native-guest-output.mjs', [
                ...sourceArgs, '--fixture-root', fixtures, '--build-root', report('native-guest-output')
            ]);
            await hookChain('dos');
        }, { priority: 22 }),
        gate('wow-routing', () => hookChain('wow'), { priority: 16 })]);
        async function hookChain(scope) {
            for (const machine of ['I386', 'AMD64']) await node(integration + 'verify-native-hook-chain.mjs', [
                ...runtimeArgs, '--native-machine', machine, '--scope', scope, '--window-observer', WindowObserver, '--log-root', report(scope + '-hooks-' + machine)
            ], { timeout: 600000 });
        }
    }
    async function recovery() {
        await join([gate('nested-recovery', async () => {
            await node(integration + 'verify-native-console-close.mjs', [...sourceArgs, '--output-root', report('native-close')]);
            for (const kind of ['native', 'wow']) await node(integration + 'verify-run16-service-loss.mjs', [
                ...sourceArgs, '--kind', kind, '--require-carrier-cleanup', '--build-root', report('run16-loss-' + kind),
                ...(kind === 'wow' ? ['--readiness-probe', path.join(fixtures, 'wow-mine-host.exe')] : [])
            ]);
            await controller('native-surviving-client', 'survivor');
        }, { priority: 18 }),
        gate('dos-recovery', async lease => {
            const observe = mode => () => node(integration + 'verify-command-observation.mjs', [
                ...runtimeArgs, '--case', mode, '--log-root', report('command-' + mode)
            ], { timeout: 420000 });
            await runDosLanes(lease, {
                typeahead: observe('typeahead'),
                controller: () => controller(['dos-native-returns', 'native-root-frontend', 'native-cmd-dos-repeat',
                    'frontend-chain-a', 'frontend-chain-b'].join(','), 'controller'),
                loss: () => node(integration + 'verify-dos-native-loss.mjs', [
                    ...sourceArgs, '--output-root', report('nested-recovery')
                ], { stdout: report('nested-recovery.txt'), timeout: 300000 }),
                continuous: () => node(integration + 'verify-continuous-worker-chain.mjs', [
                    ...sourceArgs, '--build-root', worker, '--log-prefix', 'chain', '--log-root', report('continuous')
                ]),
                continuation: () => node(integration + 'verify-dos-command-continuation.mjs', [
                    ...sourceArgs, '--fixture-root', path.join(fixtures, 'guest-probes/command'), '--build-root', report('continuation')
                ]),
                handoff: () => node(integration + 'verify-broker-io-handoff.mjs', [
                    ...observerArgs, '--runtime-root', sourceRuntime, '--report-prefix', report('native-chain'),
                    '--case', 'native-native-dos', '--native-machine', 'AMD64'
                ]),
                window: observe('window-input')
            });
        }, { group: true, priority: 35 })]);
        function controller(cases, prefix) {
            return node(integration + 'Verify-CommandExitStatus.mjs', [
                ...sourceArgs, '--log-root', log, '--log-prefix', prefix, '--xp-guest-media', xp, '--cases', cases,
                '--native-survivor-fixture', path.join(worker, 'ntvwm-surviving-client-test.exe')
            ], { env: { ...controlledEnvironment(path.join(sourceRuntime, 'system32')),
                MVDM_OBSERVER_MILESTONE_INPUT: InputPolicy === 'Observed' ? '1' : '0' }, timeout: 600000 });
        }
    }
    await join([
        routing(),
        recovery(),
        gate('native-monitor', async () => {
            await node(integration + 'verify-native-monitor.mjs', [
                ...sourceArgs, '--log-prefix', 'ntmon', '--log-root', report('native-monitor'), '--mode', 'both',
                '--expected-kind', native.has('ntmon.exe') ? 'WIN64' : 'WIN32'
            ]);
            await node(integration + 'verify-monitor-tree-integration.mjs', [
                ...sourceArgs, '--monitor-rpc', monitorRpc, '--log-root', report('monitor-tree')
            ]);
            await node(integration + 'verify-direct-task-trace.mjs', [
                ...sourceArgs, '--monitor-rpc', monitorRpc, '--case', 'Native,Native32', '--log-root', report('direct-trace')
            ]);
            for (const machine of ['I386', 'AMD64']) await node(integration + 'verify-native-machine-projection.mjs', [
                ...runtimeArgs, '--monitor-client', monitorRpc, '--native-machine', machine, '--reentry',
                '--worker-machine', native.has('ntvwm.exe') ? 'AMD64' : 'I386', '--log-root', report('machine-reentry-' + machine)
            ]);
        }, { priority: 26 }),
        (async () => {
            if (Suite === 'Full') {
                await gate('wow-controls', () => node('test/integration/observation/verify-wow-control-boundaries.mjs',
                    ['--evidence-root', report('wow-controls')], { stdout: report('wow-controls.txt'), timeout: 900000 }));
                await gate('wow-window-borrow', () => node('test/integration/observation/verify-wow-task-lifecycle.mjs',
                    ['--case', 'window-borrow', '--build-root', report('wow-window-borrow')],
                    { stdout: report('wow-window-borrow.txt'), timeout: 900000 }), { resource: 'native-graphs' });
                await gate('wow-bitmap', () => node('test/support/unit/verify-native-contracts.mjs',
                    ['--suite', 'wow-bitmap', '--only', 'binding-run', '--output-root', report('wow-bitmap')],
                    { stdout: report('wow-bitmap.txt'), timeout: 420000 }));
            }
        })(),
        (async () => {
            await gate('dos-trace', () => node(integration + 'verify-direct-task-trace.mjs', [
                ...sourceArgs, '--monitor-rpc', monitorRpc, '--case', 'DOS,NestedDOS', '--log-root', report('dos-trace')
            ]), { priority: 9 });
            await gate('ntvdmd-live', async () => {
                const fixture = 'ntvdm-export-live-vdd.dll';
                await node(integration + 'verify-ntvdm-export-live.mjs', [...sourceArgs,
                    '--vdd-binary', path.join(build, '.ninja/msvc-x86-release/worker', fixture),
                    '--build-root', report('ntvdmd-live')], {}, 'x64');
            });
        })()
    ]);
}

async function runGuestControls(gate) {
    if (Suite === 'Product') return;
    const worker = path.join(repo, unitProductRoot('x86'), 'worker');
    const profiles = path.join(build, '.ninja/fixtures-x86/guest-probes/profiles');
    const redirector = gate('dos-redirector-netapi', async lease => {
        assert(TerminalObserver, 'Redirector gate requires the retained Terminal observer');
        await verifyRedirector({
            PackageRoot: sourceRuntime, Observer: observer, TerminalObserver, Case: 'all',
            GuestProbes: path.join(profiles, '../redir'), Provider: path.join(worker, 'remote-provider-test.exe'),
            OutputRoot: report('dos-redirector-netapi')
        }, lease);
    }, { group: true, priority: 71 });
    const state = gate('dos-guest-state', async lease => {
        const runtimeArgs = ['--runtime-root', sourceRuntime, ...observerArgs];
        await runDosLanes(lease, {
            privateDrives: () => node(integration + 'private-drives/verify-dos.mjs', [
                '--package-root', sourceRuntime, '--probe-root', profiles, '--output-root', report('dos-private')
            ], { timeout: 900000 }),
            cpu: () => node(integration + 'verify-cpu-guest-programs.mjs', [
                ...sourceArgs, '--workload', 'All', '--build-root', report('cpu-guest')
            ], { timeout: 900000 }, 'x64'),
            state: () => node(integration + 'verify-dos-guest-state.mjs', [
                '--package-root', sourceRuntime, ...observerArgs,
                '--suite', 'all', '--output-root', report('dos-guest-state')
            ]),
            geometry: () => node(integration + 'verify-text-geometry-handoff.mjs', [
                ...sourceArgs, '--native-probe', path.join(worker, 'ntvwm-geometry-handoff-probe.exe'),
                '--guest-probe', path.join(profiles, 'GRID.COM'), '--log-root', report('dos-grid-handoff')
            ], { timeout: 420000 }),
            memory: () => node(integration + 'verify-memory-transition-guest.mjs', [
                ...runtimeArgs, '--case', 'all', '--build-root', report('memory-transition')
            ], { timeout: 900000 }, 'x86'),
            nls: () => node(integration + 'nls/verify.mjs', [
                '--package-root', sourceRuntime, '--query', path.join(profiles, 'QUERY.COM'), '--output-root', report('dos-nls')
            ], { timeout: 480000 }),
            devices: () => node(integration + 'verify-dos-device-media.mjs', [
                ...sourceArgs, '--environment-probe', path.join(build, '.ninja/fixtures-x86/logon-environment.exe'),
                '--cases', 'share,ansi-absent,ansi-loaded,defaults', '--log-root', report('dos-device-media')
            ], {}, 'x86'),
            xms: () => node(integration + 'verify-xms-block-guest.mjs', [
                ...sourceArgs, '--case', 'All', '--output-root', report('xms-block')
            ]),
            video: () => node(integration + 'verify-video7-mode-flags.mjs', [
                '--runtime-root', sourceRuntime, '--observer-path', observer, '--all-modes', 'both', '--output-root', report('video7')
            ]),
            fcb: () => node(integration + 'verify-dem-fcb-guest.mjs', [...runtimeArgs, '--output-root', report('dem-fcb')])
        });
    }, { group: true, priority: 44 });
    // Only the DOS batch has the L1 prerequisite. Each suite owns its stage.
    function batchGate(name, cases, priority) {
        return gate(name, () => node(integration + 'verify-mixed-batch.mjs', [
            ...observerArgs, '--runtime-root', sourceRuntime, '--guest-fixture', guestFixture,
            '--probe32', path.join(build, '.ninja/fixtures-x86/mixed-batch-cui.exe'),
            '--probe64', path.join(build, '.ninja/fixtures-x64/mixed-batch-cui.exe'),
            ...(cases === 'Native' ? [
                '--gui32', path.join(build, '.ninja/fixtures-x86/mixed-batch-gui.exe'),
                '--gui64', path.join(build, '.ninja/fixtures-x64/mixed-batch-gui.exe')
            ] : []),
            '--window-observer', WindowObserver,
            '--cases', cases, '--log-root', report(name)
        ]), { priority });
    }
    await join([state, redirector.then(() => batchGate('dos-batch', 'Mixed,Search', 22)),
        batchGate('host-batch', 'Native', 13), batchGate('mixed-batch-hooks', 'Wow', 15)]);
}

async function runWowControls(gate) {
    if (Suite !== 'Full') return;
    await gate('wow-guest-controls', async lease => {
        await join([lease(() => node(integration + 'verify-wow-guest-api.mjs', [
            ...sourceArgs, '--case', 'all', '--output-root', report('wow-guest-controls')
        ], { timeout: 900000 }), 'api', 1, 12),
        ...['ui', 'services'].map(lane => lease(() => node(integration + 'verify-wow-additional.mjs', [
            ...sourceArgs, '--lane', lane, '--build-root', report('wow-additional-' + lane), '--windows-root', systemFile('31', ''),
            '--provider-build-root', path.join(build, '.ninja/msvc-x86-release/wow32')
        ], { timeout: 900000 }, 'x64'), lane, 1, 72))]);
    }, { group: true, priority: 86 });
}

async function runWowGates(gate) {
    if (Suite !== 'Full') return;
    await join([
        gate('wow-messages', () => node(integration + 'verify-wow-external-native.mjs', [
            ...sourceArgs, '--manifest-path', path.join(sourceRuntime, 'product-system32-manifest.json'),
            '--build-root', report('wow-messages')
        ], { timeout: 3600000 }, 'x64'), { priority: 30 }),
        gate('wow-dde', async () => {
            for (const loss of [false, true]) await node(integration + 'verify-win16-message-probe.mjs', [
                ...sourceArgs, '--thread-client-view', '--structured-payloads', '--classic-dde',
                ...(loss ? ['--classic-dde-task-loss'] : []), '--build-root', report(loss ? 'wow-dde-loss' : 'wow-dde')
            ], {}, 'x64');
            for (const [name, self, words] of [['init',0,0], ['register',0,0], ['register',1,0],
                ['register',0,1], ['register',1,1]]) await node(integration + 'verify-win16-ddeml-probe.mjs', [
                ...sourceArgs, '--ddeml-image', systemFile('31', 'SYSTEM/DDEML.DLL'),
                '--expected-ddeml-sha256', '6D86DE3A979AB3F4EEAC37EBFD8F43B33F7DC80E50EDE7112903E41DA77FC95B',
                '--case', name, '--self-callback-control', String(self), '--window-word-control', String(words),
                '--build-root', report(`wow-ddeml-${name}-${self}-${words}`)
            ], {}, 'x64');
        }, { priority: 20 }),
        gate('wow-window-lifetime', async () => {
            await node(integration + 'observation/verify-wow-creation-boundaries.mjs', [
                '--case', 'all', '--build-root', report('wow-creation')
            ], { timeout: 900000 });
            await node(integration + 'observation/verify-wow-task-lifecycle.mjs', [
                '--case', 'task-order', '--build-root', report('wow-task-order')
            ], { timeout: 900000 });
            await node(integration + 'verify-win16-shell-hook-probe.mjs', [
                ...sourceArgs, '--case', 'hook', '--build-root', report('wow-cbt')
            ], {}, 'x64');
            await node(integration + 'verify-wow-mine-gameplay.mjs', [
                ...sourceArgs, '--retiring-sibling', '--compiler-driver', path.join(repo, 'tools/build/msvc.cmd'),
                '--build-root', report('wow-retiring-sibling')
            ]);
        }),
        gate('wow-ole-descriptors', () => node(integration + 'verify-win16-shell-hook-probe.mjs', [
            ...sourceArgs, '--case', 'ole-descriptors', '--build-root', report('wow-ole-descriptors'),
            '--provider-build-root', path.join(build, '.ninja/msvc-x86-release/wow32')
        ], { timeout: 1200000 }, 'x64')),
        gate('wow-sol-options', () => node(integration + 'verify-wow-sol-options.mjs', [
            ...sourceArgs, '--build-root', report('sol-options'), '--no-trace', '1'
        ])),
        gate('wow-native-launch', () => node(integration + 'verify-win16-native-launch.mjs', [
            ...sourceArgs, '--build-root', report('wow-native-launch')
        ], {}, 'x64')),
    ]);
}

async function runControlGates(gate, runtime, binary, controlled) {
    if (Suite === 'Product') return;
    const boundArgs = [...observerArgs, '--package-root', runtime];
    const ownedArgs = [...boundArgs, '--process-package-root', runtime, '--log-root', log];
    const env = { ...controlled, MVDM_OBSERVER_SHORT_HISTORY: '1' };
    if (!TerminalObserver && wants('strict-dir')) throw Error('Control gate requires the retained Terminal observer');

    // The shared control stage is exclusive. Each tier owns its own sequence.
    // Rank the serialized chain by its combined cost, not its shortest member.
    const control = (name, run) => gate(name, run, undefined, { priority: 52 });
    function retirement(name, kind) {
        return control(name, () => node(integration + 'verify-broker-retirement.mjs', [
            ...ownedArgs, '--kind', kind, '--log-prefix', name, '--full-deadlines', kind === 'dos' ? '1' : fullDeadlines
        ], { env, timeout: 480000 }));
    }
    function relaunch(name, output) {
        return control(name, () => node(integration + 'verify-frontend-relaunch.mjs', [
            '--case', name, ...boundArgs, '--report-path', report(output)
        ], { env }));
    }
    async function dosControls() {
        await control('strict-dir', () => run(TerminalObserver, ['80', '30', report('strict-dir.txt'), '--s34-full-dir'], {
            env: { ...env, TEST_RUNTIME_ROOT: runtime, MVDM_TEST_DIRECT_CMD: '1', MVDM_TEST_S34_REPEAT_DIR: '1' }
        }));
        await control('modern-edit-return', () => node(integration + 'verify-command-native-edit-return.mjs', [
            ...boundArgs, '--report-path', report('modern-edit.txt'), '--logon-environment', '1'
        ], { env: { ...env, PATH: process.env.PATH, NTVDM_TEST_FIXTURES: runner?.fixtures } }, 'x64'));
        await retirement('retirement-wiring', 'dos');
        await relaunch('cooked-return', 'cooked-return.txt');
        await relaunch('rapid-relaunch', 'rapid.txt');
    }
    async function hostControls() {
        if (wants('version-negatives')) await control('version-negatives', () => node('test/integration/tools/audit/Verify-ProductVersions.mjs', [
            '--build-root', report('version-negative'), '--log-root', report('version-negative/logs'), '--runtime', runtime
        ], { env }));
        await retirement('host-retirement', 'native');
        await relaunch('interactive-relaunch', 'interactive.txt');
        await control('session-isolation', () => node(integration + 'verify-ntvwm-session-management.mjs', [
            ...ownedArgs, '--monitor-rpc', path.join(binary, 'monitor-rpc-test.exe'), '--log-prefix', 'isolation', '--two-sessions', '1'
        ], { env }));
    }
    function programs(name, scope) {
        return gate(name, async () => {
            if (scope !== 'wow') await node(integration + 'verify-original-dos-programs.mjs', [
                ...sourceArgs, '--scope', scope,
                '--environment-probe', path.join(build, '.ninja/fixtures-x64/logon-environment.exe'),
                '--log-root', report(scope + '-xp-tools')
            ], { env: { ...env, NTVDM_TEST_FIXTURES: runner?.fixtures } }, 'x64');
            await node(integration + 'verify-forcedos.mjs', [
                ...sourceArgs, '--case', scope, '--build-root', report('forcedos-' + scope)
            ]);
        }, null, { priority: scope === 'dos' ? 15 : 0 });
    }
    function handoff() {
        // These probes share native build graphs but own their desktops and stages.
        return gate('host-handoff', async () => {
            await node(integration + 'verify-frontend-transport-contracts.mjs', [
                ...observerArgs,
                '--log-root', report('window-controls'), '--log-prefix', 'window'
            ], { timeout: 480000 });
            await node(integration + 'observation/verify-input-source-handoff.mjs',
                ['--log-root', report('source-handoff')], { timeout: 900000 });
            for (const suite of ['native-payload-probes', 'window-contracts']) {
                await node(integration + 'observation/verify-native-payload-checks.mjs',
                    ['--suite', suite, '--evidence-root', report(suite)], { timeout: 360000 });
            }
            await reentry('cmd.exe');
        }, null, { resource: 'native-graphs', priority: 42 });
    }
    async function reentry(program) {
        for (const close of ['0', '1']) {
            await node(integration + 'verify-console-source-handoff.mjs', [
                '--package-root', sourceRuntime, '--observer', TerminalObserver, '--package-observer', observer,
                '--program', program, '--window-close-control', close, '--log-root', report('console-reentry-' + program + '-' + close)
            ], { timeout: 260000 });
        }
    }
    const transfer = handoff();
    const game = gate('dos4gw-nesticle', () => node(integration + 'verify-dos4gw-nesticle.mjs', [
        ...observerArgs, '--runtime-root', sourceRuntime, '--fixture-root', Dos4gwFixtureRoot, ...(Dos4gwPif ? ['--pif-path', Dos4gwPif] : []),
        '--report-root', report('dos4gw-nesticle')
    ], { env }), null, { priority: 18 });
    // Nested handoff leases independent stages from the source package.
    const nested = gate('nested-window-handoff', async () => {
        await reentry('COMMAND.COM');
        await node(integration + 'verify-broker-io-handoff.mjs', [
            ...observerArgs, '--runtime-root', sourceRuntime, '--report-prefix', report('handoff'), '--case', 'nested-window',
            '--window-owned-console', windowOwned, '--guest-path', sys + ';' + win
        ], { env });
    }, null, { priority: 10 });
    await join([transfer, game, nested, dosControls(), hostControls(),
        programs('keyb-tsr-exit', 'dos'), programs('host-tools', 'host'), programs('wow-forcedos', 'wow')]);
}

prepared('inputs');
const preparationMs = ms(start);
try {
    const productManifest = verifyPackage(sourceRuntime);
    writeJson(report('runtime-manifest.json'), productManifest);
    await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
        const controlInputs = recordIsolatedInputs(runtime, 'control-lane-manifest.json');
        const stage = { root: runtime, source: sourceRuntime };
        const controlled = controlledEnvironment(binary);

        const owners = new Map(Object.entries(testTiers(manifest)).flatMap(([tier, names]) =>
            names.map(name => [name, tier])));
        const enqueue = limitGates(async (job, run) => {
            job.StartMs = ms(start);
            try { return await run(); }
            finally {
                job.ReleasedMs = ms(start);
                leases.push(job);
            }
        }, gateLimit, job => job.Slots, job => job.Priority, job => job.Resource,
        // Host bootstrap releases the selected tiers. Other independent Host
        // checks can fill capacity once numbered work has been dispatched.
        job => job.Gate === 'native-gui' || job.Gate === 'guest-media' ? 'L1' : job.Tier);
        function reserve(Tier, Gate, Resource, priority) {
            return (run, Task = Gate, Slots = 1, Priority = priority) =>
                enqueue({ Tier, Gate, Task, Slots, Priority, Resource, ReadyMs: ms(start) }, run);
        }
        function prepareTask(tier, label, run, priority = 0) {
            return reserve(tier, label, undefined, priority)(run);
        }
        async function gate(name, perform, gateStage = stage, options = {}) {
            if (!schedule.start(name)) return;
            const { before, group, priority = 0, width = 1 } = options;
            if (before) await before();
            // Win9x startup measurements use per-worker WASAPI process loopback.
            // Neither a shared endpoint nor its existence check requires a suite lock.
            // Keep MIDI and the legacy sound checks exclusive.
            const required = requirementsByGate[name];
            const exclusive = required.includes('midi-output') ||
                (required.includes('wave-output') && owners.get(name) !== 'L5');
            const resource = exclusive ? 'playback' :
                options.resource ?? (gateStage === stage ? 'control-runtime' : undefined);
            const lease = reserve(owners.get(name), name, resource, priority);
            if (group) return executeGate(name, () => perform(lease), gateStage, 0, lease);
            return lease(() => executeGate(name, perform, gateStage, width), name, width);
        }

        async function executeGate(name, perform, gateStage, slots, lease = run => run()) {
            console.log('RUN ' + name);
            const requirements = [...requirementsByGate[name]];
            const begin = performance.now();
            let status = 'failed', failure = null, environmentFailure = null, entered = false;
            try {
                const shared = requirements.includes('private-desktop');
                const desktopOnly = shared && requirements.length === 1;
                const file = desktopOnly ? 'private-desktop.environment.txt' : name + '.environment.txt';
                if (desktopOnly) await (desktopReady ?? lease(() => desktopReady ??= preflight(requirements, file), 'desktop'));
                else await lease(() => preflight(requirements, file), 'preflight');
                entered = true;
                await desktop.run(shared ? report(file) : undefined, perform);
                status = 'passed';
            } catch (error) {
                failure = error.message;
                if (failure.startsWith('ENVIRONMENT_BLOCKED')) status = 'environment-blocked';
                if (entered) {
                    try { await lease(() => preflight(requirements, name + '.environment-after-failure.txt')); } catch (environmentError) {
                        environmentFailure = environmentError.message;
                        if (environmentFailure.startsWith('ENVIRONMENT_BLOCKED')) status = 'environment-changed';
                    }
                }
                throw error;
            } finally {
                const cleanup = performance.now();
                let cleaned = false;
                try {
                    if (gateStage) await lease(() => {
                        if (runtimePackageUsers(observer, gateStage.root)) retirePhysicalRuntimeUsers(gateStage, observer);
                    });
                    cleaned = true;
                } finally {
                    timings.push({ Gate: name, Slots: slots, StartMs: Math.round(begin - start), ElapsedMs: Math.round(cleanup - begin), CleanupMs: ms(cleanup),
                        Passed: cleaned && status === 'passed', Status: cleaned ? status : 'cleanup-failed',
                        EnvironmentRequirements: requirements, Failure: failure, EnvironmentFailure: environmentFailure });
                    writeJson(report('completed-gates.json'), timings);
                }
            }
            console.log('PASS ' + name);
        }

        async function controls() {
            if (wants('console-input-batch')) await gate('console-input-batch', () => node('test/integration/observation/verify-console-input-batch.mjs', [
                '--build-root', report('console-input-batch'), '--log-path', report('console-input-batch/run.log')
            ], { stdout: report('console-input-batch.txt') }), stage, { priority: 76 });
            if (wants('ntvdm-export-ordinals')) await gate('ntvdm-export-ordinals', async () => {
                const verifier = 'test/integration/observation/verify-ntvdm-export-ordinals.mjs';
                await node(verifier, [
                    path.join(binary, 'ntvdm.exe'), path.join(repo, 'src/ntvdm-exe/export_ordinals.csv'), '15,17,18,155,156,157,158,159,160,161,162,165,167,169,171,172,173,175,177,178,179,181,182,183,184,186,189,190,191,192,194,195,196,199,200,275,311,312,313,314,315,316,317,318,319,320,321,322,323'
                ], { stdout: report('ntvdm-export-ordinals.txt') });
                await node(verifier, [
                    path.join(binary, 'WOW32.DLL'), path.join(repo, 'src/wow32-dll/export_ordinals.csv'),
                    '1,4,5,6,7,8,9,10,11,12,13,14,15,16,17,20,21,22,23,24'
                ], { stdout: report('wow32-export-ordinals.txt') });
            }, stage, { priority: 75 });
            await runControlGates(gate, runtime, binary, controlled);
        }

        // Setup reads the immutable publication. Product and control own separate packages.
        const setupGate = (name, perform, options) => gate(name, perform, null, options);
        // Units use the compiler trees, never the staged control runtime.
        // Keep later shared compiler graph consumers behind that barrier.
        function hostContracts() {
            return setupGate('host-contracts', async () => {
                await node('test/support/unit/run-host-integration.mjs', ['--output-root', report('host-contracts')], { timeout: 900000 });
            }, { resource: 'native-graphs', priority: 56 });
        }
        const units = setupGate('unit-tests', () => node('test/support/unit/verify-audited-unit-checkpoint.mjs', [
            '--output-root', report('unit-tests')
        ], { stdout: report('unit-tests.txt'), timeout: 600000 }), { width: Math.min(4, gateLimit) });
        // The GUI startup witness has a fixed ten-second child wait.
        // Queue this cold launch before the remaining guest gates.
        const gui = gate('native-gui', () => node(integration + 'verify-native-gui-routing.mjs', [
            ...observerArgs, '--package-root', runtime, '--report-prefix', report('gui'), '--full-deadlines', fullDeadlines, ...(monitorRpc ? ['--monitor-rpc', monitorRpc] : [])
        ], { env: controlled }), stage, { priority: 170 });
        const rpc = gui.then(async () => {
            if (!wants('rpc','dos-instances')) return;
            await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
            const inputs = recordIsolatedInputs(runtime, 'rpc-lane-manifest.json');
            const controlled = controlledEnvironment(binary);
            await join([setupGate('rpc', async () => {
            const service = path.join(build, '.ninja/msvc-x64-release/service');
            await run(path.join(service, 'worker-wait-test.exe'), [], { stdout: report('worker-wait.txt') });
            await node(integration + 'ntsrv/verify-service-fixtures.mjs', [
                ...observerArgs, '--fixture', path.join(service, 'basesrv-service-reservation-test.exe'),
                '--log-root', report('service-fixtures')
            ]);
            await node(integration + 'verify-s7-rpc-fixtures.mjs', [
                ...observerArgs, '--package-root', binary, '--report-prefix', report('rpc')
            ], { env: controlled });
            }, { resource: 'rpc-runtime', priority: 104 }),
            setupGate('dos-instances', () => node(integration + 'broker/verify-broker-packages.mjs', [
                'fresh-stage', ...observerArgs, '--package-root', runtime, '--temp-root', runtime,
                '--rpc-probe', path.join(build, '.ninja/msvc-x86-release/worker/package-rpc-client.exe'),
                '--output-root', report('rpc-instances')
            ], { stdout: report('rpc-instances.txt') }), { resource: 'rpc-runtime', priority: 70, width: Math.min(2, gateLimit) })]);
            assert.deepEqual(verifiedPackageManifest(runtime), inputs, 'RPC stage changed');
        }, stageOptions);
        });
        // Relocation reads immutable install files and uses only its own output.
        await join([
            gui.then(() => join([runSetupGates(setupGate, sourceRuntime, prepareTask), controls()])),
            units.then(() => join([runGuestControls(setupGate), runWowControls(setupGate), runWowFrontiers(setupGate), runIsolatedProductGates(gate),
                runIndependentControlGates(setupGate), runWowGates(setupGate)])),
            rpc, units.then(hostContracts)
        ]);
        // Shared integration owns the MIDI endpoint and both CTest build trees.
        // Package reclamation checks require no competing runtime leases.
        await join([
            setupGate('package-stage', () => node('test/integration/tools/build/Test-PackageStage.mjs',
                [...observerArgs, '--build-root', report('package-stage')])),
            setupGate('library-boundary', async () => {
                await node('tools/audit/verify-library-build-boundary.mjs', [], { stdout: report('library-boundary.txt') });
                await node('test/lib-win32/verify_matrix.mjs', [
                    '--x86', path.join(repo, unitProductRoot('x86'), 'shared-tests'),
                    '--x64', path.join(repo, unitProductRoot('x64'), 'shared-tests'),
                    '--log-root', report('lib-win32-matrix'), '--skip-unit-direct', '1'
                ], { timeout: 900000 });
            })
        ]);
        assert.deepEqual(verifiedPackageManifest(runtime), controlInputs, 'Parallel control stage changed');
        assert.deepEqual(verifyPackage(sourceRuntime), productManifest, 'Published runtime changed');
        schedule.verify(timings);
        console.log('PASS ' + (requested.length ? 'targeted gates only (not complete ' + Suite + ')' :
            skipUnits ? 'Full integration gates, units omitted' : Suite + ' selected gates') +
            '; identical ' + productManifest.length + '-file package');
    }, stageOptions);
} finally {
    writeJson(report('timings.json'), { ...contract, Previous: previous, ElapsedMs: ms(start),
        PreparationMs: preparationMs, PreparationBreakdownMs: preparationBreakdown,
        Tiers: tierTimes(manifest, timings, leases), Leases: leases, Gates: timings });
}
