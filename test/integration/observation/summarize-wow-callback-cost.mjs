import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, writeJson } from '../../support/fixture-process.mjs';
import { evidenceRoot, numericCsv, readObservation, writeObservationCsv } from './performance-evidence.mjs';

import { correlateWowCallbacks } from '../../support/wow-callback-correlation.mjs';

const { BuildRoot } = fixtureOptions(['BuildRoot']);
const root = evidenceRoot(BuildRoot);
const get = name => path.join(root, name);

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
        const environmentRows = correlateWowCallbacks(latency, records, window, thread).map(row => ({ ...row, environment }));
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

try {
    summarize();
} catch (error) {
    fs.writeFileSync(get('summary-failure.txt'), error.stack + '\n');
    throw error;
}
