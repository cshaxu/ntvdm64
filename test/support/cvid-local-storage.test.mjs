import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import test from 'node:test';

const directory = path.resolve(path.dirname(fileURLToPath(import.meta.url)),
    '../../src/mvdm-host/softpc.new/base/cvidc');
function verify(source) {
    const body = source.slice(source.indexOf('LOCAL   IUH     crules  IFN5'));
    const frame = body.match(/^IUH LocalStorage\[(\d+)\];/m);
    assert(frame, 'missing invocation-owned frame');
    const capacity = Number(frame[1]);
    assert(!/static\s+IUH\s+LocalStorage/.test(body), 'shared frame');
    assert(/SAVED\s+IUH\s*\*LocalIUH/.test(body), 'continuation pointer changed');
    assert(!/LocalIUH\s*=\s*\(IUH\s*\*\)\s*(?:malloc|calloc)/.test(body), 'heap allocation');
    assert(!/free\s*\(\s*LocalIUH\s*\)/.test(body), 'heap release');
    assert(!/memset\s*\(\s*LocalStorage/.test(body), 'malloc entries acquired zeroing');
    const entries = [...body.matchAll(/if\(\s*(\d+)\s*>\s*0\s*\)\s*LocalIUH\s*=\s*LocalStorage\s*;/g)];
    assert.equal(capacity, Math.max(...entries.map(entry => Number(entry[1]) / 4)), 'nonminimal capacity');
    for (const expression of [/ENTER_SECTION/g, /CopyLocalIUH\s*=\s*LocalIUH/g,
        /LocalIUH\s*=\s*CopyLocalIUH/g, /LocalIUH\s*=\s*LocalStorage/g])
        assert.equal([...body.matchAll(expression)].length, entries.length, 'entry save/bind/restore count');
    for (const section of body.split(/case\s+S_\w+_id\s*:/).slice(1)) {
        const binding = section.match(/if\(\s*(\d+)\s*>\s*0\s*\)\s*LocalIUH\s*=\s*LocalStorage/);
        const slots = binding ? Number(binding[1]) / 4 : 0;
        for (const [, index] of section.matchAll(/LocalIUH\s*\+\s*(\d+)/g))
            assert(Number(index) < slots, 'index outside owning rule');
    }
    return entries.length;
}
const files = fs.readdirSync(directory).filter(name => /^(sevid\d{3}|sinit01[123])\.c$/.test(name));
test('C-VID: 34 invocation frames preserve all 1062 entry lifetimes', () => {
    assert.equal(files.length, 34);
    assert.equal(files.reduce((count, file) => count + verify(fs.readFileSync(path.join(directory, file), 'utf8')), 0), 1062);
});
test('C-VID: reject shared/undersized frames, lost restoration and changed zeroing', () => {
    for (const file of files) {
        const source = fs.readFileSync(path.join(directory, file), 'utf8');
        for (const candidate of [source.replace(/IUH LocalStorage\[\d+\]/, 'IUH LocalStorage[0]'),
            source.replace('IUH LocalStorage[', 'static IUH LocalStorage['),
            source.replace('LocalIUH=CopyLocalIUH', 'LocalIUH=0'),
            source.replace('LocalStorage\t;', 'memset(LocalStorage, 0, sizeof(LocalStorage));')])
            assert.throws(() => verify(candidate));
    }
});
