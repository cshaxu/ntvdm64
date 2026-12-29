import { AsyncLocalStorage } from 'node:async_hooks';
import { finishStageBatch } from '../../test/integration/observation/stage-package.mjs';
import { limitGates, runGatePlan } from '../../test/support/gate-budget.mjs';
import { verifyGuestMedia } from '../../test/integration/observation/verify-guest-media.mjs';
import { verifyOrdinals } from '../../test/integration/observation/verify-ntvdm-export-ordinals.mjs';
import { verifyHostManifest } from '../../test/support/pe-image.mjs';
import { buildUnitTargets } from '../../test/support/build-targets.mjs';
import { gatePlan, testTiers, tierTimes, dispatch, fixturePlan } from './gate-plan.mjs';
import { passedGates } from './retry-gates.mjs';
import assert from 'node:assert/strict';
import { execFile, execFileSync } from '../../test/support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { prepareSuiteDesktop, buildEnvironment, buildRunnerOptions, prepareBuildEnvironments, cmdLine, fixtureReceipt, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../test/support/fixture-process.mjs';
import { headlessRun } from '../build/headless-run.mjs';
import { packageBinaryRoot, verifiedPackageManifest,
    withPhysicalRuntimeStage } from '../../test/integration/observation/runtime-package.mjs';
const scope = process.env.NTVDM_LAYER_SCOPE || 'all';
const gateLimit = await prepareSuiteDesktop();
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
const windowOwned = options.WindowOwnedConsole ?? '0';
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
let queueReadyMs;
const schedule = dispatch(planned, retained);
const { wants } = schedule;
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
    if (process.env.NTVDM_TRACE_ENTRY && supervise && fs.existsSync(output))
        for (const row of text(output).split(/\r?\n/))
            if (/^[\w. -]+ ms \d+$/.test(row) || row.startsWith('WOW recovery {')) console.log(row);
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

const launches = [];
const stageBatch = process.pid + '-' + Date.now();
async function node(relative, args, options = {}) {
    const prepare = performance.now();
    const command = [path.join(repo, relative), ...args];
    const prepared = runner && !options.env;
    const env = prepared ? { ...process.env, ...runner.env,
        NTVDM_TEST_FIXTURES: relative.startsWith('test/integration/') ? runner.fixtures : undefined } :
        { ...(options.env ?? process.env) };
    if (desktop.getStore()) env.NTVDM_TEST_DESKTOP = desktop.getStore();
    if (relative.startsWith('test/integration/')) env.NTVDM_TEST_STAGE_BATCH = stageBatch;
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

const tiers = testTiers(manifest);
const active = Object.keys(tiers).filter(tier => wants(...tiers[tier]));
const layers = await Promise.all(active.filter(tier => tier !== 'L0').map(tier =>
    import('../../test/integration/' + manifest.entries[tier] + '.mjs')));
const groups = fixturePlan(schedule, manifest);
const prepare = limitGates(task => task(), gateLimit);
async function prepareFixtures(builds = [], extra = []) {
    const inputs = {};
    for (const [arch, targets] of Object.entries(groups))
        if (targets.length) builds.push({arch, name: 'fixtures', targets});
    // Start wider graphs while all slots are available. Only actual selections
    // influence the order, and each graph still has a single Ninja writer.
    builds.sort((a,b) => b.targets.length - a.targets.length);
    const queued = performance.now();
    await join([...builds.map(({arch, name, targets}) => prepare(async () => {
        const key = name === 'fixtures' ? arch : arch + '-' + name;
        const begin = performance.now();
        const result = await buildUnitTargets(arch, name, targets, report('prepare-' + key));
        preparationBreakdown[key] = { wait: Math.round(begin - queued), build: ms(begin) };
        assert.equal(result.exit, 0, 'Fixture preparation failed: ' + key);
        if (name === 'fixtures') for (const target of targets) {
            const receipt = fixtureReceipt(arch, target, result);
            if (receipt) inputs[arch + '/' + target] = receipt;
        }
    })),
        prepare(() => run(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'),
            ['--verify'], {supervise: true, timeout: 10000})),
        ...extra.map(task => prepare(task)),
        prepare(async () => {
            await new Promise(resolve => setImmediate(resolve));
            checkGuestMedia();
        })
    ]);
    console.error('Verified private desktop, console, dedicated, implicit, negative and supervised child',
        process.env.NTVDM_SUITE_DESKTOP);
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
    const earlyOnly = !active.includes('L4') && !active.includes('L5');
    let runner;
    if (earlyOnly) {
        // Early desktops and the shell need only the selected fixture graph.
        await prepareBuildEnvironments(Object.keys(groups).filter(arch => groups[arch].length), Math.min(2, gateLimit));
        runner = { args: [], env: {} };
    } else runner = await buildRunnerOptions();
    prepared('toolchains');
    const extra = [], graphs = [];
    const builds = new Map();
    for (const layer of layers) layer.prepare?.(wants, (arch, name, ...targets) => {
        const key = arch + '/' + name;
        if (!builds.has(key)) builds.set(key, new Set());
        for (const target of targets) builds.get(key).add(target);
    });
    for (const [key, targets] of builds) {
        const [arch, name] = key.split('/');
        graphs.push({arch, name, targets: [...targets]});
    }
    if (active.includes('L5')) extra.push(async () => {
        const begin = performance.now();
        await batch('tools/build/bootstrap.cmd', [], { env: await buildEnvironment('x64') });
        assert(fs.existsSync(path.join(build, '.ninja/build-tools/prepare-test-inputs.cmd')), 'Guest input copier missing');
        runner.env.NTVDM_TEST_INPUTS_READY = '1';
        preparationBreakdown.bootstrap = ms(begin);
    });
    const inputs = await prepareFixtures(graphs, extra);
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
const observer = fs.realpathSync(options.Observer);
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

async function join(tasks) {
    const jobs = await Promise.allSettled(tasks);
    const errors = jobs.filter(job => job.status === 'rejected').map(job => job.reason);
    if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));
}

