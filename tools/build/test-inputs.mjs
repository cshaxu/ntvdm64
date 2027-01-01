import { qualifyDesktop } from '../../test/support/integration-desktop.mjs';
import { productionPaths, productionOwners } from '../../test/support/unit/unit-component-coverage.mjs';
import { beginPublication, fingerprint, publishUnits } from '../../test/support/proof.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildUnitTargets, unitCpuProfile, unitProductRoot } from '../../test/support/build-targets.mjs';
import { buildEnvironment, buildFixture, buildRunnerOptions, repo, runOwned } from '../../test/support/fixture-process.mjs';
import { withScratchDirectory } from '../../test/support/output-path.mjs';
import { includesOwner } from '../../test/support/unit/layers.mjs';
import { workerCpuPlan } from '../../test/support/unit/unit-targets.mjs';
import { gateSlots } from '../../test/support/gate-budget.mjs';
import { dispatch, fixturePlan, gatePlan } from '../audit/gate-plan.mjs';

const started = performance.now();
const selection = process.argv[2] || 'large';
const tiers = /^L[0-5](,L[0-5])*$/.test(selection) ? selection : undefined;
const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'test/environment-requirements.json')));
const {planned, tiers: groupsByTier} = gatePlan(manifest, 'Full', tiers, !!tiers && !tiers.includes('L0'), tiers ? 'large' : selection);
const schedule = dispatch(planned, new Map());
const {wants} = schedule;
const limit = gateSlots();
process.env.CMAKE_BUILD_PARALLEL_LEVEL = String(limit);
const units = wants('unit-tests') && beginPublication();
const video = path.join(repo, 'src/mvdm-templates/new/cvidc');
const templates = () => units && includesOwner('mvdm-host') &&
    fingerprint([video]);
