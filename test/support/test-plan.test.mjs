import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import { gatePlan, dispatch } from '../../tools/audit/gate-plan.mjs';
import { passedGates } from '../../tools/audit/retry-gates.mjs';
import { checkReplay, planCases } from './unit/case-plan.mjs';
import { ctestPlan, reconcileCTest } from './unit/ctest-plan.mjs';

import { verifyWindowedText } from '../integration/ntvdm64-386/windowed-editor-frame.mjs';
import {compareStartup, verifyStartup} from '../integration/audio-output/startup-levels.mjs';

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
const plan = (only, suite = 'Full', skip = false, library = true) =>
    gatePlan(manifest, suite, only, skip, library);
const pass = Gate => ({ Gate, Status: 'passed', Passed: true });

test('five installed Windows mixed editor gates can run together or separately', () => {
    const names=['30','31','95','98','me'].map(v=>'win'+v+'-windowed-editors');
    assert.deepEqual([...plan(names.join(','),'Full',true).planned],names);
    const full=plan().planned;
    for(const name of names) {
        assert.equal(full.has(name),name==='win31-windowed-editors',name);
        assert.deepEqual(manifest.gates[name],['private-desktop']);
        assert.deepEqual([...plan(name,'Full',true).planned],[name]);
    }
});

test('Full requires VDMBOOT mixed editors on enhanced Windows 3.x and Windows 9x', () => {
    const names = ['30','31','32','95','98','me'].map(v => 'win' + v + '-vdmboot-windowed-editors');
    const full = plan().planned;
    assert.deepEqual([...plan(names.join(','), 'Full', true).planned], names);
    for (const name of names) {
        assert(full.has(name), name);
        assert.deepEqual(manifest.gates[name], ['private-desktop']);
        assert.deepEqual([...plan(name, 'Full', true).planned], [name]);
    }
});

test('windowed editor requires moved text, three equal glyphs and an intact DOS border', () => {
    const frame=(text,rule='solid')=>{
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
            for(let y=0;y<6;y++)if(text.charCodeAt(i)&(1<<y))mark(13+i*8,24+y);
        return {x:4,y:4,file:b};
    };
    const before=frame('seedB'), after=frame('bbbseedB');
    assert.equal(verifyWindowedText(before,null,'dos'),true);
    assert.equal(verifyWindowedText(frame(''),null,'dos'),false);
    assert.equal(verifyWindowedText(frame('seedB','broken'),null,'dos'),false);
    assert.equal(verifyWindowedText(before,after,'dos').cellWidth,8);
    for(const wrong of [before,frame(''),frame('bcbseedB'),frame('bbbseedB','absent'),{...after,x:0}])
        assert.throws(()=>verifyWindowedText(before,wrong,'dos'));
    assert.throws(()=>verifyWindowedText(before,frame('bbbseedB','broken'),'dos'),/Broken DOS editor top border/);
    assert.throws(()=>verifyWindowedText(frame('seedB','broken'),after,'dos'),/Broken DOS editor top border/);
});

test('delivery default, subsets and explicit alternatives share one gate vocabulary', () => {
    const all = plan().planned;
    assert.equal(all.size, 59);
    for (const name of ['wow-window-lifetime', 'wow-messages', 'wow-dde']) assert(all.has(name));
    for (const name of ['native-worker', 'nested-recovery']) assert(plan(undefined, 'Control').planned.has(name));
    for (const v of ['95', '98', 'me']) assert(all.has('win' + v + '-startup-audio'));
    assert(all.has('win95-desktop-audio') && !all.has('win95-audio'));
    assert.deepEqual([...plan('console-17,Win95-Audio').planned], ['Console-17', 'win95-audio', 'unit-tests']);
    assert.deepEqual([...plan('RPC', 'Control').planned], ['rpc', 'unit-tests']);
    assert.deepEqual([...plan('Window-17', 'Product').planned], ['Window-17', 'unit-tests']);
    assert.deepEqual([...plan('win95', 'Full', true).planned], ['win95']);
    for (const suite of ['Product', 'Control'])
        for (const name of plan(undefined, suite).planned) assert(all.has(name));
    for (const name of Object.keys(manifest.gates)) assert(plan(name).planned.has(name));
    for (const name of ['', 'bad', 'rpc,RPC', 'rpc,']) assert.throws(() => plan(name));
    assert.throws(() => plan('rpc', 'Product'));
    assert.throws(() => plan('library-boundary', 'Full', false, false));
    assert.throws(() => plan('unit-tests', 'Full', true));
    assert.deepEqual(plan(undefined, 'Full', true, false).planned,
        new Set([...all].filter(name => !['unit-tests', 'library-boundary'].includes(name))));
});

