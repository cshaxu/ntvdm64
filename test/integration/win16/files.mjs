import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { awaitReceipt } from './receipts.mjs';
import { repo } from '../../support/fixture-process.mjs';

// Keep both directories alive on the same broker until both independent
// workers have two open searches. Separate names avoid sharing the barrier.
export async function filenames({stage, bin, application}) {
    const pending = [], folders = [];
    async function ready(work) {
        const file = path.join(work, 'READY.BIN');
        await awaitReceipt(file, 4, 20000, Promise.race(pending));
        const handles = fs.readFileSync(file);
        assert.equal(handles.length, 4, file);
        assert.notEqual(handles.readUInt16LE(0), handles.readUInt16LE(2));
    }
    let completed = false;
    const controller = new AbortController();
    try {
        for (const ext of ['COM', 'EXE']) {
            const work = path.join(stage, 'tests', 'LFN' + ext);
            fs.mkdirSync(work, { recursive: true });
            const name = 'LFNTEST.' + ext;
            const image = ext === 'COM' ? path.join(repo, 'assets/test/dos', name) : win16Image(name);
            const payload = guestPayload(work, image);
            // Prepare the peer during cold start, but never race two launchers
            // to create the same broker. Two open searches prove readiness.
            if (folders.length) await ready(folders.at(-1));
            folders.push(work);
            const job = application(bin, work, payload, 'lfn-' + ext, controller.signal);
            job.then(() => { completed = true; }, () => { completed = true; });
            pending.push(job);
        }
        await ready(folders.at(-1));
        assert(!completed, 'Concurrent search barrier lost a client');
        for (const work of folders) fs.writeFileSync(path.join(work, 'GO'), '', { flag: 'wx' });
        await Promise.race(pending);
        console.log('slot-released');
        await Promise.all(pending);
        for (const dir of folders) {
            const result = fs.readFileSync(path.join(dir, 'RESULT.BIN'));
            assert.equal(result.length, 652);
            assert.equal(result.toString('ascii', 0, 4), 'LFN1');
            assert.equal(result.readUInt16LE(4), 7);
            assert([437, 850].includes(result.readUInt16LE(650)));
            const expected = 'Long file caf\x82 renamed by guest.txt\0';
            assert.equal(result.toString('latin1', 54, 54 + expected.length), expected);
            assert(!fs.existsSync(path.join(dir, 'Long directory created by guest')));
        }
    } finally {
        controller.abort();
        await Promise.allSettled(pending);
    }
}
