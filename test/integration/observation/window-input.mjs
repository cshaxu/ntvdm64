import assert from 'node:assert/strict';
import path from 'node:path';
import { withObserverController } from './test-input-event.mjs';

export function withWindowInput(tools, pid, desktop, run) {
    const dir = path.join(tools, 'mouse-tools');
    const args = [String(pid), desktop, path.join(dir, 'mouse-hook.dll'), '--batch'];
    const accepted = new RegExp('^frontend=' + pid + ' thread=\\d+ sink-accepted=1 ');
    return withObserverController(path.join(dir, 'probe.exe'), args, async send => {
        const totals = {commands: 0, records: 0};
        async function frame() {
            const reply = await send('--frame\n', /(?:^|\t)frame \d+$/);
            const fields = reply.split('\t');
            const status = Number(fields.pop().slice(6));
            return {status, text: fields.join('\n') + '\n'};
        }
        await run(async (kind, ...records) => {
            const response = await send([kind, ...records.flat()].join(' ') + '\n', /^(?:awaiting-window|.+\tdone)$/);
            if (response === 'awaiting-window')
                throw Object.assign(new Error('Frontend has no KVM window'), {code: 'NO_WINDOW'});
            const rows = response.split('\t');
            assert.equal(rows.pop(), 'done');
            assert.equal(rows.length, records.length);
            const fields = kind !== '--mouse' ? ['scan', 'key', 'down', 'modifiers'] : ['dx', 'dy', 'buttons'];
            for (const [index, row] of rows.entries()) {
                const prefix = kind === '--console-key' ? /^console-key-delivered=1 / : accepted;
                assert.match(row, prefix);
                assert.equal(row.replace(prefix, ''), fields.map((field, i) => field + '=' + records[index][i]).join(' '));
            }
            totals.commands++;
            totals.records += records.length;
        }, frame);
        return totals;
    });
}

// Guest requests use flat groups of four fields. Keep one acknowledgement
// per record, including any modifiers around an eight-character request.
export function windowRecords(submit) {
    return async (kind,...args) => {
        assert(args.length && args.length % 4 === 0);
        const records = Array.from({length: args.length/4}, (_, i) => args.slice(i*4,i*4+4));
        for (let i=0; i<records.length; i+=16) await submit(kind,...records.slice(i,i+16));
    };
}
