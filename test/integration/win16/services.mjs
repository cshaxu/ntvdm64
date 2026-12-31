import { win16Image } from './images.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

// Winsock reports each checkpoint before yielding. Never accept a partial
// record or an earlier checkpoint as evidence of successful teardown.
function finalRecord(file, signature, count) {
    const bytes = fs.readFileSync(file);
    const size = 4 + count * 2;
    assert(bytes.length >= size && bytes.length % size === 0, file);
    for (let pos = 0; pos < bytes.length; pos += size)
        assert.equal(bytes.toString('ascii', pos, pos + 4), signature, file);
    return Array.from({length: count}, (_, i) => bytes.readUInt16LE(bytes.length - size + 4 + 2 * i));
}

const probe = name => win16Image(name + '.EXE');

export async function toolHelp(run, bin) {
    const help = await run('toolhelp', {
        'THPROBE.EXE': probe('THPROBE'), 'TOOLHELP.DLL': path.join(bin, 'TOOLHELP.DLL')
    }, 'THPROBE.EXE');
    const result = help.file('RESULT.BIN');
    assert.equal(fs.statSync(result).size, 18);
    assert.deepEqual(finalRecord(result, 'THP1', 7).slice(2), [1, 0, 1, 0, 0]);
}

export async function winsock(run) {
    const sync = await run('blocking', {'WSKPROBE.EXE': probe('WSKPROBE')}, 'WSKPROBE.EXE');
    const [stage, errors, startup, calls, cancelled, code, selected, restored, closed, freed, cleaned, task] =
        finalRecord(sync.file('WSKPROBE.BIN'), 'WSK1', 12);
    assert.deepEqual([stage, errors, startup, cancelled, code, selected], [2, 0, 0, 1, 10004, 0]);
    assert(calls && restored && closed && freed && cleaned && task);

    // Keep a distinct task for each exit disposition, sharing the WOW VM.
    for (const [label, image] of [['wsdone', 'Completion'], ['wscancel', 'Cancel'], ['wsloss', 'TaskLoss'],
        ['wsselect', 'AsyncSelect'], ['wssloss', 'AsyncSelectTaskLoss']]) {
        const {file} = await run(label, {'WSKASYNC.EXE': probe(image)}, 'WSKASYNC.EXE');
        const [phase, failures, status, owner, completion, released, cancel, select, disabled, shut] =
            finalRecord(file('WSKASYNC.BIN'), 'WSA1', 10);
        const stamp = image + ' ' + [phase, failures, status, owner, completion, released, cancel, select, disabled, shut].join(',');
        const loss = image.endsWith('Loss');
        const cancelled = image === 'Cancel';
        assert.deepEqual([phase, failures, status, completion], [loss ? 3 : 2, 0, 0, Number(!loss && !cancelled)], stamp);
        if (image.startsWith('AsyncSelect')) {
            assert(select && (loss ? !disabled && !shut : disabled && shut), stamp);
        } else {
            assert(owner && Boolean(released) === !loss && cancel === Number(cancelled), stamp);
        }
    }
}
