import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, writeJson } from '../../support/fixture-process.mjs';
import { evidenceRoot, numericCsv, readObservation, readObservationCsv, recordInputs, writeObservationCsv } from './performance-evidence.mjs';

const { CaseRoot, BuildRoot, SelfTest } = fixtureOptions(['BuildRoot'], ['CaseRoot', 'SelfTest']);
assert(SelfTest === '1' ? !CaseRoot : SelfTest === undefined && CaseRoot, 'Use --case-root or --self-test 1');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const out = name => path.join(root, name);

function readCodeMap(file) {
    const text = readObservation(file);
    const preferred = /Preferred load address is ([0-9a-f]+)/i.exec(text)?.[1];
    assert(preferred, 'Missing exact image MAP preferred base');
    const symbols = [...text.matchAll(/^\s+0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s/gim)]
        .map(match => ({ name: match[1], va: parseInt(match[2], 16) })).sort((a, b) => a.va - b.va);
    assert(symbols.length, 'No code-segment symbols');
    return { preferred: parseInt(preferred, 16), symbols };
}

function locate(pc, modules, tables) {
    const matches = modules.filter(module => pc >= module.base && pc < module.base + module.size);
    if (!matches.length) return { module: '<outside-known-module>', nearestCodeSymbol: '<unresolved>', offset: 0 };
    assert.equal(matches.length, 1, 'Ambiguous native module ranges');
    const [{ name, base }] = matches;
    const offset = pc - base;
    const map = tables.get(name.toLowerCase());
    if (!map) return { module: name, nearestCodeSymbol: '<no-MAP>', offset };
    const address = offset + map.preferred;
    let left = 0;
    let right = map.symbols.length;
    while (left < right) {
        const mid = Math.floor((left + right) / 2);
        if (map.symbols[mid].va <= address) left = mid + 1;
        else right = mid;
    }
    if (!left) return { module: name, nearestCodeSymbol: '<before-first-code-symbol>', offset };
    const symbol = map.symbols[left - 1];
    return { module: name, nearestCodeSymbol: symbol.name, offset: address - symbol.va };
}

function verifyFrozen(files) {
    for (const row of readObservationCsv(files)) {
        assert(row.Path && /^[0-9a-f]{64}$/i.test(row.Hash), 'Malformed input digest: ' + files);
        assert.equal(hashFile(row.Path), row.Hash.toUpperCase(), 'Frozen analysis input changed: ' + row.Path);
    }
}

function summarize() {
    const source = evidenceRoot(CaseRoot);
    const from = name => path.join(source, name);
    for (const file of ['exit.txt', 'measurement/exit.txt']) {
        assert.equal(readObservation(from(file)).trim(), '0', 'Complete callback measurement required');
    }
    const sampleFile = from('measurement/normal-sampled-sample.stdout.txt');
    const callbackFile = from('measurement/normal-sampled/callbacks.csv');
    const diagnostic = from('diagnostic-inputs.csv');
    const maps = ['ntvdm.exe', 'WOW32.DLL'];
    verifyFrozen(diagnostic);
    recordInputs(out('inputs.csv'), [fileURLToPath(import.meta.url),
        fileURLToPath(new URL('performance-evidence.mjs', import.meta.url)), sampleFile, callbackFile,
        ...maps.map(name => from('measurement/' + name + '.map')), diagnostic]);
    const tables = new Map(maps.map(name => [name.toLowerCase(), readCodeMap(from('measurement/' + name + '.map'))]));
    const text = readObservation(sampleFile);
    const modules = [...text.matchAll(/^module=(\S+) base=([0-9a-f]{8}) size=([0-9a-f]{8})\r?$/gim)]
        .map(match => ({ name: match[1], base: parseInt(match[2], 16), size: parseInt(match[3], 16) }));
    const callbacks = numericCsv(callbackFile, ['thread', 'entered', 'returned', 'phase_entered', 'phase_returned']);
    assert(callbacks.length === 30 && new Set(callbacks.map(row => row.thread)).size === 1, 'Expected thirty callbacks in one window thread');
    assert(callbacks.every(row => row.entered <= row.phase_entered && row.phase_entered <= row.phase_returned &&
        row.phase_returned <= row.returned), 'Unordered callback receipt');
    const thread = callbacks[0].thread;
    const recorded = [...text.matchAll(/^sample=(\d+) tid=(\d+) pc=([0-9a-f]{8}) .* qpc=(\d+)\r?$/gim)];
    assert(recorded.length, 'No recorded native samples');
    let ambiguous = 0;
    const selected = [];
    const counts = new Map();
    for (const [, round, tid, pc, qpc] of recorded) {
        const time = BigInt(qpc);
        const active = callbacks.filter(row => time >= row.entered && time <= row.returned);
        if (active.length > 1) ++ambiguous;
        if (active.length !== 1) continue;
        const [span] = active;
        const location = locate(parseInt(pc, 16), modules, tables);
        const role = BigInt(tid) === thread ? 'callback-thread' : 'other-thread';
        const phase = time < span.phase_entered ? 'pre' : time <= span.phase_returned ? 'dispatch' : 'post';
        selected.push({ round: Number(round), nativeThread: Number(tid), callbackThread: Number(thread), role, phase,
            pc: pc.toUpperCase(), qpc, ...location });
        const label = JSON.stringify([role, phase, location.module, location.nearestCodeSymbol]);
        if (!counts.has(label)) counts.set(label, { role, phase, module: location.module, nearestCodeSymbol: location.nearestCodeSymbol, samples: 0 });
        ++counts.get(label).samples;
    }
    verifyFrozen(out('inputs.csv'));
    verifyFrozen(diagnostic);
    writeObservationCsv(out('selected.csv'), selected,
        ['round', 'nativeThread', 'callbackThread', 'role', 'phase', 'pc', 'qpc', 'module', 'nearestCodeSymbol', 'offset']);
    writeJson(out('counts.json'), [...counts.values()].sort((a, b) => b.samples - a.samples));
    writeJson(out('result.json'), { recordedSamples: recorded.length, insideCallbackIntervals: selected.length,
        callbackThreadSamples: selected.filter(row => row.role === 'callback-thread').length, ambiguousIntervalSamples: ambiguous,
        liveProcessRead: false, limits: 'Unweighted samples and nearest MAP symbols. No stack unwinding or CPU-time attribution.' });
}

try {
    if (SelfTest) {
        const modules = [{ name: 'ntvdm.exe', base: 0x1000, size: 0x100 }];
        const tables = new Map([['ntvdm.exe', { preferred: 0x400000, symbols: [{ name: 'A', va: 0x400010 }, { name: 'B', va: 0x400020 }] }]]);
        assert.deepEqual(locate(0x1010, modules, tables), { module: 'ntvdm.exe', nearestCodeSymbol: 'A', offset: 0 });
        assert.deepEqual(locate(0x1025, modules, tables), { module: 'ntvdm.exe', nearestCodeSymbol: 'B', offset: 5 });
        assert.equal(locate(0x1100, modules, tables).module, '<outside-known-module>');
        assert.equal(locate(0x1005, modules, tables).nearestCodeSymbol, '<before-first-code-symbol>');
        fs.writeFileSync(out('result.txt'), 'CALLBACK_PC_PARSER positive=2 range_boundaries=2\n');
    } else summarize();
    fs.writeFileSync(out('exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(out('failure.txt'), error.stack + '\n');
    fs.writeFileSync(out('exit.txt'), '1\n');
    throw error;
}
