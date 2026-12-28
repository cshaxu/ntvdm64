import { AsyncLocalStorage } from 'node:async_hooks';
import { runShellSession, runPair, runRecovery } from '../../test/integration/dos/user-shell.mjs';
import { readLogonEnvironment } from '../../test/integration/observation/logon-environment.mjs';
import { finishStageBatch } from '../../test/integration/observation/stage-package.mjs';
import { limitGates, runGatePlan } from '../../test/support/gate-budget.mjs';
import { verifyGuestMedia } from '../../test/integration/observation/verify-guest-media.mjs';
import { verifyOrdinals } from '../../test/integration/observation/verify-ntvdm-export-ordinals.mjs';
import { unitGate } from '../../test/support/unit/verify-audited-unit-checkpoint.mjs';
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
import { prepareSuiteDesktop, buildEnvironment, buildRunnerOptions, prepareBuildEnvironments, cmdLine, fixtureReceipt, fixtureOptions, freshEvidence, withScratchDirectory, hashFile, repo, runOwned, writeJson } from '../../test/support/fixture-process.mjs';
import { headlessRun } from '../build/headless-run.mjs';
import { packageBinaryRoot, retirePhysicalRuntimeUsers, runtimePackageUsers, verifiedPackageManifest,
    withPhysicalRuntimeStage } from '../../test/integration/observation/runtime-package.mjs';
