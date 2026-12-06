import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, writeJson } from './fixture-process.mjs';
import { evidenceRoot, numericCsv, readObservation, writeObservationCsv } from './performance-evidence.mjs';

const { BuildRoot, SelfTest } = fixtureOptions(['BuildRoot'], ['SelfTest']);
assert(SelfTest === undefined || SelfTest === '1', 'SelfTest must be 1');
const root = SelfTest ? freshEvidence('BuildRoot', ['--build-root', BuildRoot]) : evidenceRoot(BuildRoot);
const get = name => path.join(root, name);

function correlate(latency, callbacks, window, thread) {
    assert(latency.length === 15 && callbacks.length === 30, 'Incomplete input/callback set');
    const records = [...callbacks].sort((a, b) => a.slot - b.slot);
    assert.equal(new Set(records.map(row => row.slot)).size, 30, 'Repeated reservation');
    const output = [];
    for (let index = 0; index < latency.length; ++index) {
        const { operation, start, stop, frequency } = latency[index];
        const [down, up] = records.slice(index * 2, index * 2 + 2);
        assert(start <= stop && frequency > 0n, 'Invalid input interval');
        for (const row of [down, up]) {
            assert(row.window === window && row.thread === thread && row.normal && row.accepted &&
                row.frequency === frequency && row.returned >= row.entered, 'Wrong native callback identity/state/clock');
            assert(row.phase_count === 1 && row.phase_entered >= row.entered && row.phase_returned >= row.phase_entered &&
                row.phase_returned <= row.returned, 'Ambiguous or unordered dispatch phase');
        }
        const expectedDown = index < 12 ? 516 : 513;
        assert(operation === BigInt(index) && down.message === expectedDown && up.message === expectedDown + 1 &&
            down.entered <= up.entered && down.entered + 1n >= start && stop + 1n >= down.entered, 'Wrong input-to-callback pairing');
        const last = down.returned > up.returned ? down.returned : up.returned;
        const microseconds = ticks => Number(ticks) * 1000000 / Number(frequency);
        const result = {
            operation: index, kind: index < 12 ? 'flag' : 'reveal', window, thread, frequency: Number(frequency),
            entryDelayUs: microseconds(down.entered - start), downCallbackUs: microseconds(down.returned - down.entered),
            upCallbackUs: microseconds(up.returned - up.entered), callbackSpanUs: microseconds(last - down.entered),
            betweenCallbacksUs: microseconds(up.entered - down.returned), observationAfterReturnUs: microseconds(stop - last),
            totalUs: microseconds(stop - start), nested: up.entered < down.returned
        };
        for (const [name, row] of [['down', down], ['up', up]]) {
            result[name + 'PreUs'] = microseconds(row.phase_entered - row.entered);
            result[name + 'DispatchUs'] = microseconds(row.phase_returned - row.phase_entered);
            result[name + 'PostUs'] = microseconds(row.returned - row.phase_returned);
        }
        output.push(result);
    }
    return output;
}

const callback = /^callback-cost slot=(\d+) window=([0-9a-f]{8}) message=(\d+) thread=(\d+) entered=(\d+) returned=(\d+) accepted=(\d+) normal=(\d+) result=(-?\d+) error=(\d+) frequency=(\d+) phase-entered=(\d+) phase-returned=(\d+) phase-count=(\d+)\r?$/gim;
function parseCallback(match) {
    const [, slot, window, message, thread, entered, returned, accepted, normal, result, error,
        frequency, phase_entered, phase_returned, phase_count] = match;
    return { slot: Number(slot), window: window.toLowerCase(), message: Number(message), thread: Number(thread),
        entered: BigInt(entered), returned: BigInt(returned), accepted: Number(accepted), normal: Number(normal),
        result: BigInt(result), error: Number(error), frequency: BigInt(frequency),
        phase_entered: BigInt(phase_entered), phase_returned: BigInt(phase_returned), phase_count: Number(phase_count) };
}