function recordIsolatedInputs(runtime, evidence, published) {
    const rows = verifiedPackageManifest(runtime);
    assert.deepEqual(rows, published, 'Parallel stage differs from the published package');
    assert.notEqual(fs.realpathSync(runtime), sourceRuntime, 'Private lane reused writable release directory');
    writeJson(report(evidence), rows);
    return rows;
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
    function control(run) {
        return withPhysicalRuntimeStage(sourceRuntime, observer, async (runtime, binary, retire) => {
            const inputs = recordIsolatedInputs(runtime, 'control-lane-manifest.json', productManifest.published);
            await run(runtime, binary, retire);
            assert.deepEqual(verifiedPackageManifest(runtime), inputs, 'Parallel control stage changed');
        }, { serialRetirement: true, retireOwnedUsers: true });
    }

    const owners = new Map(Object.entries(testTiers(manifest)).flatMap(([tier, names]) =>
        names.map(name => [name, tier])));
    const jobs = [];
    function observe(job, phase) {
        if (phase === 'ready') job.ready = ms(start);
        if (phase === 'start') job.start = ms(start);
        if (phase === 'ready' || phase === 'start') return;
        const end = ms(start);
        leases.push({
            Tier: job.tier, Gate: job.parent ?? job.id, Task: job.id, Slots: job.slots,
            Resource: job.resource, LifetimeResource: job.lifetimeResource, ReadyMs: job.ready, StartMs: job.start, ReleasedMs: end
        });
        if (phase === 'resize') job.ready = job.start = end;
    }
    function prepareTask(tier, id, run, dependsOn = [], dispose) {
        jobs.push({tier, id, run, dependsOn, dispose});
        return id;
    }
    function setupGate(name, perform, options = {}) {
        if (!schedule.start(name)) return;
        const { dependsOn = [], group, width = 1 } = options;
        // DOS, WOW and Win9x capture only their worker's process tree.
        const required = requirementsByGate[name];
        const exclusive = required.includes('midi-output') ||
            (required.includes('wave-output') && !['L2', 'L5'].includes(owners.get(name)));
        const lifetimeResource = exclusive && options.resource ? 'playback' : undefined;
        const resource = options.resource ?? (exclusive ? 'playback' : undefined);
        const tier = owners.get(name);
        jobs.push({ id: name, tier, dependsOn, group, slots: group ? 0 : width, resource, lifetimeResource, run(token) {
            if (!group) return executeGate(name, () => perform(token), width);
            const lease = (run, id = name, slots = 1, lock = resource, priority = 0) => {
                const context = desktop.getStore();
                return token({id, slots, priority, resource: lock, run: (_, releaseSlot) => desktop.run(context, run, releaseSlot)});
            };
            return executeGate(name, () => perform(lease), 0, lease);
        }});
    }

    async function executeGate(name, perform, slots, lease = run => run()) {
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
            timings.push({ Gate: name, Slots: slots, StartMs: Math.round(begin - start), ElapsedMs: Math.round(cleanup - begin), CleanupMs: ms(cleanup),
                Passed: status === 'passed', Status: status,
                PreflightMs: preflightMs, EnvironmentRequirements: requirements, Failure: failure, EnvironmentFailure: environmentFailure });
            writeJson(report('completed-gates.json'), timings);
        }
        console.log('PASS ' + name);
    }


    if (schedule.start('unit-tests')) {
        const { unitGate } = await import('../../test/support/unit/verify-audited-unit-checkpoint.mjs');
        const units = unitGate(report('unit-tests'), gateLimit,
            line => {
                if (process.env.NTVDM_TRACE_ENTRY) console.log(line);
                fs.appendFileSync(report('unit-tests.txt'), line + '\n');
            });
        jobs.push({ ...units, run: submit => executeGate(units.id, () => units.run(submit), 0) });
    }
    const context = { control, setupGate, prepareTask, join, node, integration, sourceArgs, report, wants,
        observer, insideBuild, options, sourceRuntime, WindowObserver,
        build, systemFile, start, ms, desktop, release, bootDisk, observerArgs, log };
    for (const layer of layers) await layer.register(context);
    assert.deepEqual(new Set(jobs.map(job => job.id).filter(id => planned.has(id))),
        new Set([...planned].filter(id => !retained.has(id))), 'Incomplete task registration');
    if (requirementsByGate['unit-tests'].length && jobs.some(({id}) => id === 'unit-tests'))
        await preflight(requirementsByGate['unit-tests'], 'unit-tests.environment.txt');
    if (jobs.some(({id}) => requirementsByGate[id]?.includes('private-desktop')))
        await preflight(['private-desktop'], 'private-desktop.environment.txt');
    // A transient product belongs to its producer and direct readers only.
    // Failed producers or readers leave the tree with the failure evidence.
    for (const {tier, id, dispose} of jobs.filter(job => job.dispose)) {
        const readers = jobs.filter(job => job.dependsOn?.includes(id)).map(job => job.id);
        assert(readers.length, 'Unused temporary producer: ' + id);
        prepareTask(tier, 'release-' + id, dispose, readers);
    }
    const tiersByJob = new Map(jobs.map(job => [job.id, job.tier]));
    for (const job of jobs) for (const producer of job.dependsOn ?? [])
        assert.equal(tiersByJob.get(producer), job.tier, 'Missing or foreign producer for ' + job.id);
    writeJson(report('dependencies.json'), jobs.map(({id, tier, dependsOn, resource, slots, group}) =>
        ({id, tier, dependsOn, resource, slots, group})));
    queueReadyMs = Date.now();
    await runGatePlan(jobs, gateLimit, observe);
    assert.deepEqual(verifyPackage(sourceRuntime), productManifest, 'Published runtime changed');
    schedule.verify(timings);
    console.log('PASS ' + (requested.length ? 'targeted gates only (not complete ' + Suite + ')' :
        skipUnits ? 'Full integration gates, units omitted' : Suite + ' selected gates') +
        '; identical ' + productManifest.manifest.length + '-file package');
} finally {
    try {
        if (launches.length) await finishStageBatch(stageBatch, prepare, async root => {
            const result = await execFile(observer, ['--package-users', root], {timeout: 10000});
            assert.equal(result.stdout.trim(), '', 'Active runtime users in ' + root);
        });
    } finally {
        if (process.env.NTVDM_TRACE_ENTRY) {
            console.log('preparation-ms', JSON.stringify(preparationBreakdown));
            for (const row of leases)
                console.log('lease-ms', row.Gate, row.Task, row.Slots, row.StartMs - row.ReadyMs, row.ReleasedMs - row.StartMs);
            for (const row of launches)
                console.log('script-ms', row.Script, row.PrepareMs, row.ElapsedMs);
        }
        writeJson(report('timings.json'), { ...contract, Previous: previous, QueueReadyMs: queueReadyMs, ElapsedMs: ms(start),
            PreparationMs: preparationMs, PreparationBreakdownMs: preparationBreakdown,
            Tiers: tierTimes(manifest, timings, leases), Leases: leases, Launches: launches, Gates: timings });
    }
}
