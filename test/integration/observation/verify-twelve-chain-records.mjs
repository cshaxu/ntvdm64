import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

function parseSnapshot(lines) {
    const epoch = /^EPOCH (\d+)$/.exec(lines[0])?.[1];
    assert(epoch !== undefined, 'Missing service epoch');
    const records = lines.slice(1).map(line => {
        const row = /^RECORD (\d+) (\d+) (\d+) (\d+) (\d+) (.+)$/.exec(line);
        assert(row, 'Invalid snapshot row: ' + line);
        const [sequence, task, kind, state, depth] = row.slice(1, 6).map(Number);
        return { sequence, task, kind, state, depth, image: row[6] };
    });
    return { epoch, records };
}

const layouts = { historical: { dos: 1, native: [4] }, current: { dos: 0, native: [2, 3], emptyAllowed: true } };

function assertFinalSnapshot(lines, expectedEpoch, layout = layouts.historical) {
    if (layout.emptyAllowed && lines.length === 1 && lines[0] === '') return;
    const { epoch, records } = parseSnapshot(lines);
    assert.equal(epoch, expectedEpoch, 'Broker restarted before completion');
    for (const { task, kind, state, depth, image } of records) {
        if (kind === layout.dos) assert(depth === 0 && state !== 1 && state !== 2, 'Unfinished original DOS record');
        if (layout.native.includes(kind)) assert(task === 0 && state === 8 && depth === 0 && image === '<EMPTY>', 'Native worker is not empty/ready');
    }
}

assertFinalSnapshot(['EPOCH 123'], '123');
assertFinalSnapshot(['EPOCH 123', 'RECORD 5 0 1 8 0 <EMPTY>', 'RECORD 6 0 4 8 0 <EMPTY>'], '123');
assert.throws(() => assertFinalSnapshot([], '123'));
assert.throws(() => assertFinalSnapshot(['EPOCH 124'], '123'));
for (const record of ['RECORD 5 0 1 1 0 COMMAND.COM', 'RECORD 5 0 1 2 1 COMMAND.COM', 'RECORD 5 0 1 8 1 COMMAND.COM',
    'RECORD 6 0 4 2 1 cmd.exe', 'RECORD 6 0 4 8 1 <EMPTY>', 'RECORD 6 1 4 8 0 <EMPTY>', 'INVALID']) {
    assert.throws(() => assertFinalSnapshot(['EPOCH 123', record], '123'));
}

assertFinalSnapshot([''], '123', layouts.current);
assertFinalSnapshot(['EPOCH 123', 'RECORD 5 0 0 8 0 <EMPTY>', 'RECORD 6 0 2 8 0 <EMPTY>'], '123', layouts.current);
assert.throws(() => assertFinalSnapshot(['EPOCH 123', 'RECORD 5 1 0 2 1 COMMAND.COM'], '123', layouts.current));

const { EvidenceRoot, Layout = 'historical' } = fixtureOptions(['EvidenceRoot'], ['Layout']);
assert(Object.hasOwn(layouts, Layout), 'Unknown worker record layout');
const layout = layouts[Layout];
const read = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
const readLines = file => read(file).replace(/\r?\n$/, '').split(/\r?\n/);
const summary = JSON.parse(read(path.join(EvidenceRoot, 'summary.json')));
const cases = Array.isArray(summary) ? summary : [summary];
assert(cases.length, 'Missing chain evidence');
const countDos = kinds => [...kinds].filter(kind => kind === 'D').length;
for (const { Case, EventsPath } of cases) {
    assert(/^[DW]{3}-[DW]{3}$/.test(Case), 'Invalid chain case: ' + Case);
    const [firstKinds, secondKinds] = Case.split('-');
    const kinds = 'GGG' + firstKinds + 'GGG' + secondKinds;
    const events = EventsPath || path.join(EvidenceRoot, Case + '.events.txt');
    const sequences = [];
    let epoch;
    for (let stage = 4; stage <= 12; ++stage) {
        if (kinds[stage - 1] !== 'D') continue;
        const group = stage <= 6 ? 0 : 1;
        const depth = countDos(kinds.slice(group === 0 ? 3 : 9, stage));
        let task;
        for (const phase of ['ENTER', 'RETURN']) {
            const file = events + '.records-' + stage + '-' + phase;
            const snapshot = parseSnapshot(readLines(file));
            epoch ??= snapshot.epoch;
            assert.equal(snapshot.epoch, epoch, 'Broker restarted during chain');
            const active = snapshot.records.filter(row => row.kind === layout.dos && row.depth > 0);
            if (sequences[group] === undefined) {
                const opened = active.filter(row => !sequences.includes(row.sequence));
                assert.equal(opened.length, 1, 'Cannot identify newly entered character group worker');
                sequences[group] = opened[0].sequence;
            }
            const rows = active.filter(row => row.sequence === sequences[group]);
            assert.equal(rows.length, 1, 'Missing active original DOS record: ' + file);
            const [current] = rows;
            assert(current.depth === depth && current.state === 2 && /\\COMMAND\.COM$/i.test(current.image),
                'Original DOS record depth/state/image mismatch: ' + file);
            if (phase === 'ENTER') task = current.task;
            else assert.equal(current.task, task, 'Parent DOS task identity not restored');
            if (group === 1) {
                const prior = active.filter(row => row.sequence === sequences[0]);
                assert(prior.length === 1 && prior[0].depth === countDos(firstKinds) && prior[0].state === 2,
                    'First group original DOS stack lost while second group executes');
            }
        }
    }
    assert(sequences[0] !== undefined && sequences[1] !== undefined && sequences[0] !== sequences[1],
        'Missing separate original DOS worker identities');
    assertFinalSnapshot(readLines(events + '.records-1-RETURN'), epoch, layout);
    console.log('PASS ' + Case + ' original DOS identities, nested return, retained first-group stack and empty final DOS/native records');
}