const gateLimit = await prepareSuiteDesktop();
const witness = headlessRun(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'), ['--verify'], 10000);
execFileSync(witness.executable, witness.args);
console.error('Verified private desktop, console, dedicated, implicit, negative and supervised child',
    process.env.NTVDM_SUITE_DESKTOP);
const options = fixtureOptions(['RuntimeRoot', 'BuildCache', 'Observer', 'LogRoot'], [
    'Suite', 'PrepareDelivery', 'Level', 'OnlyGates',
    'XpGuestMedia', 'WindowObserver', 'TerminalObserver',
    'NativeHook64', 'NativeWorker', 'NativeFrontend', 'NativeMonitor', 'NativeLauncher', 'NativeService',
    'MonitorRpc', 'Node', 'WowBaselineRoots', 'InputPolicy', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests', 'PreviousReport'
]);
const { Suite = 'Full', Level = 'large', InputPolicy = 'Observed', Node = process.execPath,
    WindowObserver, TerminalObserver, NativeHook64 } = options;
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

const launches = [];
const stageBatch = process.pid + '-' + Date.now();
async function node(relative, args, options = {}, arch) {
    const prepare = performance.now();
    const command = [path.join(repo, relative), ...args];
    const prepared = runner && !options.env;
    const env = prepared ? { ...process.env, ...runner.env,
        NTVDM_TEST_FIXTURES: relative.startsWith('test/integration/') ? runner.fixtures : undefined } :
        { ...(options.env ?? process.env) };
    if (desktop.getStore()) env.NTVDM_TEST_DESKTOP = desktop.getStore();
    if (relative.startsWith('test/integration/')) env.NTVDM_TEST_STAGE_BATCH = stageBatch;
    if (arch) {
        const image = path.join(build, '.ninja/fixtures-' + arch + '/logon-environment.exe');
        const receipt = report('logon-' + arch + '.json');
        if (!logons.has(arch)) logons.set(arch, readLogonEnvironment(image, receipt));
        env.NTVDM_TEST_LOGON = JSON.stringify({ receipt, entries: await logons.get(arch) });
    }
    const row = { Script: relative, StartMs: ms(start), PrepareMs: ms(prepare) };
    launches.push(row);
    try {
        return await run(nodeExe, prepared ? [...runner.args, ...command] : command, { ...options, env, supervise: true });
    } finally {
        row.ElapsedMs = ms(start) - row.StartMs;
    }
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

const groups = fixturePlan(schedule);
const prepare = limitGates(task => task(), gateLimit);
// Each build graph has one writer. Only control peers go into the staged package.
const workerTargets = [...controls];
if (wants('native-worker')) workerTargets.push('frontend-gui-boundary-test.exe', 'broker-frontend-bootstrap-test.exe');
if (wants('native-monitor')) workerTargets.push('native-gui-startup-probe.exe');
if (wants('nested-recovery')) workerTargets.push('ntvwm-surviving-client-test.exe');
const prepareGraph = (arch, graph, targets) => prepare(async () => {
    if (!targets.length) return;
    const result = await buildUnitTargets(arch, graph, targets, report('prepare-' + graph + '-' + arch));
    assert.equal(result.exit, 0, 'Fixture build failed: ' + graph);
});
async function prepareFixtures(extra = []) {
    const inputs = {};
    await join([...extra, ...Object.entries(groups).map(([arch, targets]) => prepare(async () => {
        if (!targets.length) return;
        const result = await buildUnitTargets(arch, 'fixtures', targets, report('prepare-' + arch));
        assert.equal(result.exit, 0, 'Guest fixture preparation failed: ' + arch);
        for (const target of targets) {
            const receipt = fixtureReceipt(arch, target, result);
            if (receipt) inputs[arch + '/' + target] = receipt;
        }
    })),
        prepare(checkGuestMedia),
        prepareGraph('x86', 'worker', [...new Set(workerTargets)]),
        prepareGraph('x64', 'frontend', wants('native-worker') ? ['native-vt-fidelity.exe'] : []),
        prepareGraph('x64', 'launcher', wants('native-worker') ? ['run16-image-classification-test.exe'] : []),
        prepareGraph('x64', 'monitor', needMonitor ? ['monitor-rpc-test.exe'] : [])
    ]);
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
    const earlyOnly = schedule.integrationOnly(...manifest.tiers.L3, ...manifest.tiers.L1);
    let runner;
    if (earlyOnly) {
        // Early desktops and the shell need only the selected fixture graph.
        await prepareBuildEnvironments(Object.keys(groups).filter(arch => groups[arch].length), Math.min(2, gateLimit));
        runner = { args: [], env: {} };
    } else runner = await buildRunnerOptions();
    prepared('toolchains');
    const extra = [];
    if (!schedule.integrationOnly(...manifest.tiers.L3, ...manifest.tiers.L4, ...manifest.tiers.L1)) extra.push(prepare(async () => {
        const begin = performance.now();
        await batch('tools/build/bootstrap.cmd', [], { env: await buildEnvironment('x64') });
        assert(fs.existsSync(path.join(build, '.ninja/build-tools/prepare-test-inputs.cmd')), 'Guest input copier missing');
        runner.env.NTVDM_TEST_INPUTS_READY = '1';
        preparationBreakdown.bootstrap = ms(begin);
    }));
    const inputs = await prepareFixtures(extra);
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
const peers = wants('wow-messages') ? ['wow-message-external', 'wow-message-cross', 'wow-message-pending'] : [];
if (peers.length) await join(['x86', 'x64'].map(arch => prepareGraph(arch, 'ctest', peers)));
prepared('graphs');
const observer = fs.realpathSync(options.Observer);
if (Suite !== 'Control' && wants('wow-frontiers')) assert(WindowObserver, 'WOW requires Window observer');
const monitorRpc = needMonitor && insideBuild(options.MonitorRpc ??
    path.join(build, '.ninja/msvc-x64-release/monitor/monitor-rpc-test.exe'));
const stageOptions = { retireOwnedUsers: true };
if (needMonitor) {
    const name = 'monitor-rpc-test.exe';
    let monitor = monitorRpc;
    if (path.basename(monitor) !== name) {
        const root = report('control-inputs');
        await batch('test/integration/setup/prepare-test-inputs.cmd', [root, monitor, name],
            runner ? { env: { NTVDM_TEST_INPUTS_READY: '1' } } : {});
        monitor = path.join(root, name);
    }
    stageOptions.testFiles = [...controls.map(file => path.join(repo, unitProductRoot('x86'), 'worker', file)), monitor];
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

function verifyPackage(root, checkExports = false) {
    const binary = packageBinaryRoot(root);
    const published = verifiedPackageManifest(root, (name, bytes) => {
        if (name === 'ntvdm.exe') verifyHostManifest(bytes, name);
        if (checkExports && (name === 'ntvdm.exe' || name === 'wow32.dll')) {
            const begin = performance.now();
            const key = name.split('.')[0];
            const retired = key === 'ntvdm' ?
                '15,17,18,155,156,157,158,159,160,161,162,165,167,169,171,172,173,175,177,178,179,181,182,183,184,186,189,190,191,192,194,195,196,199,200,275,311,312,313,314,315,316,317,318,319,320,321,322,323' :
                '1,4,5,6,7,8,9,10,11,12,13,14,15,16,17,20,21,22,23,24';
            const contract = path.join(repo, 'src', name.replace('.', '-'), 'export_ordinals.csv');
            const receipt = verifyOrdinals(path.join(binary, name), bytes, contract, retired);
            fs.writeFileSync(report(key + '-export-ordinals.txt'), receipt, {flag: 'wx'});
            preparationBreakdown[key + '-export-ordinals'] = ms(begin);
        }
        const machine = name === 'nthook64.dll' || native.has(name) ? 0x8664 : 0x14c;
        assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), machine, 'Wrong runtime machine: ' + name);
    });
    const rows = new Map(published.map(row => [row.name.toLowerCase(), row]));
    const names = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL'];
    function matchCache(name, input = path.join(cache, name)) {
        const row = rows.get(name.toLowerCase());
        assert(row, 'Package manifest lacks build input: ' + name);
        assert.equal(hashFile(input), row.sha256.toUpperCase(), 'Build cache/manifest input mismatch: ' + name);
    }
    for (const name of names) matchCache(name, native.get(name));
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
    const manifest = names.map(Name => {
        const row = rows.get(Name.toLowerCase());
        return { Name, Sha256: row.sha256, Machine: row.machine };
    });
    return { published, manifest };
}

const bootDisk = version => path.join(process.env.NTVDM_TEMP, 'fixtures', 'vdmboot', version);
const systemFile = (version, file) => path.join(bootDisk(version), 'WINDOWS', file);
const integration = 'test/integration/';
const observerArgs = ['--observer', observer];
const sourceArgs = ['--package-root', sourceRuntime, ...observerArgs];

async function runSetupGates(gate, runtime, prepareTask) {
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

        return gate(name, lease => join([
            lease(() => node(integration + 'verify-early-desktop.mjs', [
                ...sourceArgs, '--version', v, '--output-root', report(name)
            ], { timeout: 300000 }), 'desktop'),
            lease(() => withScratchDirectory('setup' + v, async scratch => {
                const dir = path.join(scratch, 'r');
                try {
                    await node(integration + 'tools/setup/verify-early-windows-setup.mjs', [
                        '--version', v, '--build-root', dir
                    ]);
                } finally {
                    if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                }
            }), 'scripts')
        ]), { group: true });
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
        }));
        return installs.get(v);
    }
    const rows = [], modes = [];
    if (wants('win3-vdmboot-modes')) {
        for (const [v, mode] of [['30', 'r'], ['30', 's'], ['31', 's'], ['31', 's-vga'], ['32', 's']]) {
            const label = 'win' + v + '-' + mode;
            modes.push(prepareTask('L4', label, () => desktop.run(report('private-desktop.environment.txt'), async () => {
                const begin = performance.now();
                await node(integration + 'vdmboot/verify-win3.mjs', [
                    ...sourceArgs, '--boot-root', release, '--installed', installed(v), '--version', v, '--mode', mode,
                    '--run-root', report(label)
                ], { timeout: 300000 });
                rows.push({ Version: v, Mode: mode, StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
            }), [install(v)]));
        }
    }
    return join([
        ...win3Versions.filter(v => wants('win' + v + '-vdmboot-windowed-editors')).map(v =>
            editors(gate, v, installed(v), { dependsOn: [install(v)] })),
        gate('dos-vdmboot', () => node(integration + 'vdmboot/verify-directory-boot.mjs', [
            '--system32-root', sourceRuntime, ...observerArgs, '--window-reader', WindowObserver,
            '--boot-root', release, '--dos-root', bootDisk('dos622'), '--dos330-root', bootDisk('dos330'),
            '--dos-family-root', bootDisk('dos'), '--run-root', report('dos-vdmboot')
        ], { timeout: 900000 })),
        gate('win3-vdmboot-modes', () => writeJson(report('win3-vdmboot-modes.json'),
            rows.sort((a, b) => a.StartMs - b.StartMs)), { dependsOn: modes }),
        gate('patch-relocation', async () => {
            await addonProfile('medium');
            await relocate('link');
            await relocate('ini', '--grp', report('addon-medium/MAIN.GRP'));
        }, { dependsOn: wants('patch-relocation') ? [install('31'), install('30')] : [] })
    ]);
}

function runWindows9x(gate) {
    const capture = {resource: 'startup-capture'};
    return join([
        editors(gate, 'me', bootDisk('me'), capture),
        editors(gate, '95', bootDisk('95')),
        editors(gate, '98', bootDisk('98'), capture),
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
    const run = () => node(integration + 'ntvdm64-386/verify-win95-editors.mjs', [
        ...sourceArgs, '--install-source', source, '--output-root', report(name), '--editor-version', v,
        '--vdmboot-root', release, '--fullscreen-transitions',
        ...(['95', '98', 'me'].includes(v) ? ['--startup-audio'] : []),
        ...(['31', '95'].includes(v) ? ['--mci-audio'] : []),
        '--driver-image', path.join(release, 'MLTITASK.386'), '--instance-driver', path.join(release, 'INSIGNIA.386'),
        '--guest-user-input', '--save-witness', '--read-write-witness', '--frontend-keyboard',
        '--frontend-mouse-probe-root', path.join(build, '.ninja/fixtures-x64/mouse-tools'),
        ...(v === '95' ? ['--dismiss-welcome-title-hex', 'bbb6d3ad'] :
            v === '98' ? ['--dismiss-welcome-title-hex', 'bbb6d3adbdf8c8eb2057696e646f7773203938'] : [])
    ], { timeout: 900000 });
    return gate(name, async release => {
        if (!options?.resource) return run();
        // The capture device is free as soon as startup has a durable receipt.
        const receipt = report(name + '/runtime/continuity.json');
        function ready(stat) {
            if (stat.size) {
                fs.unwatchFile(receipt, ready);
                release();
            }
        }
        fs.watchFile(receipt, { interval: 250 }, ready);
        try { return await run(); }
        finally { fs.unwatchFile(receipt, ready); }
    }, options);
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
    await gate('guest-audio', async () => {
        await node(integration + 'verify-guest-audio-output.mjs', [...sourceArgs, '--case', 'media', '--build-root', report('audio-output')], {}, 'x64');
        await node(integration + 'verify-win16-multimedia-timer-probe.mjs', [...sourceArgs, '--build-root', report('audio-timer')], {}, 'x64');
    });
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
            guest === 'winmine' ? node(integration + 'verify-wow-mine-gameplay.mjs', [
                ...sourceArgs, '--retiring-sibling', '--compiler-driver', path.join(repo, 'tools/build/msvc.cmd'),
                '--window-observer', WindowObserver, '--build-root', report('wow-winmine')
            ]) : withPhysicalRuntimeStage(sourceRuntime, observer, (root, bin) =>
                node('test/integration/observation/observe-wow-frontiers.mjs', [
                    ...observerArgs, '--window-observer', WindowObserver, '--prefix', 'wow-restored',
                    '--package-root', root, '--guests', guest + '.EXE', '--log-root', log, '--wait-target', '1'
                ], { env: { ...controlledEnvironment(bin), MVDM_OBSERVER_SHORT_HISTORY: '1' }, timeout: 480000 }),
            { retireOwnedUsers: true }), guest)));
        const retained = JSON.parse(text(path.join(repo,
            'docs/etc/evidence/t492-s1/s3-wow-native-capture-and-frontiers.json'))).frontiers;
        for (const [guest, pattern] of Object.entries(signatures)) {
            const interactive = guest === 'winmine';
            const current = text(report(interactive ? 'wow-winmine/windows.txt' : 'wow-restored-' + guest + '-windows.txt')).split('sample-ms=').at(-1);
            const outcome = text(report(interactive ? 'wow-winmine/observer.txt' : 'wow-restored-' + guest + '.txt'));
            const saved = retained.filter(row => row.name === guest);
            assert(saved.length === 1 && pattern.test(saved[0].signature) && saved[0].alive === true,
                'Invalid retained WOW baseline: ' + guest);
            assert(current.includes(saved[0].signature) && current.includes('alive=1'), 'WOW frontier changed: ' + guest);
            if (interactive) assert(outcome.includes('result=exited') && outcome.includes('exit=0x00000000'));
            else assert(outcome.includes('result=' + saved[0].observerResult) &&
                outcome.includes('exit=' + saved[0].observerCode), 'WOW observation changed: ' + guest);
            for (const root of baselineRoots ?? []) {
                const baseline = ['wow-restored-', 'closure-wow-r001-', 'wow-'].map(prefix =>
                    path.join(root, prefix + guest + '-windows.txt')).find(file => fs.existsSync(file));
                assert(baseline, 'Missing WOW baseline for ' + guest + ' in ' + root);
                const signature = pattern.exec(text(baseline))?.[0];
                assert(signature && current.includes(signature) && current.includes('alive=1'), 'WOW frontier changed: ' + guest);
                const prior = text(baseline.replace(/-windows\.txt$/, '.txt'));
                for (const marker of ['result=timeout', 'exit=0x53504354']) {
                    assert(prior.includes(marker) && (interactive || outcome.includes(marker)), 'WOW observation changed: ' + guest);
                }
            }
        }
    }, { group: true });
}