function summarize() {
    assert.equal(readObservation(get('measurement/exit.txt')).trim(), '0', 'Incomplete actual callback measurement');
    const rows = [];
    const captured = [];
    const summaries = [];
    for (const environment of ['normal', 'normal-sampled', 'private']) {
        const ready = readObservation(get('measurement/' + environment + '/mine.ready'));
        const window = /\bwindow=([0-9a-f]+)/i.exec(ready)?.[1].toLowerCase().padStart(8, '0');
        const thread = Number(/\bcallback-thread=(\d+)/.exec(ready)?.[1]);
        assert(window && thread, 'Missing actual HWND/native-thread observation');
        const latency = numericCsv(get('measurement/' + environment + '/latency.csv'), ['operation', 'start', 'stop', 'frequency']);
        const content = readObservation(get('measurement/' + environment + '-game.stdout.txt'));
        for (const match of content.matchAll(/^callback-open operation=(\d+) microseconds=(\d+) start-qpc=(\d+) stop-qpc=(\d+) frequency=(\d+)\r?$/gm)) {
            latency.push({ operation: 12n + BigInt(match[1]), start: BigInt(match[3]), stop: BigInt(match[4]), frequency: BigInt(match[5]) });
        }
        const records = [...content.matchAll(callback)].map(parseCallback);
        const environmentRows = correlate(latency, records, window, thread).map(row => ({ ...row, environment }));
        captured.push({ environment, records });
        rows.push(...environmentRows);
        for (const kind of ['flag', 'reveal']) {
            const sample = environmentRows.filter(row => row.kind === kind);
            const report = { environment, kind, operations: sample.length,
                negativeObservationLags: sample.filter(row => row.observationAfterReturnUs < 0).length,
                nested: sample.filter(row => row.nested).length };
            for (const metric of ['entryDelayUs', 'downCallbackUs', 'upCallbackUs', 'callbackSpanUs', 'observationAfterReturnUs',
                'totalUs', 'downPreUs', 'downDispatchUs', 'downPostUs', 'upPreUs', 'upDispatchUs', 'upPostUs']) {
                const sorted = sample.map(row => row[metric]).sort((a, b) => a - b);
                const mid = Math.floor(sorted.length / 2);
                report[metric + 'Median'] = sorted.length % 2 ? sorted[mid] : (sorted[mid - 1] + sorted[mid]) / 2;
                report[metric + 'Max'] = sorted.at(-1);
            }
            summaries.push(report);
        }
    }
    for (const { environment, records } of captured) writeObservationCsv(get('measurement/' + environment + '/callbacks.csv'), records);
    writeObservationCsv(get('correlated.csv'), rows);
    writeJson(get('summary.json'), summaries);
    fs.writeFileSync(get('limits.txt'), 'Inclusive callback wall time for posted input. Retains signed lag and one QPC tick of ordering uncertainty.\n');
}

function selfTest() {
    const base = 9007199254741000n;
    const window = '00123456';
    const thread = 123;
    const frequency = 10000000n;
    const latency = Array.from({ length: 15 }, (_, index) => ({
        operation: BigInt(index), start: base + BigInt(index * 100), stop: base + BigInt(index * 100 + 50), frequency
    }));
    const callbacks = latency.flatMap(({ start }, index) => [0, 1].map(up => {
        const entered = start + BigInt(10 + 10 * up);
        const returned = start + BigInt(60 - 20 * up);
        return { slot: 2 * index + up, window, thread, frequency, message: (index < 12 ? 516 : 513) + up, entered, returned,
            normal: 1, accepted: 1, phase_count: 1, phase_entered: entered + 2n, phase_returned: returned - 2n };
    }));
    const positive = correlate(latency, callbacks, window, thread);
    assert(positive.length === 15 && positive[0].nested && positive[0].observationAfterReturnUs === -1, 'Nested/signed control failed');
    const negatives = {
        thread: rows => { rows[0].thread = 124; },
        window: rows => { rows[0].window = '00123457'; },
        message: rows => { rows[0].message = 517; },
        clock: rows => { rows[0].frequency = 1n; },
        ordering: rows => { rows[0].entered = 1n; },
        missing: rows => { rows.pop(); },
        duplicate: rows => { rows[1].slot = 0; },
        'phase-order': rows => { rows[0].phase_returned = rows[0].phase_entered - 1n; },
        'phase-count': rows => { rows[0].phase_count = 2; },
        'phase-outside': rows => { rows[0].phase_entered = rows[0].entered - 1n; }
    };
    for (const [name, mutate] of Object.entries(negatives)) {
        const rows = callbacks.map(item => ({ ...item }));
        mutate(rows);
        assert.throws(() => correlate(latency, rows, window, thread), { name: 'AssertionError' }, 'Missed negative: ' + name);
    }
    fs.writeFileSync(get('result.txt'), 'CALLBACK_COST_PARSER positive=15 signed_negative_lag=1 nested=1 rejected=10\n');
    fs.writeFileSync(get('exit.txt'), '0\n');
}

try {
    if (SelfTest) selfTest();
    else summarize();
} catch (error) {
    fs.writeFileSync(get('summary-failure.txt'), error.stack + '\n');
    throw error;
}
