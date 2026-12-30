import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { repo } from '../../support/fixture-process.mjs';

// Keep both directories alive on the same broker until both independent
// workers have two open searches. Separate names avoid sharing the barrier.
export async function filenames({stage, bin, application}) {
    const pending = [], folders = [];
    let completed = false;
    const controller = new AbortController();
    try {
        for (const ext of ['COM', 'EXE']) {
            const work = path.join(stage, 'tests', 'LFN' + ext);
            fs.mkdirSync(work, { recursive: true });
            const name = 'LFNTEST.' + ext;
            const image = ext === 'COM' ? path.join(repo, 'assets/test/dos', name) : win16Image(name);
            folders.push(work);
            const job = application(bin, work, guestPayload(work, image), 'lfn-' + ext, controller.signal);
            job.then(() => { completed = true; }, () => { completed = true; });
            pending.push(job);
            const ready = path.join(work, 'READY.BIN');
            const end = performance.now() + 20000;
            while (fs.statSync(ready, { throwIfNoEntry: false })?.size !== 4) {
                assert(performance.now() < end, 'LFN search was not opened by ' + name);
                if (completed) await Promise.race(pending);
                assert(!completed, 'LFN search ended before both clients were ready');
                await delay(25);
            }
            const handles = fs.readFileSync(ready);
            assert.notEqual(handles.readUInt16LE(0), handles.readUInt16LE(2));
        }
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