function controlledEnvironment(binary) {
    const env = { ...process.env, PATH: binary + ';' + sys, ...privateDesktop };
    for (const key of ['MVDM_OBSERVER_MILESTONE_INPUT', 'MVDM_OBSERVER_WINDOW_INPUT', 'MVDM_OBSERVER_SHORT_HISTORY']) delete env[key];
    return env;
}

function recordIsolatedInputs(runtime, evidence, published) {
    const rows = verifiedPackageManifest(runtime);
    assert.deepEqual(rows, published, 'Parallel stage differs from the published package');
    assert.notEqual(fs.realpathSync(runtime), sourceRuntime, 'Private lane reused writable release directory');
    writeJson(report(evidence), rows);
    return rows;
}

async function runIndependentControlGates(gate, stage, binary, controlled) {
    if (Suite === 'Product') return;
    const worker = path.join(build, '.ninja/msvc-x86-release/worker');
    const fixtures = path.join(build, '.ninja/fixtures-x86');
    const runtimeArgs = ['--runtime-root', sourceRuntime, ...observerArgs];
    const runtime = stage.root;
    // Only the staged peer uses the control package. Release it on retirement.
    function paired(name, id, peer, independent) {
        gate(name, lease => join([
            lease(async () => {
                try { await peer(); } finally { retireStage(stage); }
            }, id, 1, 'control-runtime'),
            lease(independent, name)
        ]), { group: true });
    }
    async function routing() {
        await join([paired('native-worker', 'gui', () => node(integration + 'verify-native-gui-routing.mjs', [
                ...observerArgs, '--package-root', runtime, '--report-prefix', report('gui'),
                '--full-deadlines', fullDeadlines, '--monitor-rpc', monitorRpc
            ], { env: controlled }), async () => {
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
        }),
        gate('wow-routing', async () => {
            for (const machine of ['I386', 'AMD64']) await node(integration + 'verify-native-hook-chain.mjs', [
                ...runtimeArgs, '--native-machine', machine, '--scope', 'wow', '--window-observer', WindowObserver, '--log-root', report('wow-hooks-' + machine)
            ], { timeout: 600000 });
        })]);
    }
    async function recovery() {
        await gate('nested-recovery', async () => {
            await node(integration + 'verify-native-console-close.mjs', [...sourceArgs, '--output-root', report('native-close')]);
            for (const kind of ['native', 'wow']) await node(integration + 'verify-run16-service-loss.mjs', [
                ...sourceArgs, '--kind', kind, '--require-carrier-cleanup', '--build-root', report('run16-loss-' + kind),
                ...(kind === 'wow' ? ['--readiness-probe', path.join(fixtures, 'wow-mine-host.exe')] : [])
            ]);
            await node(integration + 'verify-native-surviving-client.mjs', [
                ...sourceArgs, '--log-root', log, '--xp-guest-media', xp,
                '--native-survivor-fixture', path.join(worker, 'ntvwm-surviving-client-test.exe')
            ], { env: controlledEnvironment(packageBinaryRoot(sourceRuntime)), timeout: 600000 });
        });
    }
    await join([
        routing(),
        recovery(),
        paired('native-monitor', 'session', () => node(integration + 'verify-ntvwm-session-management.mjs', [
                ...observerArgs, '--package-root', runtime, '--process-package-root', runtime,
                '--log-root', log, '--monitor-rpc', path.join(binary, 'monitor-rpc-test.exe'),
                '--log-prefix', 'isolation', '--two-sessions', '1'
            ], { env: { ...controlled, MVDM_OBSERVER_SHORT_HISTORY: '1' } }), async () => {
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
        }),
        (async () => {
            if (Suite === 'Full') {
                await gate('wow-window-borrow', () => node('test/integration/observation/verify-wow-task-lifecycle.mjs',
                    ['--case', 'window-borrow', '--build-root', report('wow-window-borrow')],
                    { stdout: report('wow-window-borrow.txt'), timeout: 900000 }), { resource: 'native-graphs' });
                await gate('wow-bitmap', () => node('test/support/unit/verify-native-contracts.mjs',
                    ['--suite', 'wow-bitmap', '--only', 'binding-run', '--output-root', report('wow-bitmap')],
                    { stdout: report('wow-bitmap.txt'), timeout: 420000 }));
            }
        })()
    ]);
}

