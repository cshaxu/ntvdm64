import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';
import { evidenceRoot, numericCsv, readObservation, writeObservationCsv } from './performance-evidence.mjs';

const { BuildRoot } = fixtureOptions(['BuildRoot']);
const root = evidenceRoot(BuildRoot);
const file = name => path.join(root, name);
assert.equal(readObservation(file('exit.txt')).trim(), '0', 'Latency group did not complete');
assert(!fs.existsSync(file('summary.json')), 'Keep sealed summary');
const cases = ['normal', 'normal-sampled', 'private'];
const inputs = new Map();
const latency = cases.map(name => {
    const rows = numericCsv(file(name + '/latency.csv'), ['operation', 'microseconds', 'start', 'stop', 'frequency']);
    assert(rows.length === 12 && rows.every((row, index) => row.operation === BigInt(index) &&
        row.start <= row.stop && row.frequency > 0n && row.frequency === rows[0].frequency), 'Invalid input measurements: ' + name);
    inputs.set(name, rows);
    const ordered = rows.map(row => Number(row.microseconds)).sort((a, b) => a - b);
    return { case: name, operations: 12, minUs: ordered[0], medianUs: (ordered[5] + ordered[6]) / 2, p95Us: ordered[11],
        meanUs: ordered.reduce((total, value) => total + value, 0) / 12, maxUs: ordered[11] };
});

const maps = new Map();
for (const name of ['ntvdm.exe', 'WOW32.DLL']) {
    const source = readObservation(file(name + '.map'));
    const preferred = /Preferred load address is ([0-9a-f]+)/i.exec(source)?.[1];
    assert(preferred, 'Missing MAP preferred base: ' + name);
    const entries = [...source.matchAll(/^\s+[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s/gim)]
        .map(match => ({ name: match[1], offset: parseInt(match[2], 16) - parseInt(preferred, 16) }))
        .sort((a, b) => a.offset - b.offset);
    maps.set(name.toLowerCase(), entries);
}

function nearest(entries, offset) {
    let first = 0;
    let end = entries.length;
    while (first < end) {
        const middle = Math.floor((first + end) / 2);
        if (entries[middle].offset <= offset) first = middle + 1;
        else end = middle;
    }
    return entries[first - 1];
}

const source = readObservation(file('normal-sampled-sample.stdout.txt'));
const modules = [...source.matchAll(/^module=(\S+) base=([0-9a-f]+) size=([0-9a-f]+)/gim)]
    .map(match => ({ name: match[1], base: parseInt(match[2], 16), size: parseInt(match[3], 16) }));
const threads = [...source.matchAll(/^cpu tid=(\d+) microseconds=(\d+)/gm)]
    .map(match => ({ id: Number(match[1]), cpuUs: Number(match[2]) })).sort((a, b) => b.cpuUs - a.cpuUs);
const thread = threads[0];
assert(thread, 'No sampled thread timing');
const rows = inputs.get('normal-sampled');
const first = rows[0].start;
const last = rows.at(-1).stop;
const samples = [];
const counts = new Map();
for (const match of source.matchAll(/^sample=\d+ tid=(\d+) pc=([0-9a-f]+) .* qpc=(\d+)\r?$/gim)) {
    const qpc = BigInt(match[3]);
    if (Number(match[1]) !== thread.id || qpc < first || qpc > last) continue;
    const pc = parseInt(match[2], 16);
    const module = modules.find(entry => pc >= entry.base && pc < entry.base + entry.size);
    let symbol = module?.name ?? 'unresolved';
    let offset = null;
    if (module) {
        const match = nearest(maps.get(module.name.toLowerCase()) ?? [], pc - module.base);
        if (match) {
            symbol += '!' + match.name;
            offset = pc - module.base - match.offset;
        }
    }
    samples.push({ qpc: qpc.toString(), pc: pc.toString(16).toUpperCase().padStart(8, '0'), module: module?.name,
        nearestMapSymbol: symbol, offset });
    counts.set(symbol, (counts.get(symbol) ?? 0) + 1);
}
assert(samples.length, 'No active-input samples');
writeObservationCsv(file('active-input-samples.csv'), samples);
const result = { latency, sampledThread: thread, activeWallUs: Number(last - first) * 1000000 / Number(rows[0].frequency),
    activeSamples: samples.length,
    histogram: [...counts.entries()].map(([Name, Count]) => ({ Name, Count })).sort((a, b) => b.Count - a.Count),
    limits: 'Posted input to pixel observation. MAP symbols are nearest matches and do not measure CPU shares.' };
fs.writeFileSync(file('summary.json'), JSON.stringify(result, null, 2) + '\n', { flag: 'wx' });
console.log(JSON.stringify(result, null, 2));
