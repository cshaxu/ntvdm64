import { AsyncLocalStorage } from 'node:async_hooks';
import { claim, identity } from '../../test/support/output-path.mjs';
import { lendPackage } from '../../test/integration/observation/stage-package.mjs';
import { join, limitGates, runGatePlan } from '../../test/support/gate-budget.mjs';
import { prepareTestMedia, releaseTestMedia } from '../../test/support/test-media.mjs';
import { verifyGuestMedia } from '../../test/integration/observation/verify-guest-media.mjs';
import { verifyOrdinals } from '../../test/integration/observation/verify-ntvdm-export-ordinals.mjs';
import { verifyHostManifest } from '../../test/support/pe-image.mjs';
import { gatePlan, testTiers, tierTimes, dispatch, fixturePlan } from './gate-plan.mjs';
import { passedGates } from './retry-gates.mjs';
import assert from 'node:assert/strict';
import { execFile, execFileSync } from '../../test/support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { prepareSuiteDesktop, buildRunnerOptions, fixtureReceipt, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../test/support/fixture-process.mjs';
import { headlessRun } from '../build/headless-run.mjs';
import { packageBinaryRoot, verifiedPackageManifest } from '../../test/integration/observation/runtime-package.mjs';
const scope = process.env.NTVDM_LAYER_SCOPE || 'all';
const gateLimit = await prepareSuiteDesktop();
const options = fixtureOptions(['RuntimeRoot', 'BuildCache', 'Observer', 'LogRoot'], [
    'Suite', 'PrepareDelivery', 'Level', 'OnlyGates',
    'XpGuestMedia', 'TerminalObserver',
    'NativeHook64', 'NativeWorker', 'NativeFrontend', 'NativeMonitor', 'NativeLauncher', 'NativeService',
    'MonitorRpc', 'Node', 'WowBaselineRoots', 'InputPolicy', 'FullDeadlines', 'WindowOwnedConsole', 'SkipUnitTests', 'PreviousReport'
]);
const { Suite = 'Full', Level = 'large', InputPolicy = 'Observed', Node = process.execPath,
    TerminalObserver, NativeHook64 } = options;
const WindowObserver = path.join(repo, 'assets/test/host/worker-window-snapshot.exe');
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
let sourceRuntime = fs.realpathSync(options.RuntimeRoot);
const cache = fs.realpathSync(options.BuildCache);
const log = freshEvidence('LogRoot', ['--log-root', options.LogRoot]);
const report = name => path.join(log, name);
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
const standalone = path.dirname(log) === path.join(process.env.NTVDM_TEMP, 'current', 'standalone-tests');
const capabilities = new Map([['private-desktop', 1], ['input-desktop', 2], ['clipboard', 4], ['wave-output', 8], ['midi-output', 16]]);
const contract = { Suite, Level, InputPolicy, WindowOwnedConsole: windowOwned === '1',
    RequestedGates: requested,
    FromLayer: scope, UnitsOmitted: skipUnits,
    PackageSha256: hashFile(path.join(sourceRuntime, 'product-system32-manifest.json')) };
const prior = options.PreviousReport;
const previous = prior && { Attempt: path.basename(path.dirname(path.dirname(prior))), Sha256: hashFile(prior) };
const retained = prior ? passedGates(JSON.parse(text(prior)), contract, previous.Attempt) : new Map();
const timings = [...retained.values()];
let units;
let queueReadyMs;
const schedule = dispatch(planned, retained);
const { wants } = schedule;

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
async function run(file, args, { env, onOutput, timeout = 300000, windowsVerbatimArguments = false, supervise = false } = {}) {
    const command = supervise ? headlessRun(file, args, timeout) : { executable: file, args };
    const capture = {};
    try {
        const result = await runOwned(command.executable, command.args, {
            env, capture, onOutput, timeout: supervise ? timeout + 10000 : timeout, windowsVerbatimArguments
        });
        if (process.env.NTVDM_TRACE_ENTRY && supervise)
            for (const row of capture.stdout.split(/\r?\n/))
                if (/^[\w. -]+ ms \d+$/.test(row) || row.startsWith('WOW recovery {') || row.startsWith('surface pid ')) console.log(row);
        if (supervise && result.exit === 124) throw Error('Command deadline: ' + path.basename(file));
        if (result.exit !== 0) throw Error('Command failed: ' + path.basename(file) + ' exit ' + result.exit);
        return capture.stdout;
    } catch (error) {
        const output = report('failure-' + (++commandIndex) + '-' + path.basename(file) + '.txt');
        const detail = [capture.stderr, capture.stdout].join('\n');
        fs.writeFileSync(output, detail, {flag: 'wx'});
        const reason = detail.match(/^(?:\w*Error\b|FAIL\b)[^\r\n]*/m);
        throw Error(error.message + ' (see ' + output + ')' + (reason ? '\n' + reason[0].slice(0, 512) : ''), {cause: error});
    }
}