const original = templates();
const runner = await buildRunnerOptions(Math.min(2, limit));
await withScratchDirectory('test-inputs', async out => {
    async function run(id, script, args = [], options = {}) {
        const capture = {};
        const env = {...process.env, ...runner.env, NTVDM_BUILD_TEST_INPUTS:'1', NTVDM_UNIT_REPORT:'stdout', ...options};
        const r = await runOwned(process.execPath, [...runner.args, 'test/' + script + '.mjs', ...args,
            '--output-root', path.join(out, id)], {capture, env, timeout:600000});
        assert.equal(r.exit, 0, id + '\n' + capture.stdout + capture.stderr);
        if (units) for (const [, entry] of capture.stdout.matchAll(/^unit-key (.+)$/gm)) {
            const [domain, key] = JSON.parse(entry);
            units.keys[domain] = key;
        }
        return capture.stdout.trimEnd().split('\n').at(-1);
    }
    async function graph(arch, kind, targets) {
        if (!targets.length) return;
        const r = await buildUnitTargets(arch, kind, targets, path.join(out, arch + '-' + kind));
        assert.equal(r.exit, 0, 'Failed ' + arch + ' ' + kind);
    }
    let expectedReferences;
    if (wants('unit-tests')) {
        await run('ctest', 'support/unit/verify-unit-ctest', ['--jobs', String(Math.min(limit, 2))]);
        if ((process.env.NTVDM_LAYER_SCOPE || 'all') === 'all')
            for (const group of ['support','tools'])
                await run(group, 'support/unit/verify-test-support-units', ['--group',group],
                    {NTVDM_VIDEO_INPUT: original});
        const native = 'support/unit/verify-native-host';
        const cpu = unitCpuProfile();
        const {selectedCases} = JSON.parse(await run('native', native, ['--suite','audited-units']));
        expectedReferences = selectedCases.filter(row => row.platform);
        const images = selectedCases.some(row => row.workerImage && row.architecture === 'x86')
            ? fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8') : '';
        units.cpu = cpu;
        units.images = images;
        const {plan} = workerCpuPlan(selectedCases, images, cpu, includesOwner('mvdm-host'));
        if (Object.keys(plan).length) await run('replay', native, ['--suite','cpu-units'], {
            NTVDM_CPU_PLAN: JSON.stringify(plan), NTVDM_UNIT_CPU_PROFILE: cpu === 'spc486' ? 'spc386' : 'spc486'
        });
    }
    const groups = schedule.only('unit-tests') ? {x64:[]} : fixturePlan(schedule, manifest);
    groups.x64.push('suite-desktop');
    for (const [arch,targets] of Object.entries(groups)) await graph(arch,'fixtures',targets);
    await qualifyDesktop(limit);
    if (units) {
        units.owners = [...productionOwners(await productionPaths(repo))];
        assert(units.owners.length, 'No production sources discovered');
        if (includesOwner('addon')) {
            units.addons = ['drivers', 'vdmboot', 'tools'].flatMap(group => {
                const data = JSON.parse(fs.readFileSync(path.join(repo, 'assets/release/addon.' + group, 'manifest.json')));
                return (data.drivers ?? data.utilities).filter(row => row.architecture !== 'profile').map(row => row.file);
            });
            assert(units.addons.length, 'Empty addon manifest');
        }
        const capture = {}, start = performance.now();
        const result = await runOwned(path.join(repo,'build/.ninja/fixtures-x64/suite-desktop.exe'),
            [process.execPath, 'test/support/unit/verify-native-contracts.mjs', out], {capture, timeout:120000});
        assert.equal(result.exit, 0, 'Native reference failed: ' + capture.stdout + capture.stderr);
        if (includesOwner('lib-win32')) {
            assert.match(capture.stdout, /^PASS library-matrix\r?$/m);
            units.matrix = true;
        }
        const {references} = JSON.parse(capture.stdout.split('\n').find(line => line.startsWith('{"references":')));
        const identities = rows => rows.map(({profile, case: name, architecture}) =>
            JSON.stringify([profile, name, architecture])).sort();
        assert.deepEqual(identities(references), identities(expectedReferences), 'Incomplete native platform coverage');
        console.log(JSON.stringify({nativeReferenceMs: Math.round(performance.now() - start), references}));
    }
    if (wants('unit-tests') && includesOwner('addon')) {
        await run('addon', 'addon/verify-units');
        const capture = {};
        const result = await runOwned(path.join(repo,'build/.ninja/fixtures-x64/suite-desktop.exe'),
            [process.execPath,'test/addon/verify-units.mjs','--mode','qualify','--image-root',path.join(out,'driver-images')],
            {capture,timeout:120000});
        assert.equal(result.exit,0,'Driver qualification failed: ' + capture.stdout + capture.stderr);
    } else {
        const targets = [];
        if (wants('basic-tools')) targets.push('basic-tools');
        if (wants('patch-relocation-95')) targets.push('win9x-test-inputs');
        if (targets.length) await fixtures('addon', targets);
    }
    if (wants('basic-tools')) await fixtures('build-tools', ['ntvdm-stage']);
    async function fixtures(directory, targets) {
        const env = await buildEnvironment('x64'), capture = {};
        const r = await runOwned(path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe'),
            ['-DFIXTURE_BUILD=' + path.join(repo,'build/.ninja',directory), '-DFIXTURE_TARGET=' + targets.join(';'),
             ...(directory === 'addon' ? ['-DADDON_GRAPH=ON'] : []),
             '-P','tools/build/BuildFixtureGraph.cmake'], {env,capture,timeout:180000});
        assert.equal(r.exit,0,directory + ' fixture build failed: ' + capture.stdout + capture.stderr);
    }
    const jobs = new Map();
    for (const [tier,names] of Object.entries(groupsByTier)) {
        if (tier === 'L0' || !wants(...names)) continue;
        const layer = await import('../../test/integration/' + manifest.entries[tier] + '.mjs');
        layer.prepare?.(wants, (arch,kind,...targets) => {
            const key = arch + '/' + kind;
            if (!jobs.has(key)) jobs.set(key, new Set());
            for (const target of targets) jobs.get(key).add(target);
        });
    }
    for (const [key,targets] of jobs) {
        const [arch,kind] = key.split('/');
        await graph(arch,kind,[...targets]);
    }
    if (wants('patch-relocation-95')) (await import('../../test/addon/win9x-drv/verify-baseline.mjs')).requireBaseline(true);
    if (wants('win16-controls')) {
        const provider = path.join(repo,'build/.ninja/msvc-x86-release/wow32');
        const result = await buildFixture(['x86','win16-ole-peer',provider], {stdout:path.join(out,'ole.log')});
        assert.equal(result.exit,0,'WOW32 OLE peer build failed');
    }
});
if (units) {
    assert.equal(templates(), original, 'Video templates changed during CPU builds');
    publishUnits(units);
}
console.log(JSON.stringify({selection, testInputBuildMs: Math.round(performance.now()-started)}));