test('retry schedules failures and unreached gates once, verifies retained and new receipts together', () => {
    const previous = { Gates: [pass('rpc'), { Gate: 'win95', Passed: false }] };
    const retained = passedGates(previous, {}, 'first');
    const planned = plan('rpc,win95').planned;
    const run = dispatch(planned, retained);
    assert(!run.wants('rpc', 'native-gui', 'session-isolation'));
    assert(!run.start('rpc') && !run.start('wow-bitmap'));
    assert(run.start('win95'));
    assert.throws(() => run.start('win95'));
    const rows = [...retained.values(), pass('win95')];
    assert.throws(() => run.verify(rows));
    assert(run.start('unit-tests'));
    assert.throws(() => run.verify(rows));
    assert.throws(() => run.verify([...rows, pass('rpc')]));
    run.verify([...rows, pass('unit-tests')]);
    assert.throws(() => dispatch(new Set(), retained));
    assert.throws(() => passedGates({ Gates: [...previous.Gates, pass('win95')] }, {}, 'first'));
});

test('native and host identities include architecture and component, replay can be empty', () => {
    const row = { profile: 'example', case: 'a', architecture: 'x86', component: 'compat', passed: true };
    const verify = planCases([row]);
    verify([row]);
    assert.throws(() => planCases([row, row]));
    for (const change of [{architecture: 'x64'}, {component: 'wrong'}, {passed: false}])
        assert.throws(() => verify([{...row, ...change}]));
    checkReplay({}, []);
    checkReplay({example: ['a']}, [row]);
    assert.throws(() => checkReplay({example: ['a']}, []));
});

test('CTest selection binds owner and command, parallel JUnit must cover exact registrations', () => {
    const listing = { backtraceGraph: { files: ['test/compat/CMakeLists.txt'], nodes: [{file: 0}] },
        tests: ['a', 'b'].map(name => ({name, command: ['fixture', name], backtrace: 0})) };
    const include = owner => owner === 'compat';
    const { registrations, tests } = ctestPlan(listing, include);
    assert.deepEqual(tests, listing.tests);
    assert.throws(() => ctestPlan({...listing, tests: [tests[0], tests[0]]}, include));
    assert.throws(() => ctestPlan(listing, () => false));
    const xml = '<testsuite tests="2">' + ['b', 'a'].map(name =>
        '<testcase name="' + name + '" time="1.0e-2" status="run"><system-out/></testcase>').join('') + '</testsuite>';
    const read = input => reconcileCTest(input, 'x86', registrations);
    assert.deepEqual(read(xml).map(row => row.elapsedMs), [10, 10]);
    for (const bad of [xml.slice(0, -1), xml.replace('"b"', '"a"'), xml.replace('"b"', '"c"'),
        xml.replace('<testsuite ', '<testsuite failures="1" '),
        xml.replace('1.0e-2', 'NaN'), xml.replace('tests="2"', 'tests="1"'), xml.replace('</testcase>', '')])
        assert.throws(() => read(bad));
    for (const element of ['failure', 'error', 'skipped'])
        assert(!read(xml.replace('<system-out/>', '<' + element + '/>'))[0].passed);
});