function retireStage(stage) {
    if (runtimePackageUsers(observer, stage.root)) retirePhysicalRuntimeUsers(stage, observer);
}

async function runWowControls(gate) {
    if (Suite !== 'Full') return;
    await gate('wow-guest-controls', async lease => {
        await join([lease(() => node('test/support/unit/run-host-integration.mjs',
            ['--tier', 'L2', '--output-root', report('L2-contracts')], { timeout: 900000 }), 'L2-contracts', 1, 'native-graphs'),
        lease(() => node(integration + 'verify-wow-guest-api.mjs', [
            ...sourceArgs, '--case', 'all', '--output-root', report('wow-guest-controls')
        ], { timeout: 900000 }), 'api'),
        ...['ui', 'services'].map(lane => lease(() => node(integration + 'verify-wow-additional.mjs', [
            ...sourceArgs, '--lane', lane, '--build-root', report('wow-additional-' + lane), '--windows-root', systemFile('31', ''),
            '--provider-build-root', path.join(build, '.ninja/msvc-x86-release/wow32')
        ], { timeout: 900000 }, 'x64'), lane))]);
    }, { group: true });
}

async function runWowGates(gate) {
    if (Suite !== 'Full') return;
    await join([
        gate('wow-messages', () => node(integration + 'verify-wow-external-native.mjs', [
            ...sourceArgs, '--manifest-path', path.join(sourceRuntime, 'product-system32-manifest.json'),
            '--build-root', report('wow-messages')
        ], { timeout: 3600000 }, 'x64')),
        gate('wow-dde', async () => {
            for (const loss of [false, true]) await node(integration + 'verify-win16-message-probe.mjs', [
                ...sourceArgs, '--thread-client-view', '--structured-payloads', '--classic-dde',
                ...(loss ? ['--classic-dde-task-loss'] : []), '--build-root', report(loss ? 'wow-dde-loss' : 'wow-dde')
            ], {}, 'x64');
            await node(integration + 'verify-win16-ddeml-probe.mjs', [
                ...sourceArgs, '--ddeml-image', systemFile('31', 'SYSTEM/DDEML.DLL'),
                '--expected-ddeml-sha256', '6D86DE3A979AB3F4EEAC37EBFD8F43B33F7DC80E50EDE7112903E41DA77FC95B',
                '--build-root', report('wow-ddeml')
            ], {}, 'x64');
        }),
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

async function runControlGates(gate) {
    if (Suite === 'Product') return;
    await join([
        gate('mixed-batch-hooks', () => node(integration + 'verify-mixed-batch.mjs', [
            ...observerArgs, '--runtime-root', sourceRuntime,
            '--probe64', path.join(build, '.ninja/fixtures-x64/mixed-batch-cui.exe'),
            '--window-observer', WindowObserver, '--cases', 'Wow', '--log-root', report('mixed-batch-hooks')
        ])),
        gate('wow-forcedos', () => node(integration + 'verify-forcedos.mjs', [
            ...sourceArgs, '--case', 'wow', '--build-root', report('forcedos-wow')
        ]))
    ]);
}

// Artifact checks use the immutable delivery once, before guest launches.
function checkGuestMedia() {
    const begin = performance.now();
    const receipts = xp === '1' ? ['h001-h008-package22.csv', 'h032-guest.csv'].map(name =>
        path.join(repo, 'docs/etc/evidence/t485-s1', name)) : [];
    const result = verifyGuestMedia(sourceRuntime, path.join(repo, 'assets/winnt-guest-manifest.json'), receipts);
    fs.writeFileSync(report('guest-media.txt'), result + '\n', { flag: 'wx' });
    preparationBreakdown['guest-media'] = ms(begin);
}
prepared('inputs');
let preparationMs = ms(start);
try {
    const productManifest = verifyPackage(sourceRuntime, true);
    preparationMs = ms(start);
    writeJson(report('runtime-manifest.json'), productManifest.manifest);
    await withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary) => {
        const controlInputs = recordIsolatedInputs(runtime, 'control-lane-manifest.json', productManifest.published);
        const stage = { root: runtime, source: sourceRuntime };
        const controlled = controlledEnvironment(binary);

        const owners = new Map(Object.entries(testTiers(manifest)).flatMap(([tier, names]) =>
            names.map(name => [name, tier])));
        const jobs = [];
        function observe(job, phase) {
            if (phase === 'ready') job.ready = ms(start);
            if (phase === 'start') job.start = ms(start);
            if (phase === 'finish') leases.push({
                Tier: job.tier, Gate: job.parent ?? job.id, Task: job.id, Slots: job.slots,
                Resource: job.resource, ReadyMs: job.ready, StartMs: job.start, ReleasedMs: ms(start)
            });
        }
        function prepareTask(tier, id, run, dependsOn = []) {
            jobs.push({tier, id, run, dependsOn});
            return id;
        }
        function gate(name, perform, gateStage = stage, options = {}) {
            if (!schedule.start(name)) return;
            const { dependsOn = [], group, width = 1 } = options;
            // Win9x startup measurements use per-worker WASAPI process loopback.
            // Neither a shared endpoint nor its existence check requires a suite lock.
            // Keep MIDI and the legacy sound checks exclusive.
            const required = requirementsByGate[name];
            const exclusive = required.includes('midi-output') ||
                (required.includes('wave-output') && owners.get(name) !== 'L5');
            const resource = exclusive ? 'playback' :
                options.resource ?? (gateStage === stage ? 'control-runtime' : undefined);
            const tier = owners.get(name);
            jobs.push({ id: name, tier, dependsOn, group, slots: group ? 0 : width, resource, run(token) {
                if (!group) return executeGate(name, () => perform(token), gateStage, width);
                const lease = (run, id = name, slots = 1, lock = resource) => {
                    const context = desktop.getStore();
                    return token({id, slots, resource: lock, run: () => desktop.run(context, run)});
                };
                return executeGate(name, () => perform(lease), gateStage, 0, lease);
            }});
        }

        async function executeGate(name, perform, gateStage, slots, lease = run => run()) {
            console.log((slots ? 'RUN ' : 'QUEUE ') + name);
            const requirements = [...requirementsByGate[name]];
            const begin = performance.now();
            let status = 'failed', failure = null, environmentFailure = null, entered = false, preflightMs = 0;
            try {
                const shared = requirements.includes('private-desktop');
                const desktopOnly = shared && requirements.length === 1;
                const file = desktopOnly ? 'private-desktop.environment.txt' : name + '.environment.txt';
                if (!desktopOnly && name !== 'unit-tests') await lease(async () => {
                    const since = performance.now();
                    try { await preflight(requirements, file); }
                    finally { preflightMs = ms(since); }
                }, 'preflight');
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
                    if (gateStage) await lease(() => retireStage(gateStage));
                    cleaned = true;
                } finally {
                    timings.push({ Gate: name, Slots: slots, StartMs: Math.round(begin - start), ElapsedMs: Math.round(cleanup - begin), CleanupMs: ms(cleanup),
                        Passed: cleaned && status === 'passed', Status: cleaned ? status : 'cleanup-failed',
                        PreflightMs: preflightMs, EnvironmentRequirements: requirements, Failure: failure, EnvironmentFailure: environmentFailure });
                    writeJson(report('completed-gates.json'), timings);
                }
            }
            console.log('PASS ' + name);
        }

        // Standalone gates lease their own stages from the published package.
        const setupGate = (name, perform, options) => gate(name, perform, null, options);

        if (schedule.start('unit-tests')) {
            const units = unitGate(report('unit-tests'), gateLimit,
                line => {
                    if (process.env.NTVDM_TRACE_ENTRY) console.log(line);
                    fs.appendFileSync(report('unit-tests.txt'), line + '\n');
                });
            jobs.push({ ...units, run: submit => executeGate(units.id, () => units.run(submit), null, 0) });
        }
        gate('dos-shell', async lease => {
            const out = report('dos-shell');
            await lease(() => runShellSession(runtime, binary, observer, out, () => retireStage(stage)));
            await lease(() => runPair(runtime, binary, observer, out), 'dos-pair', 2);
            await lease(() => runRecovery(runtime, binary, observer, out), 'dos-recovery');
        }, stage, { group: true });
        await join([runSetupGates(setupGate, sourceRuntime, prepareTask), runControlGates(setupGate),
            runWowControls(setupGate), runWowFrontiers(setupGate), runWowGates(setupGate),
            runIndependentControlGates(setupGate, stage, binary, controlled)]);
        assert.deepEqual(new Set(jobs.map(job => job.id).filter(id => planned.has(id))),
            new Set([...planned].filter(id => !retained.has(id))), 'Incomplete task registration');
        if (requirementsByGate['unit-tests'].length && jobs.some(({id}) => id === 'unit-tests'))
            await preflight(requirementsByGate['unit-tests'], 'unit-tests.environment.txt');
        if (jobs.some(({id}) => requirementsByGate[id]?.includes('private-desktop')))
            await preflight(['private-desktop'], 'private-desktop.environment.txt');
        writeJson(report('dependencies.json'), jobs.map(({id, tier, dependsOn, resource, slots, group}) =>
            ({id, tier, dependsOn, resource, slots, group})));
        await runGatePlan(jobs, gateLimit, observe);
        assert.deepEqual(verifiedPackageManifest(runtime), controlInputs, 'Parallel control stage changed');
        assert.deepEqual(verifyPackage(sourceRuntime), productManifest, 'Published runtime changed');
        schedule.verify(timings);
        console.log('PASS ' + (requested.length ? 'targeted gates only (not complete ' + Suite + ')' :
            skipUnits ? 'Full integration gates, units omitted' : Suite + ' selected gates') +
            '; identical ' + productManifest.manifest.length + '-file package');
    }, stageOptions);
} finally {
    try {
        if (launches.length) finishStageBatch(stageBatch, root => assert.equal(runtimePackageUsers(observer, root), ''));
    } finally {
        if (process.env.NTVDM_TRACE_ENTRY) {
            console.log('preparation-ms', JSON.stringify(preparationBreakdown));
            for (const row of leases)
                console.log('lease-ms', row.Gate, row.Task, row.Slots, row.StartMs - row.ReadyMs, row.ReleasedMs - row.StartMs);
            for (const row of launches)
                console.log('script-ms', row.Script, row.PrepareMs, row.ElapsedMs);
        }
        writeJson(report('timings.json'), { ...contract, Previous: previous, ElapsedMs: ms(start),
            PreparationMs: preparationMs, PreparationBreakdownMs: preparationBreakdown,
            Tiers: tierTimes(manifest, timings, leases), Leases: leases, Launches: launches, Gates: timings });
    }
}
