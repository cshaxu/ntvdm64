import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, writeJson } from '../../support/fixture-process.mjs';
import { evidenceRoot, numericCsv, readObservation, recordInputs, writeObservationCsv } from './performance-evidence.mjs';

const [kind, ...args] = process.argv.slice(2);
assert(['graph', 'page'].includes(kind), 'Use graph or page');
const graph = kind === 'graph';
const { BuildRoot } = fixtureOptions(['BuildRoot'], [], args);
const root = evidenceRoot(BuildRoot);
const get = name => path.join(root, name);
const prefix = graph ? 'graph-cost' : 'cost';
const summaryPath = get(prefix + '-summary.json');
assert(!fs.existsSync(summaryPath), 'Keep sealed diagnostic summary');
const wholeRunExit = readObservation(get('exit.txt')).trim();
assert(graph || wholeRunExit === '0', 'Complete diagnostic/control group must pass first');

const cases = ['normal', 'normal-sampled', 'private'];
const names = graph ? ['capture', 'normalize', 'project', 'refresh', 'commit', 'unused'] :
    ['class-collection', 'retired-windows', 'view-copy', 'graph-project', 'class-sort', 'view-sort'];
const counterRow = /^cost phase=(before|after) operation=(\d+) kind=(\d+) calls=(\d+) ticks=(\d+) items=(\d+) largest=(\d+) longest=(\d+) frequency=(\d+) qpc=(\d+) sequence=(\d+)$/;
const operations = [];
const summary = [];
const omitted = [];
const sum = (rows, field) => rows.reduce((total, row) => total + row[field], 0);

for (const name of cases) {
    const status = get('measurement/' + name + '-game.exit.txt');
    if (graph && (!fs.existsSync(status) || readObservation(status).trim() !== '0')) {
        omitted.push({ case: name, reason: 'Actual diagnostic probe did not pass; no timing inference' });
        continue;
    }
    const counters = new Map();
    let frequency;
    for (const line of readObservation(get('measurement/' + name + '-game.stdout.txt')).split(/\r?\n/)) {
        const match = counterRow.exec(line);
        if (!match) continue;
        const [, phase, operation, index, ...fields] = match;
        const [calls, ticks, items, largest, longest, clock, qpc, sequence] = fields.map(BigInt);
        assert(clock > 0n && (frequency === undefined || clock === frequency) && sequence % 2n === 0n,
            'Inconsistent diagnostic frequency or sequence: ' + name);
        frequency = clock;
        const key = Number(operation) + '/' + Number(index) + '/' + phase;
        assert(!counters.has(key), 'Duplicated counter boundary: ' + key);
        counters.set(key, { calls, ticks, items, largest, longest, qpc });
    }
    assert.equal(counters.size, 144, 'Expected twelve six-kind snapshot pairs: ' + name);
    const fields = ['operation', 'start', 'stop', 'microseconds'];
    const times = numericCsv(get('measurement/' + name + '/latency.csv'), fields);
    assert.equal(times.length, 12, 'Twelve input intervals required');
    const input = new Map(times.map(row => [Number(row.operation), row]));
    assert.equal(input.size, 12, 'Duplicate input interval');

    let baselineInputMilliseconds;
    if (!graph) {
        assert(!/^cost /m.test(readObservation(get('baseline/' + name + '-game.stdout.txt'))),
            'Instrumentation leaked into the baseline probe');
        const baseline = numericCsv(get('baseline/' + name + '/latency.csv'), ['microseconds']);
        assert.equal(baseline.length, 12, 'Twelve baseline input intervals required');
        baselineInputMilliseconds = baseline.reduce((total, row) => total + Number(row.microseconds), 0) / 1000;
    }

    const elapsed = ticks => Number(ticks) * 1000 / Number(frequency);
    const startIndex = operations.length;
    for (let operation = 0; operation < 12; ++operation) {
        const clock = input.get(operation);
        assert(clock && clock.start <= clock.stop, 'Missing or reversed input interval: ' + operation);
        for (const [index, label] of names.entries()) {
            const before = counters.get(operation + '/' + index + '/before');
            const after = counters.get(operation + '/' + index + '/after');
            assert(before && after, 'Missing counter boundary: ' + operation + '/' + index);
            const calls = after.calls - before.calls;
            const ticks = after.ticks - before.ticks;
            const items = after.items - before.items;
            assert(calls >= 0n && ticks >= 0n && items >= 0n && before.qpc <= clock.start && after.qpc >= clock.stop,
                'Nonmonotonic or mis-bracketed diagnostic interval: ' + name + '/' + operation + '/' + index);
            if (graph && label === 'unused') assert(!(calls || ticks || items), 'Unused counter contaminated');
            operations.push({ case: name, operation, kind: label, calls: Number(calls), milliseconds: elapsed(ticks),
                items: Number(items), bracketMilliseconds: elapsed(after.qpc - before.qpc),
                inputMilliseconds: Number(clock.microseconds) / 1000, lifetimeLargestItems: Number(after.largest),
                lifetimeLongestMilliseconds: elapsed(after.longest) });
        }
    }
    for (const label of names) {
        const rows = operations.slice(startIndex).filter(row => row.kind === label);
        summary.push({ case: name, kind: label, operations: rows.length, calls: sum(rows, 'calls'),
            items: sum(rows, 'items'), inclusiveMilliseconds: sum(rows, 'milliseconds'),
            bracketMilliseconds: sum(rows, 'bracketMilliseconds'), inputMilliseconds: sum(rows, 'inputMilliseconds'),
            ...(graph ? {} : { baselineInputMilliseconds }) });
    }
}
assert(summary.length, 'No valid actual timing group');
const inputs = [fileURLToPath(import.meta.url), fileURLToPath(new URL('performance-evidence.mjs', import.meta.url)),
    get('diagnostic.json'), get('inputs.csv'), get('diagnostic-inputs.csv')];
const objects = get('object-inputs.csv');
if (fs.existsSync(objects)) inputs.push(objects);
if (graph) {
    recordInputs(get('graph-summary-inputs.csv'), inputs);
    writeJson(get('graph-cost-limits.json'), { wholeRunExit, omitted,
        limits: 'Inclusive nested durations. Counter brackets include observer quiescence. Omitted cases do not pass.',
        performanceFixed: false, published: false });
} else {
    recordInputs(get('cost-summary-inputs.csv'), inputs);
    writeObservationCsv(get('cost-operations.csv'), operations);
    writeJson(get('cost-limits.json'), {
        source: 'Isolated diagnostic worker with stable even-sequence snapshots',
        durations: 'Inclusive per kind. Nested durations must not be added.',
        latency: 'Posted input, drawing, and 20 ms polling. Physical mouse latency is outside this test.',
        observer: 'Counter reads and quiescence lie outside the input stopwatch and inside the counter bracket.',
        originalGuestModified: false, productionModified: false
    });
    fs.writeFileSync(get('cost-summary.txt'), 'PASS twelve input intervals and uninstrumented controls in three environments\n', { flag: 'wx' });
}
fs.writeFileSync(summaryPath, JSON.stringify(summary, null, 2) + '\n', { flag: 'wx' });
console.log('PASS ' + kind + ' cost summary with ' + operations.length + ' counter brackets');