// Share prerequisites only inside one verification run. Keep the actual desktop, process
// environment and observer job private to each invocation.
const desktop = new AsyncLocalStorage();

const launches = [];
const coldTiers = new Set();
let batch;
async function node(relative, args, options = {}) {
    const prepare = performance.now();
    const command = [path.join(repo, relative), ...args];
    const prepared = runner && !options.env;
    const env = prepared ? { ...process.env, ...runner.env,
        NTVDM_TEST_FIXTURES: relative.startsWith('test/integration/') ? runner.fixtures : undefined } :
        { ...(options.env ?? process.env) };
    if (desktop.getStore()) env.NTVDM_TEST_DESKTOP = desktop.getStore();
    if (relative.startsWith('test/integration/')) env.NTVDM_TEST_BATCH_ROOT = sourceRuntime;
    const row = { Script: relative, StartMs: ms(start), PrepareMs: ms(prepare) };
    launches.push(row);
    try {
        const argv = prepared ? [...runner.args, ...command] : command;
        const file = options.ownDesktop ? path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe') : nodeExe;
        return await run(file, options.ownDesktop ? [nodeExe, ...argv] : argv, { ...options, env, supervise: true });
    } finally {
        row.ElapsedMs = ms(start) - row.StartMs;
    }
}

let sharedDesktop;
async function preflight(requirements) {
    const mask = requirements.reduce((mask, key) => {
        assert(capabilities.has(key), 'Unknown test environment requirement: ' + key);
        return mask | capabilities.get(key);
    }, 0);
    const result = await runOwned(observer, ['--environment-check', String(mask), '-'], {timeout: 15000});
    if (result.exit === 42) throw Error('ENVIRONMENT_BLOCKED [' + requirements.join(',') + ']: ' + result.stdout);
    assert.equal(result.exit, 0, 'Environment observer failed: ' + result.stderr + result.stdout);
    return result.stdout;
}

const tiers = testTiers(manifest);
const active = Object.keys(tiers).filter(tier => wants(...tiers[tier]));
const layers = await Promise.all(active.filter(tier => tier !== 'L0').map(tier =>
    import('../../test/integration/' + manifest.entries[tier] + '.mjs')));
