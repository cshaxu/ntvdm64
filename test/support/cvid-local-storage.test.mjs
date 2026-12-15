import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { temporaryCvid } from './cvid-render.mjs';
import test, { after } from 'node:test';

const directory = temporaryCvid('new', after);
function verify(source, file) {
    const body = source.slice(source.indexOf('LOCAL   IUH     crules  IFN5'));
    const frame = body.match(/^IUH LocalStorage\[(\d+)\];$/m);
    assert(frame, 'missing invocation-owned frame');
    const capacity = Number(frame[1]);
    assert(!/static\s+IUH\s+LocalStorage/.test(body), 'shared frame');
    const count = { 'sevid016.c': 18, 'sevid017.c': 7, 'sevid018.c': 7 }[file];
    if (count) {
        assert.match(body, /^IUH\s+\*LocalIUH\s*=\s*\(IUH \*\)0;/m, 'per-call pointer');
        const calls = [...body.matchAll(/returnValue\s*=\s*(L\w+)\(v1/g)];
        assert.equal(calls.length, count, 'terminal calls');
        for (const [, label] of calls) {
            const target = body.split('case\t' + label + '_id')[1];
            assert(target && /J_LEAVE_SECTION/.test(target));
            assert.doesNotMatch(target.split('J_LEAVE_SECTION')[0], /\bLocalIUH\b/, 'terminal reads caller');
        }
    } else {
        assert.match(body, /SAVED\s+IUH\s*\*LocalIUH/, 'saved pointer');
    }
    assert(!/LocalIUH\s*=\s*\(IUH\s*\*\)\s*(?:malloc|calloc)/.test(body), 'heap allocation');
    assert(!/free\s*\(\s*LocalIUH\s*\)/.test(body), 'heap release');
    const entries = [...body.matchAll(/if\(\s*(\d+)\s*>\s*0\s*\)\s*LocalIUH\s*=\s*([^;]+);/g)];
    assert.equal(capacity, Math.max(...entries.map(entry => Number(entry[1]) / 4)), 'nonminimal capacity');
    for (const expression of [/ENTER_SECTION/g, /CopyLocalIUH\s*=\s*LocalIUH/g,
        /LocalIUH\s*=\s*CopyLocalIUH/g, /LocalIUH\s*=\s*(?:\(IUH \*\)memset\()?LocalStorage\b/g])
        assert.equal([...body.matchAll(expression)].length, entries.length, 'entry save/bind/restore count');
    const sections = body.split(/case\s+S_(\d+)_\w+_id\s*:/);
    for (let i = 1; i < sections.length; i += 2) {
        const section = sections[i + 1];
        const binding = section.match(/if\(\s*(\d+)\s*>\s*0\s*\)\s*LocalIUH\s*=\s*([^;]+);/);
        const slots = binding ? Number(binding[1]) / 4 : 0;
        if (binding) {
            assert.equal(binding[2].trim(), 'LocalStorage', 'entry initialization S_' + sections[i]);
        }
        for (const [, index] of section.matchAll(/LocalIUH\s*\+\s*(\d+)/g))
            assert(Number(index) < slots, 'index outside owning rule');
    }
    return entries.length;
}
const files = fs.readdirSync(directory).filter(name => /^(sevid\d{3}|sinit01[123])\.c$/.test(name));
test('C-VID: 34 invocation frames preserve all 1062 entry lifetimes', () => {
    assert.equal(files.length, 34);
    assert.equal(files.reduce((count, file) => count + verify(fs.readFileSync(path.join(directory, file), 'utf8'), file), 0), 1062);
});
test('C-VID: reject shared/undersized frames, lost restoration and changed zeroing', () => {
    for (const file of files) {
        const source = fs.readFileSync(path.join(directory, file), 'utf8');
        if (/^sevid01[678]\.c$/.test(file)) {
            assert.throws(() => verify(source.replace(/^IUH\s+\*LocalIUH/m, 'SAVED $&'), file), /per-call pointer/);
            const label = source.match(/returnValue\s*=\s*(L\w+)\(v1/)[1];
            assert.throws(() => verify(source.replace('case\t' + label + '_id', '$& LocalIUH[0]'), file), /terminal reads caller/);
        }
        for (const candidate of [source.replace(/IUH LocalStorage\[\d+\]/, 'IUH LocalStorage[0]'),
            source.replace('IUH LocalStorage[', 'static IUH LocalStorage['),
            source.replace('LocalIUH=CopyLocalIUH', 'LocalIUH=0'),
            source.replace('LocalStorage\t;', 'memset(LocalStorage, 0, sizeof(LocalStorage));')])
            assert.throws(() => verify(candidate, file));
    }
});

test('C-VID: DWORD readers define the whole accumulator before merging lanes', () => {
    const source = fs.readFileSync(path.join(directory, 'sevid000.c'), 'utf8');
    const sections = source.split(/case\s+S_(\d+)_\w+_id\s*:/);
    for (const [rule, slot] of [[2089,2], [2093,1], [2097,2], [2101,2], [2105,1], [2109,3], [2117,1]]) {
        const section = sections[sections.indexOf(String(rule)) + 1];
        const first = section.split('\n').find(line => line.includes('LocalIUH+' + slot + ')'));
        assert(first, 'missing accumulator S_' + rule);
        assert.match(first, /^\s*\*\(\(IU32\s*\*\)\(LocalIUH\+\d+\)\s*\+\s*REGLONG\)\s*=/, 'S_' + rule);
    }
});

test('C-VID: backward move callers retire without reading a released frame', () => {
    const sources = ['019', '020'].map(n =>
        fs.readFileSync(path.join(directory, 'sevid' + n + '.c'), 'utf8')).join('\n');
    function verifyReturns(code) {
        const sections = code.split(/case\s+S_(\d+)_\w+_id\s*:/);
        let calls = 0;
        for (let i = 1; i < sections.length; i += 2) {
            const section = sections[i + 1].replace(/\/\*[\s\S]*?\*\//g, '');
            for (const call of section.matchAll(/returnValue\s*=\s*S_(\d+)_\w+\([^;]*\);/g)) {
                if (+call[1] < 2705 || +call[1] > 2731) continue;
                const tail = section.slice(call.index + call[0].length);
                const exit = tail.search(/LocalIUH\s*=\s*CopyLocalIUH|return\s*\(\s*returnValue\s*\)/);
                assert(exit >= 0, 'missing return in S_' + sections[i]);
                assert.doesNotMatch(tail.slice(0, exit), /\bLocalIUH\b/, 'live frame in S_' + sections[i]);
                ++calls;
            }
        }
        assert.equal(calls, 19);
    }
    verifyReturns(sources);
    assert.throws(() => verifyReturns(sources.replace(
        /returnValue\s*=\s*S_2706_\w+\([^;]*\);/, '$& r2 = LocalIUH[0];')), /live frame/);
});
