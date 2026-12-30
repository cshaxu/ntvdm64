import { isRuntimeSlot } from '../integration/observation/runtime-package.mjs';
import { workRoot } from './output-path.mjs';
import { proofKey, loadProof, saveProof } from './unit/proof.mjs';
import { limitGates, runGatePlan } from './gate-budget.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import { gatePlan, dispatch, tierTimes } from '../../tools/audit/gate-plan.mjs';
import { passedGates } from '../../tools/audit/retry-gates.mjs';
import { checkReplay, fixtureSelected, hostFixture, planCases, runCaseLanes, unitIdentities } from './unit/case-plan.mjs';
import { unitPriority } from './unit/layers.mjs';
import path from 'node:path';
import { repo, withScratchDirectory } from './fixture-process.mjs';
import { ctestPlan, prepareCTestDirectories, reconcileCTest, reuseSourceProof, shareSourceChecks,
    sourceProofInputs } from './unit/ctest-plan.mjs';
import { readCTest, verifyCTestCommand } from './unit/ctest-registration.mjs';

import { verifyWindowedText } from '../integration/ntvdm64-386/windowed-editor-frame.mjs';
import {compareStartup, verifyStartup} from '../integration/audio-output/startup-levels.mjs';

test('integration scripts launch helpers only through isolated test support', () => {
    const root = path.resolve(import.meta.dirname, '../integration');
    const scripts = fs.readdirSync(root, { recursive: true });
    const dispatcher = '../../tools/audit/Invoke-ProductVerification.mjs';
    for (const file of [...scripts, dispatcher, '../support/fixture-process.mjs']) {
        if (!/\.[cm]?js$/i.test(file)) continue;
        const source = fs.readFileSync(path.join(root, file), 'utf8');
        const owner = file.split(path.sep)[0];
        for (const [, specifier] of source.matchAll(/(?:from\s+|import\s*\(?\s*)['"](\.[^'"]+)['"]/g)) {
            const target = path.relative(root, path.resolve(root, path.dirname(file), specifier)).split(path.sep)[0];
            if (['dos', 'win16', 'early-windows', 'l4', 'vdmboot'].includes(target))
                assert.equal(owner, target, file + ' imports private ' + target + ' scenario');
        }
        if (['dos', 'win16', 'early-windows', 'l4'].includes(owner)) {
            assert.doesNotMatch(source, /\b(?:stdout|stderr)\s*:\s*(?!['"]pipe['"])|\.bmp\.gz|starts\.json/, file);
            if (file.replaceAll('\\','/') !== 'l4/image.mjs')
                assert.doesNotMatch(source, /\bwriteJson\s*\(|(?:copyFile|writeFile|mkdir)Sync\([^\n]*(?:\.json|\.stdout|\.stderr|\.log)['"]/, file);
        }
        if (owner === 'win16') assert.doesNotMatch(source, /--trace-json|\bcheckCarrier\b/, file + ' must leave NTVWM tracing to L1');
        assert.doesNotMatch(source, /['"`](?:node:)?child_process['"`]/, file + ' must use integration-process.mjs');
        assert.doesNotMatch(source, /windowsHide\s*:/, file + ' must use the shared startup policy');
        assert.doesNotMatch(source, /MVDM_OBSERVER_(?:PRIVATE_DESKTOP|OWN_JOB|STARTUP_SHOW)['"]?\s*(?::|=(?!=))/,
            file + ' must use the shared observer settings');
    }
});

test('physical runtime slots must be direct hexadecimal children of the configured root', () => {
    for (const name of ['0', 'a', 'F']) assert(isRuntimeSlot(path.join(workRoot, name)));
    for (const name of ['', '00', 'g', 'other/0', '../0']) assert(!isRuntimeSlot(path.join(workRoot, name)));
    assert(!isRuntimeSlot('0'));
});

test('all lanes share a bounded gate queue through cleanup and failure', async () => {
    for (const invalid of [0, 1.5, 9, NaN]) assert.throws(() => limitGates(null, invalid));
    for (const limit of [1, 4, 8]) {
        let active = 0, peak = 0;
        const run = limitGates(async id => {
            peak = Math.max(peak, ++active);
            try {
                if (id === 2) throw Error('second');
            } finally {
                await Promise.resolve();
                active--;
            }
        }, limit);
        await Promise.all(Array.from({length: 19}, (_, i) => i === 2 ? assert.rejects(run(i), /second/) : run(i)));
        assert.equal(peak, limit);
        assert.equal(active, 0);
    }
});

test('topological readiness preserves registration order within a tier', async () => {
    const order = [];
    const task = (id, ...dependsOn) => ({ id, tier: 'L4', dependsOn, run: () => order.push(id) });
    const phases = [];
    await runGatePlan([task('desktop1', 'install'), task('install'), task('short'), task('other')], 1,
        (job, phase) => phases.push(job.id + ':' + phase));
    assert.deepEqual(order, ['install', 'desktop1', 'short', 'other']);
    assert.deepEqual(phases.slice(0, 6), ['install:ready', 'short:ready', 'other:ready',
        'install:start', 'install:finish', 'desktop1:ready']);
    await assert.rejects(runGatePlan([task('unused'), task('cycle', 'loop'), task('loop', 'cycle')]), /cycle/);
    await assert.rejects(runGatePlan([task('unused'), task('child', 'absent')]), /Missing dependency/);
    await assert.rejects(runGatePlan([task('dup'), task('dup')]), /duplicate/);
    assert.equal(order.length, 4, 'An invalid plan must launch nothing');
    const signal = Promise.withResolvers();
    const built = {id: 'built', tier: 'L0', milestone: {from: 'producer', ready: signal.promise}};
    const producer = {id: 'producer', tier: 'L0', run() {}};
    await assert.rejects(runGatePlan([built, producer]), /Missing milestone/);
    await assert.rejects(runGatePlan([built, {...producer, dependsOn: ['built']}]), /cycle/);
});

test('ready children share the same four slots and inherit tier order', async () => {
    await assert.rejects(runGatePlan([], 5));
    const order = [];
    const jobs = ['L5', 'L4', 'L3', 'L2', 'L1', 'L0'].map(tier => ({
        id: tier, tier, group: true, async run(submit) {
            await Promise.resolve();
            assert.equal(await submit({ id: 'same', run: () => tier }), tier);
        }
    }));
    await runGatePlan(jobs, 1, (job, phase) => {
        if (phase === 'start') order.push(job.parent);
    });
    assert.deepEqual(order, ['L0', 'L1', 'L2', 'L3', 'L4', 'L5']);
    const started = [];
    await runGatePlan([{id: 'catalog', tier: 'L0', group: true, async run(submit) {
        const owner = (id, priority) => submit({id, priority, run: () => started.push(id)});
        const fallback = owner('F', 6);
        const producer = owner('B', 1);
        const blocked = producer.then(() => owner('A-dependent', 0));
        await Promise.all([fallback, blocked, owner('A', 0)]);
    }}], 1);
    assert.deepEqual(started, ['A', 'B', 'A-dependent', 'F']);
    const paired = [];
    await runGatePlan(['first','second'].map(id => ({id, tier:'L3', group:true,
        run: submit => Promise.all([0,1].map(priority => submit({priority, run: () => paired.push(id+priority)})))
    })), 2);
    assert.deepEqual(paired, ['first0','second0','first1','second1']);
});

test('later tiers borrow only spare slots while earlier leases wait for width or cleanup', async () => {
    const order = [];
    const task = (id, tier, slots, resource) => ({ id, tier, slots, resource, async run() {
        order.push(id);
        if (id === 'owner') {
            await Promise.resolve();
            order.push('cleanup');
        }
    } });
    await runGatePlan([
        task('spare', 'L2', 1),
        task('owner', 'L1', 3, 'audio'),
        task('wide', 'L1', 2),
        task('next', 'L1', 1, 'audio'),
        task('later', 'L2', 1)
    ]);
    assert.deepEqual(order, ['owner', 'spare', 'cleanup', 'wide', 'next', 'later']);
});

test('failed work blocks only dependants and releases resources after cleanup', async () => {
    const order = [];
    const task = (id, options) => ({ id, tier: 'L1', ...options, async run() {
        order.push(id);
        if (id === 'owner') {
            await Promise.resolve();
            order.push('cleanup');
            throw Error('owner failed');
        }
    } });
    await assert.rejects(runGatePlan([
        task('owner', { resource: 'audio' }), task('next', { resource: 'audio' }),
        task('wide', { slots: 2 }), task('other'), task('child', { dependsOn: ['owner', 'other'] }),
        task('grandchild', { dependsOn: ['child'] })
    ], 2), /owner failed/);
    assert.deepEqual(order, ['owner', 'other', 'cleanup', 'next', 'wide']);
});

test('early resource handoff keeps the slot and cannot unlock a later owner', async () => {
    const order = [];
    const second = Promise.withResolvers(), finish = Promise.withResolvers();
    const shared = { tier: 'L5', resource: 'capture' };
    await runGatePlan([
        { ...shared, id: 'first', async run(release) {
            release();
            await second.promise;
            release();
            order.push('first done');
        } },
        { ...shared, id: 'second', async run() {
            second.resolve();
            order.push('second');
            await finish.promise;
            order.push('second done');
        } },
        { ...shared, id: 'third', run: () => order.push('third') },
        { tier: 'L5', id: 'short', run() {} },
        { tier: 'L5', id: 'other', run() { order.push('other'); finish.resolve(); } }
    ], 2);
    assert.deepEqual(order, ['second', 'first done', 'other', 'second done', 'third']);
});

test('capture handoff keeps playback until the original task exits', async () => {
    const order = [], ready = Promise.withResolvers();
    await runGatePlan([
        { id: 'owner', tier: 'L5', resource: 'capture', lifetimeResource: 'playback', async run(release) {
            release();
            await ready.promise;
            order.push('owner exits');
        } },
        { id: 'music', tier: 'L5', resource: 'playback', run() { order.push('music'); } },
        { id: 'next', tier: 'L5', resource: 'capture', run() { order.push('capture'); ready.resolve(); } }
    ], 3);
    assert.deepEqual(order, ['capture', 'owner exits', 'music']);
});

test('retired lanes admit ready work while cleanup keeps its final slot and resource', async () => {
    const started = Promise.withResolvers();
    const order = [];
    await runGatePlan([
        {id: 'owner', tier: 'L2', slots: 3, resource: 'stage', async run(_, release) {
            release();
            assert.deepEqual(order, []);
            release();
            await started.promise;
            assert.throws(release, /last slot/);
            order.push('cleanup');
        }},
        {id: 'blocked', tier: 'L2', resource: 'stage', run() { order.push('blocked'); }},
        {id: 'ready', tier: 'L2', slots: 3, run() { order.push('ready'); started.resolve(); }}
    ]);
    assert.deepEqual(order, ['ready', 'cleanup', 'blocked']);
});

test('multi-lane gates reserve their entire width until cleanup', async () => {
    const width = name => name === 'wide' ? 2 : 1;
    let active = 0, peak = 0;
    const run = limitGates(async name => {
        active += width(name);
        peak = Math.max(peak, active);
        await Promise.resolve();
        active -= width(name);
    }, 4, width);
    await Promise.all(['one', 'wide', 'one', 'wide', 'wide'].map(name => run(name)));
    assert.equal(peak, 4);
    await assert.rejects(limitGates(null, 1, width)('wide'));
});

test('CTest registration is read-only and materializes only selected file contracts', () =>
    withScratchDirectory('ctest-tree', root => {
        const cache = path.join(root, 'cache'), work = path.join(root, 'run');
        const dir = path.join(cache, 'test').replaceAll(path.sep, '/');
        const staged = path.join(work, 'test').replaceAll(path.sep, '/');
        const listing = 'CTestTestfile.cmake';
        fs.mkdirSync(dir, {recursive: true});
        fs.mkdirSync(path.join(cache, 'empty'));
        fs.writeFileSync(path.join(cache, 'empty', listing), '# No tests registered\n');
        fs.writeFileSync(path.join(cache, listing), 'subdirs("empty")\nsubdirs("test")');
        const fields = name => '\nset_tests_properties("' + name +
            '" PROPERTIES  TIMEOUT "30" LABELS "unit;compat" _BACKTRACE_TRIPLES "test/compat/CMakeLists.txt;1;add_test;")';
        const entry = 'add_test("test" "' + dir + '/test.exe" "-DTEST_WORK_DIR=' + dir + '" [[C:\\WORK]])' +
            fields('test').replace('LABELS', 'WORKING_DIRECTORY "' + dir + '/ignored" LABELS');
        const owned = 'add_test("file" "app" "<TEST_WORK_DIR:sample>" "<TEST_HOST_FILE>")' + fields('file');
        const pure = 'add_test("lib.storage/storage_position" "app")' + fields('lib.storage/storage_position')
            .replace('LABELS', 'SHARED_TEST_TARGET "position" WORKING_DIRECTORY "' + dir + '/position" LABELS');
        const registration = [entry, owned, pure].join('\n');
        fs.writeFileSync(path.join(dir, listing), registration);
        // A restored timestamp cannot conceal a content change. Adding a
        // new member also invalidates the previous success.
        const key = (flag = 'A') => proofKey('registration-selftest', [flag], [cache]);
        const original = key();
        assert.match(original, /^[a-f0-9]{64}$/);
        saveProof(original, {passed: true});
        assert.deepEqual(loadProof(key()), {passed: true});
        const slot = process.env.NTVDM_DELIVERY_TEST_ROOT;
        try {
            process.env.NTVDM_DELIVERY_TEST_ROOT = work;
            assert.deepEqual(loadProof(key()), {passed: true});
        } finally {
            if (slot === undefined) delete process.env.NTVDM_DELIVERY_TEST_ROOT;
            else process.env.NTVDM_DELIVERY_TEST_ROOT = slot;
        }
        assert.equal(loadProof(key('B')), undefined);
        const extra = path.join(cache, 'added.txt');
        fs.writeFileSync(extra, 'A');
        const added = key();
        assert.notEqual(added, original);
        const {mtime} = fs.statSync(extra);
        fs.writeFileSync(extra, 'B');
        fs.utimesSync(extra, mtime, mtime);
        assert.notEqual(key(), added);
        fs.unlinkSync(extra);
        assert.equal(proofKey('registration-selftest', ['A'], [extra]), undefined);
        const {tests} = readCTest(cache, work);
        prepareCTestDirectories(work, tests[2]);
        assert(!fs.existsSync(work));
        assert.deepEqual(tests[0].command, [dir + '/test.exe', '-DTEST_WORK_DIR=' + staged, 'C:\\WORK']);
        const folder = path.join(staged, 'sample'), file = path.join(dir, listing);
        assert.deepEqual(tests[1].command, ['app', folder, file]);
        prepareCTestDirectories(work, tests[1]);
        assert.deepEqual(fs.readdirSync(folder), []);
        assert(fs.statSync(file).isFile());
        assert(!fs.existsSync(path.join(work, 'empty')));
        assert(!fs.existsSync(path.join(staged, listing)));
        assert(!fs.existsSync(path.join(staged, 'ignored')));
        assert.throws(() => prepareCTestDirectories(cache, tests[1]), /Unexpected CTest workspace/);
        assert.equal(fs.readFileSync(path.join(dir, listing), 'utf8'), registration);
        assert.throws(() => verifyCTestCommand([process.execPath], cache, 'cmake.exe'), /Unexpected CTest path/);
        for (const [input, reason] of [
            ['subdirs("../escape")', /Invalid CTest subdirectory/],
            ['include("other")', /Unsupported CTest statement/],
            [owned.replace('<TEST_WORK_DIR:sample>', '<TEST_HOST_FILE>'), /Unexpected host witness/],
            [entry.replace('TIMEOUT "30"', 'TIMEOUT "0"'), /Invalid CTest TIMEOUT/],
            [entry.replace('DIR=' + dir, 'DIR=' + staged), /Unexpected CTest path/],
            [entry.split('\n')[0], /Incomplete CTest registration/]
        ]) {
            fs.writeFileSync(path.join(cache, listing), input);
            assert.throws(() => readCTest(cache, work), reason);
        }
    }));

test('startup gate accepts gain, rejects gaps, early cutoff, silence and a different contour', () => {
    const track = Array.from({length: 400}, (_, i) => i < 200 ? 0.4 : 0.03);
    const check = bins => verifyStartup(compareStartup(track, bins));
    check([0, ...track.map(v => v / 4), 0]);
    assert.throws(() => check(track.with(45, 0)), /dropouts/);
    assert.throws(() => check(track.slice(0, -15)), /duration/);
    assert.throws(() => check(track.toReversed()), /envelope/);
    assert.throws(() => check([0]), /No startup/);
});

const manifest = JSON.parse(fs.readFileSync(new URL('../environment-requirements.json', import.meta.url)));
const plan = (only, suite = 'Full', skip = false, level = 'large') =>
    gatePlan(manifest, suite, only, skip, level);
const pass = Gate => ({ Gate, Status: 'passed', Passed: true });

test('small, medium and large are nested and only large needs installed 9x data', () => {
    const select = (level, only) => plan(only, 'Full', false, level).planned;
    const medium = select('medium'), large = select('large');
    assert.deepEqual(select('small'), new Set(['unit-tests']));
    assert.deepEqual(large, new Set(Object.keys(manifest.gates)));
    assert.deepEqual(new Set(manifest.suites.win9x), new Set([
        'win95-vdmboot-windowed-editors', 'win98-vdmboot-windowed-editors',
        'winme-vdmboot-windowed-editors', 'patch-relocation-95'
    ]));
    assert.deepEqual(medium, new Set([...large].filter(name => !manifest.suites.win9x.includes(name))));
    const tiers = ['L1','L2','L3','L4','L5'].map(t => {
        const selected = plan(t, 'Full', true);
        assert.deepEqual(selected.requested, manifest.tiers[t] ?? manifest.suites.win9x);
        return selected.planned;
    });
    assert.deepEqual(plan('L1,L0').requested, ['unit-tests', ...tiers[0]]);
    assert.deepEqual(plan('L2,L5', 'Full', true).requested, [...tiers[1], ...tiers[4]]);
    assert.throws(() => plan('L0,L1', 'Full', true));
    assert.throws(() => plan('L1,L1', 'Full', true));
    assert.throws(() => plan('L1,dos-shell'));
    assert(tiers[0].has('dos-shell'));
    for (const mutate of [
        m => m.tiers.L1.push(m.tiers.L2[0]),
        m => m.tiers.L2.pop(),
        m => m.tiers.L2.push(...m.tiers.L1.splice(0)),
        m => { m.gates['DOS-SHELL'] = []; m.tiers.L1.push('DOS-SHELL'); }
    ]) {
        const invalid = structuredClone(manifest);
        mutate(invalid);
        assert.throws(() => gatePlan(invalid, 'Full', 'L1', true));
    }
    assert(!Object.hasOwn(manifest.tiers, 'Host'));
    assert.deepEqual(plan('L0,L1,L2,L3,L4,L5').planned, large);
    assert.deepEqual(plan('L0,L1,L2,L3,L4').planned, medium);
    assert(tiers[3].has('dos-vdmboot'));
    assert.deepEqual(tiers[4], new Set(manifest.suites.win9x));
    assert.deepEqual(new Set(['unit-tests', ...tiers.slice(0, 4).flatMap(t => [...t])]), medium);
    assert.throws(() => plan('L6', 'Full', true));
    assert.deepEqual(new Set(['unit-tests', ...tiers.flatMap(t => [...t])]), large);

    const timed = (Gate, StartMs, PassedIn) => ({ Gate, StartMs, ElapsedMs: 8, CleanupMs: 2, PassedIn });
    assert.deepEqual(tierTimes(manifest, [timed('dos-shell', 6), timed('win101-ntdos', 0),
        timed('win203-ntdos', 20), timed('win16-desktop', 100, 'attempt-1')]),
        { L1: { Groups: 1, ActiveMs: 10, SpanMs: 10 }, L3: { Groups: 2, ActiveMs: 20, SpanMs: 30 } });
    // Count the prerequisite and the two leaves, never their waiting parent.
    assert.deepEqual(tierTimes(manifest, [timed('win3-vdmboot-modes', 0)], [
        { Tier: 'L4', ReadyMs: 1, StartMs: 2, ReleasedMs: 5, Slots: 1 },
        { Tier: 'L4', ReadyMs: 5, StartMs: 10, ReleasedMs: 15, Slots: 2 },
        { Tier: 'L4', ReadyMs: 5, StartMs: 11, ReleasedMs: 14, Slots: 1 }
    ]), { L4: { Groups: 1, ActiveMs: 8, SpanMs: 13, SlotMs: 16, QueueMs: 12 } });
    for (const name of ['unit-tests', 'dos-shell', 'win16-desktop', 'patch-relocation',
        'dos-vdmboot', 'win3-vdmboot-modes', 'win101-ntdos']) assert(medium.has(name));
    for (const name of ['win101-ntdos', 'win203-ntdos']) {
        assert(medium.has(name));
        assert.deepEqual(manifest.gates[name], ['private-desktop']);
    }
    for (const name of manifest.suites.win9x) {
        assert(!medium.has(name) && large.has(name));
        assert.throws(() => select('medium', name));
    }
    assert.deepEqual(new Set([...medium, ...manifest.suites.win9x]), large);
    assert(!medium.has('library-boundary'));
    assert.throws(() => select('small', 'dos-shell'));
    assert.throws(() => select('unknown'));
    for (const name of ['win30-windowed-editors', 'win31-windowed-editors', 'win95-windowed-editors',
        'win98-windowed-editors', 'winme-windowed-editors', 'win31-standard', 'dos-install-drivers', 'w9xfat'])
        assert.throws(() => plan(name));
});

test('Full requires VDMBOOT mixed editors on enhanced Windows 3.x and Windows 9x', () => {
    const names = ['30','31','32','95','98','me'].map(v => 'win' + v + '-vdmboot-windowed-editors');
    const full = plan().planned;
    assert.deepEqual([...plan(names.join(','), 'Full', true).planned], names);
    for (const name of names) {
        assert(full.has(name), name);
        const expected = ['private-desktop'];
        if (name.startsWith('win31-') || manifest.suites.win9x.includes(name)) expected.push('wave-output');
        if (name.startsWith('win31-') || name.startsWith('win95-')) expected.push('midi-output');
        assert.deepEqual(manifest.gates[name], expected, name);
        assert.deepEqual([...plan(name, 'Full', true).planned], [name]);
    }
});

test('windowed editor requires moved text, three equal glyphs and an intact DOS border', () => {
    const frame=(text,rule='solid',width=8)=>{
        const b=Buffer.alloc(54+160*80*4);
        b.write('BM');
        b.writeUInt32LE(54,10);
        b.writeInt32LE(160,18);
        b.writeInt32LE(-80,22);
        b.writeUInt16LE(32,28);
        const mark=(x,y)=>{b[54+(y*160+x)*4+1]=255;};
        for(let x=12;rule!=='absent'&&x<145;x++){
            for(let y=4;y<12;y++)mark(x,y); // bright menu above the border
            if(rule==='solid'||x%16<8)mark(x,16); // broken two-cell glyphs in DBCS mode
        }
        for(let i=0;i<text.length;i++)
            for(let y=0;y<6;y++)if(text.charCodeAt(i)&(1<<y))mark(5+(i+1)*width,24+y);
        return {x:4,y:4,file:b};
    };
    const before=frame('seedB'), after=frame('bbbseedB');
    assert.equal(verifyWindowedText(before,null,'dos'),true);
    assert.equal(verifyWindowedText(frame(''),null,'dos'),false);
    assert.equal(verifyWindowedText(frame('seedB','broken'),null,'dos'),false);
    assert.equal(verifyWindowedText(before,after,'dos').cellWidth,8);
    const compact=(text,rule)=>frame(text,rule,4);
    assert.equal(verifyWindowedText(compact('seedB'),null,'dos'),true);
    assert.equal(verifyWindowedText(compact('seedB'),compact('bbbseedB'),'dos').cellWidth,4);
    assert.equal(verifyWindowedText(compact('seedB','broken'),null,'dos'),false);
    assert.throws(()=>verifyWindowedText(compact('seedB'),compact('bcbseedB'),'dos'));
    for(const wrong of [before,frame(''),frame('bcbseedB'),frame('bbbseedB','absent'),{...after,x:0}])
        assert.throws(()=>verifyWindowedText(before,wrong,'dos'));
    assert.throws(()=>verifyWindowedText(before,frame('bbbseedB','broken'),'dos'),/Broken DOS editor top border/);
    assert.throws(()=>verifyWindowedText(frame('seedB','broken'),after,'dos'),/Broken DOS editor top border/);
});

test('delivery default, subsets and explicit alternatives share one gate vocabulary', () => {
    const all = plan().planned;
    assert.deepEqual(all, new Set(Object.keys(manifest.gates)));
    assert(all.has('win16-desktop'));
    assert(plan(undefined, 'Control').planned.has('win16-desktop'));
    for (const name of ['wow-frontiers', 'wow-guest-controls', 'native-worker', 'native-monitor'])
        assert.throws(() => plan(name));
    assert.deepEqual([...plan('DOS-SHELL,Patch-Relocation-95').planned], ['dos-shell', 'patch-relocation-95', 'unit-tests']);
    assert.deepEqual([...plan('WIN16-DESKTOP', 'Control').planned], ['win16-desktop', 'unit-tests']);
    assert.deepEqual([...plan('dos-shell', 'Product').planned], ['dos-shell', 'unit-tests']);
    assert.throws(() => plan('host-contracts', 'Full', true));
    for (const suite of ['Product', 'Control'])
        for (const name of plan(undefined, suite).planned) assert(all.has(name));
    for (const name of Object.keys(manifest.gates)) assert(plan(name).planned.has(name));
    for (const name of ['', 'bad', 'dos-shell,DOS-SHELL', 'dos-shell,']) assert.throws(() => plan(name));
    assert.throws(() => plan('dos-shell', 'Control'));
    assert.throws(() => plan('library-boundary', 'Full', true));
    assert.throws(() => plan('unit-tests', 'Full', true));
    assert.deepEqual(plan(undefined, 'Full', true).planned,
        new Set([...all].filter(name => name !== 'unit-tests')));
});

test('retry schedules failures and unreached gates once, verifies retained and new receipts together', () => {
    const previous = { Gates: [pass('dos-shell'), { Gate: 'patch-relocation-95', Passed: false }] };
    const retained = passedGates(previous, {}, 'first');
    const planned = plan('dos-shell,patch-relocation-95').planned;
    const run = dispatch(planned, retained);
    assert(!run.wants('dos-shell', 'native-gui', 'session-isolation'));
    assert(!run.start('dos-shell') && !run.start('win16-desktop'));
    assert(run.start('patch-relocation-95'));
    assert.throws(() => run.start('patch-relocation-95'));
    const rows = [...retained.values(), pass('patch-relocation-95')];
    assert.throws(() => run.verify(rows));
    assert(run.start('unit-tests'));
    assert.throws(() => run.verify(rows));
    assert.throws(() => run.verify([...rows, pass('dos-shell')]));
    run.verify([...rows, pass('unit-tests')]);
    assert.throws(() => dispatch(new Set(), retained));
    assert.throws(() => passedGates({ Gates: [...previous.Gates, pass('patch-relocation-95')] }, {}, 'first'));
});

test('native and host identities include architecture and component, replay can be empty', () => {
    const outer = owner => owner === 'ntcon-exe';
    for (const kind of ['unit', undefined]) {
        assert(!hostFixture(kind));
        assert(fixtureSelected(false, kind, 'ntcon-exe', outer));
        assert(!fixtureSelected(false, kind, 'compat', outer));
        assert(!fixtureSelected(true, kind, 'ntcon-exe', outer));
    }
    for (const kind of ['host-integration', 'host-reference']) {
        assert(fixtureSelected(true, kind, 'compat', outer));
        assert(!fixtureSelected(false, kind, 'ntcon-exe', outer));
    }
    for (const kind of ['host-integration', 'host-reference']) assert(hostFixture(kind));
    for (const typo of ['unt', 'host-integraton', '']) assert.throws(() => hostFixture(typo), /Unknown fixture class/);
    const row = { profile: 'example', case: 'a', architecture: 'x86', component: 'compat', passed: true };
    const verify = planCases([row]);
    verify([row]);
    assert.throws(() => planCases([row, row]));
    for (const change of [{architecture: 'x64'}, {component: 'wrong'}, {passed: false}])
        assert.throws(() => verify([{...row, ...change}]));
    const primary = {...row, lane: 'native-contracts', cpuProfile: 'spc486'};
    const replay = {...primary, lane: 'cpu-worker-spc386'};
    assert.throws(() => unitIdentities([primary, replay]), /Duplicate unit/);
    unitIdentities([primary, {...replay, cpuProfile: 'spc386'}, {...primary, architecture: 'x64'}]);
    checkReplay({}, []);
    checkReplay({example: ['a']}, [row]);
    assert.throws(() => checkReplay({example: ['a']}, []));
});

test('fixture lanes keep receipt order and drain in-flight cases after failure', async () => {
    assert(unitPriority(0, 0) < unitPriority(1, 100));
    assert(unitPriority(1, 10) < unitPriority(1, 1));
    const items = Array.from({length: 12}, (_, i) => i);
    const rows = [], started = [];
    const tick = () => new Promise(resolve => setImmediate(resolve));
    let active = 0, peak = 0;
    await runCaseLanes(items, i => i % 4, rows, async (i, group) => {
        peak = Math.max(peak, ++active);
        if (!i) await tick();
        else await Promise.resolve();
        group.push(i);
        --active;
    });
    assert.equal(peak, 4);
    assert.deepEqual(rows, items);
    await assert.rejects(runCaseLanes(items, i => i % 2, started, async (i, group) => {
        if (i === 1) throw new Error('fixture failure');
        await tick();
        group.push(i);
    }), /fixture failure/);
    assert.deepEqual(started, [0]);

    // Different catalogs share permits. Never overlap a suite.
    const slot = limitGates(task => task(), 3);
    const permit = Promise.withResolvers();
    const blocked = slot(() => permit.promise);
    const owners = new Set();
    peak = 0;
    const catalogs = [[], []];
    const jobs = catalogs.map((output, catalog) =>
        runCaseLanes(items, i => i % 3, output, async (i, group) => {
            const key = catalog * 3 + i % 3;
            assert(!owners.has(key));
            owners.add(key);
            peak = Math.max(peak, owners.size);
            await tick();
            owners.delete(key);
            group.push(i);
        }, slot));
    await tick();
    assert.equal(peak, 2);
    assert.deepEqual([...owners], [0, 3]);
    permit.resolve();
    await Promise.all([...jobs, blocked]);
    assert.equal(peak, 3);
    assert.deepEqual(catalogs, [items, items]);
});

test('CTest selection binds owner and command, parallel receipts must cover exact registrations', async () => {
    const labels = {name: 'LABELS', value: ['unit', 'compat']};
    const listing = {
        tests: ['compat.vm.a', 'compat.vm.b'].map(name => ({name, command: ['fixture', name], source: 'test/compat/CMakeLists.txt', properties: [labels]})) };
    const include = owner => owner === 'compat';
    const { registrations, tests } = ctestPlan(listing, include);
    assert.deepEqual(tests, listing.tests);
    const sourcePlan = (tree, name = 'lib.types-layout') => ({
        tree, registrations: new Map([[name, 'lib']]), parallel: new Map([[name, 'lib']]),
        tests: [{name, command: ['cmake.exe', '-DTEST_WORK_DIR=' + tree + '/work', '-P', 'layout.cmake'],
            properties: [{name: 'WORKING_DIRECTORY', value: tree + '/tests'}]}]
    });
    const first = sourcePlan('a'), second = sourcePlan('b');
    assert.deepEqual(shareSourceChecks(first, second), ['lib.types-layout']);
    assert(first.registrations.size && !second.registrations.size && !second.parallel.size);
    for (const change of [
        p => p.tests[0].command.push('native'),
        p => p.tests[0].command.splice(1, 0, '-DTEST_IMAGE=other'),
        p => p.tests[0].properties.push({name: 'TIMEOUT', value: 2}),
        p => p.registrations.set('lib.types-layout', 'kvm'),
        p => p.parallel.clear()
    ]) {
        const plan = sourcePlan('b');
        change(plan);
        assert.deepEqual(shareSourceChecks(first, plan), []);
        assert.equal(plan.registrations.size, 1);
    }
    assert.deepEqual(shareSourceChecks(sourcePlan('a', 'lib.other'), sourcePlan('b', 'lib.other')), []);
    const proofPlan = sourcePlan(path.join(repo, 'scratch'));
    const [source] = proofPlan.tests;
    source.command[3] = path.join(repo, 'src/lib/verify_types_layout.cmake');
    const names = [source.name];
    const closure = () => sourceProofInputs(proofPlan, names, 'cmake.exe');
    assert.equal(closure().length, 1);
    source.command.splice(1, 0, '-DPROGRAM=' + path.join(repo, 'build/image.exe'));
    assert.equal(closure(), undefined);
    source.command.splice(1, 1);
    const proof = {proofKey: 'key', names};
    for (const stale of [undefined, {...proof, names: []}, {...proof, proofKey: 'old'}]) {
        assert.deepEqual(reuseSourceProof(proofPlan, names, 'key', stale), []);
        assert(proofPlan.registrations.has(source.name) && proofPlan.parallel.has(source.name));
    }
    assert.equal(reuseSourceProof(proofPlan, names, 'key', proof)[0].reused, true);
    assert(!proofPlan.registrations.size && !proofPlan.parallel.size);
    await withScratchDirectory('dag-check', root => {
        const name = 'lib.component-dag-unknown-include';
        function fixture(arch) {
            const plan = sourcePlan(arch, name);
            plan.cache = path.join(root, arch);
            const dir = path.join(plan.cache, 'lib-tests', 'fixtures', 'unknown');
            const probe = path.join(dir, 'base', 'probe.c');
            fs.mkdirSync(path.dirname(probe), {recursive: true});
            fs.writeFileSync(probe, 'probe');
            plan.tests[0].command.splice(1, 1, '-DLIBRARY_ROOT:PATH=' + dir.replaceAll('\\', '/'), 'verifier', 'expected');
            return {plan, probe};
        }
        const a = fixture('x86'), b = fixture('x64');
        fs.writeFileSync(b.probe, 'other');
        assert.deepEqual(shareSourceChecks(a.plan, b.plan), []);
        fs.writeFileSync(b.probe, 'probe');
        fs.writeFileSync(b.probe + '.h', '');
        assert.deepEqual(shareSourceChecks(a.plan, b.plan), []);
        fs.unlinkSync(b.probe + '.h');
        assert.deepEqual(shareSourceChecks(a.plan, b.plan), [name]);
    });
    assert.throws(() => ctestPlan({...listing, tests: [{...tests[0], name: 'common.vm.a'}]}, include),
        /does not match owner/);
    assert.throws(() => ctestPlan({...listing, tests: [tests[0], tests[0]]}, include));
    assert.throws(() => ctestPlan(listing, () => false));
    const alias = properties => ctestPlan({...listing, tests: [
        tests[0], {...tests[0], name: 'compat.vm.alias', properties: [labels, ...properties]}
    ]}, include);
    assert.throws(() => alias([{name: 'TIMEOUT', value: 30}]), /Duplicate CTest command/);
    assert.throws(() => alias([{name: 'ENVIRONMENT', value: ['Temp=cache']}]), /overrides owned temp/);
    assert.equal(alias([{name: 'ENVIRONMENT', value: ['MODE=alt']}]).tests.length, 2);
    for (const value of [[], ['unit','common'], ['unit','compat','integration']])
        assert.throws(() => ctestPlan({...listing, tests: [{...tests[0], properties: [{...labels, value}]}]}, include), /labels/);
    const split = property => ctestPlan({...listing, tests: [
        tests[0], {...tests[1], properties: [labels, {name: property, value: true}]}
    ]}, include);
    const {parallel, serial} = split('RUN_SERIAL');
    assert.deepEqual([...parallel.keys()], ['compat.vm.a']);
    assert.deepEqual([...serial.keys()], ['compat.vm.b']);
    for (const property of ['DEPENDS', 'RESOURCE_LOCK', 'RESOURCE_GROUPS', 'FIXTURES_SETUP', 'FIXTURES_REQUIRED', 'WILL_FAIL'])
        assert.throws(() => split(property), /Unsupported CTest property/);
    const rows = ['compat.vm.b', 'compat.vm.a'].map(name =>
        ({architecture: 'x86', component: 'compat', name, elapsedMs: 10, passed: true}));
    const read = input => reconcileCTest(input, 'x86', registrations);
    assert.deepEqual(read(rows).map(row => row.elapsedMs), [10, 10]);
    for (const bad of [rows.slice(1), [rows[0], rows[0]], [...rows, rows[1]]]) assert.throws(() => read(bad));
    for (const change of [{name: 'compat.vm.c'}, {component: 'other'}, {architecture: 'x64'},
        {elapsedMs: NaN}, {elapsedMs: -1}, {passed: undefined}])
        assert.throws(() => read([rows[0], {...rows[1], ...change}]));
    assert(!read([{...rows[0], passed: false}, rows[1]])[0].passed);
});

test('a waiting wide request cannot be starved by repeated backfill', async () => {
    const order = [];
    const task = (id, slots) => ({ id, tier: 'L2', slots, run() { order.push(id); } });
    await runGatePlan([task('owner', 2), task('wide', 3), task('first', 1),
        task('second', 1), task('third', 1)]);
    assert.deepEqual(order, ['owner', 'first', 'wide', 'second', 'third']);
});