const products = standalone ? new Map() : undefined;
const unitInputs = new Map();
const media = layers.flatMap(layer => layer.media?.(wants) ?? []);
if (wants('unit-tests')) {
    const { unitMedia } = await import('../../test/support/unit/verify-audited-unit-checkpoint.mjs');
    media.push(...unitMedia(products, unitInputs));
}
const ownedMedia = new Map();
const groups = fixturePlan(schedule, manifest);
const prepare = limitGates(task => task(), gateLimit);
async function prepareFixtures() {
    const inputs = {};
    for (const [arch, targets] of Object.entries(groups)) for (const target of targets) {
        const receipt = fixtureReceipt(arch, target, {exit: 0});
        if (receipt) inputs[arch + '/' + target] = receipt;
    }
    await join([
        prepare(() => run(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'),
            ['--verify'], {supervise: true, timeout: 10000})),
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
    if (standalone) {
        assert.equal(cache, release);
        assert.equal(sourceRuntime.toLowerCase(), path.join(process.env.NTVDM_TEMP, 'winnt').toLowerCase());
        assert.equal(fs.realpathSync(NativeHook64), path.join(release, 'nthook64.dll'));
    } else assert.equal(insideBuild(cache), path.join(path.dirname(log), 'cache'), 'Require the delivery cache beside its log');
    prepared('plan');
    const runner = await buildRunnerOptions();
    prepared('toolchains');
    const inputs = await prepareFixtures();
    runner.fixtures = JSON.stringify({...inputs, readOnly: true});
    const observers = [options.Observer];
    if (groups.x64.includes('observation-tools')) observers.push(TerminalObserver);
    if (wants('dos-vdmboot', 'win16-desktop')) observers.push(WindowObserver);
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
        const input = standalone ? fs.realpathSync(options[key]) : insideBuild(options[key]);
        if (standalone) assert.equal(input, path.join(release, name));
        native.set(name, input);
    }
    precedingNative = options[key];
}

function verifyPackage(root, admitted) {
    const binary = packageBinaryRoot(root);
    const published = verifiedPackageManifest(root, (name, bytes, declaredMachine) => {
        if (name === 'ntvdm.exe') verifyHostManifest(bytes, name);
        if (name === 'ntvdm.exe' || name === 'wow32.dll') {
            const begin = performance.now();
            const key = name.split('.')[0];
            const retired = key === 'ntvdm' ?
                '15,17,18,155,156,157,158,159,160,161,162,165,167,169,171,172,173,175,177,178,179,181,182,183,184,186,189,190,191,192,194,195,196,199,200,275,311,312,313,314,315,316,317,318,319,320,321,322,323' :
                '1,4,5,6,7,8,9,10,11,12,13,14,15,16,17,20,21,22,23,24';
            const contract = path.join(repo, 'src', name.replace('.', '-'), 'export_ordinals.csv');
            verifyOrdinals(path.join(binary, name), bytes, contract, retired);
            preparationBreakdown[key + '-export-ordinals'] = ms(begin);
        }
        const machine = name === 'nthook64.dll' || native.has(name) ? 0x8664 : 0x14c;
        assert.equal(declaredMachine, machine, 'Wrong manifest machine: ' + name);
        assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), machine, 'Wrong runtime machine: ' + name);
    });
    const rows = new Map(published.map(row => [row.name.toLowerCase(), row]));
    const names = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL'];
    function matchCache(name, input = path.join(cache, name)) {
        const row = rows.get(name.toLowerCase());
        assert(row, 'Package manifest lacks build input: ' + name);
        assert.equal(hashFile(input), row.sha256.toUpperCase(), 'Build cache/manifest input mismatch: ' + name);
        // Only admission can lend these two independent, already compared
        // identities. Retirement checks the deployed bytes against this admission.
        if (admitted) for (const file of [input, path.join(binary,name)])
            admitted.set(fs.realpathSync.native(file), {digest:row.sha256.toLowerCase()});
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

// Artifact checks use the immutable delivery once, before guest launches.
function checkGuestMedia() {
    const begin = performance.now();
    const receipts = xp === '1' ? ['h001-h008-package22.csv', 'h032-guest.csv'].map(name =>
        path.join(repo, 'docs/etc/evidence/t485-s1', name)) : [];
    verifyGuestMedia(sourceRuntime, receipts, products, unitInputs);
    preparationBreakdown['guest-media'] = ms(begin);
}
prepared('inputs');
let preparationMs = ms(start);
try {
    prepareTestMedia(media, log, sourceRuntime, ownedMedia, products);
    const productManifest = verifyPackage(sourceRuntime, products);
    preparationMs = ms(start);
    if (standalone) {
        const lease = claim(sourceRuntime, 'product');
        assert(lease && !lease.previous, 'Unexpected product lease');
        batch = {root:sourceRuntime, lease, id:identity(sourceRuntime)};
    } else batch = lendPackage(sourceRuntime);
    sourceRuntime = batch.root;
    if (!standalone) {
        const paths = JSON.parse(process.env.NTVDM_TEST_MEDIA);
        paths.WINNT = sourceRuntime;
        process.env.NTVDM_TEST_MEDIA = JSON.stringify(paths);
    }
    const sourceArgs = ['--package-root', sourceRuntime, ...observerArgs];
    console.log('Batch package', sourceRuntime, 'one candidate, no runtime copies');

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
            const lease = (run, id = name, slots = 1, lock = resource) => {
                const context = desktop.getStore();
                return token({id, slots, resource: lock, run: (_, releaseSlot) => desktop.run(context, run, releaseSlot)});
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
            let receipt = sharedDesktop;
            if (!desktopOnly && name !== 'unit-tests') await lease(async () => {
                const since = performance.now();
                try { receipt = await preflight(requirements); }
                finally { preflightMs = ms(since); }
            }, 'preflight');
            entered = true;
            await desktop.run(shared ? receipt : undefined, perform);
            status = 'passed';
        } catch (error) {
            failure = error.message;
            if (failure.startsWith('ENVIRONMENT_BLOCKED')) status = 'environment-blocked';
            if (entered) {
                try { await lease(() => preflight(requirements)); } catch (environmentError) {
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
            if (!standalone) writeJson(report('completed-gates.json'), timings);
        }
        console.log('PASS ' + name);
    }


    if (schedule.start('unit-tests')) {
        const { unitGate } = await import('../../test/support/unit/verify-audited-unit-checkpoint.mjs');
        units = unitGate(report('unit-tests'), gateLimit, unitInputs);
        jobs.push({ ...units, run: submit => executeGate(units.id, () => units.run(submit), 0) });
    }
    const context = { markCold: tier => coldTiers.add(tier), setupGate, prepareTask, join, node, nodeExe, integration, sourceArgs, report, wants,
        observer, insideBuild, options, sourceRuntime, products, productManifest, WindowObserver,
        build, systemFile, start, ms, withDesktop: action => desktop.run(sharedDesktop, action), release, bootDisk, observerArgs, log };
    for (const layer of layers) await layer.register(context);
    assert.deepEqual(new Set(jobs.map(job => job.id).filter(id => planned.has(id))),
        new Set([...planned].filter(id => !retained.has(id))), 'Incomplete task registration');
    if (requirementsByGate['unit-tests'].length && jobs.some(({id}) => id === 'unit-tests'))
        await preflight(requirementsByGate['unit-tests']);
    if (jobs.some(({id}) => requirementsByGate[id]?.includes('private-desktop')))
        sharedDesktop = await preflight(['private-desktop']);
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
    queueReadyMs = Date.now();
    await runGatePlan(jobs, gateLimit, observe);
    assert.deepEqual(verifiedPackageManifest(sourceRuntime), productManifest.published, 'Published runtime changed');
    schedule.verify(timings);
    console.log('PASS ' + (requested.length ? 'targeted gates only (not complete ' + Suite + ')' :
        skipUnits ? 'Full integration gates, units omitted' : Suite + ' selected gates') +
        '; identical ' + productManifest.manifest.length + '-file package');
} finally {
    try {
        if (batch) {
            const result = await execFile(observer, ['--package-users', batch.root], {timeout: 10000});
            assert.equal(result.stdout.trim(), '', 'Active runtime users in ' + batch.root);
            if (batch.lease) {
                assert.equal(identity(batch.root), batch.id);
                batch.lease.release();
            } else batch.restore();
        }
        releaseTestMedia(ownedMedia);
    } finally {
        if (process.env.NTVDM_TRACE_ENTRY) {
            console.log('preparation-ms', JSON.stringify(preparationBreakdown));
            for (const row of leases)
                console.log('lease-ms', row.Gate, row.Task, row.Slots, row.StartMs - row.ReadyMs, row.ReleasedMs - row.StartMs);
            for (const row of launches)
                console.log('script-ms', row.Script, row.PrepareMs, row.ElapsedMs);
        }
        const summary = { ...contract, Units: units?.summary, Previous: previous, QueueReadyMs: queueReadyMs, ElapsedMs: ms(start),
            PreparationMs: preparationMs, PreparationBreakdownMs: preparationBreakdown,
            Tiers: tierTimes(manifest, timings, leases), Leases: leases, Launches: launches, Gates: timings };
        for (const tier of coldTiers) if (summary.Tiers[tier]) summary.Tiers[tier].Cold = true;
        if (!standalone || timings.some(row => !row.Passed)) writeJson(report('timings.json'), summary);
        if (standalone) {
            const {Units, QueueReadyMs, ElapsedMs, Tiers} = summary;
            const Leases = leases.map(({Tier, StartMs, ReleasedMs}) => ({Tier, StartMs, ReleasedMs}));
            const Gates = timings.map(({Gate, Passed, ElapsedMs}) => ({Gate, Passed, ElapsedMs}));
            console.log('tier-summary', JSON.stringify({Units, QueueReadyMs, ElapsedMs, Tiers, Leases, Gates}));
        }
    }
}
