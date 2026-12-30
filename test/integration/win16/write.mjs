import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { testMedia } from '../../support/test-media.mjs';

// WRITE filedefs.h and fkpdefs.h. The first formatting page follows the
// document text. Character properties omit trailing default fields.
function halfPoints(page, position) {
    for (let i = 0; i < page[127]; ++i) {
        const run = 4 + i * 6;
        if (position >= page.readUInt32LE(run)) continue;
        const offset = page.readInt16LE(run + 4);
        if (offset === -1) return 24;
        assert(offset >= 0 && offset < 123);
        const properties = 4 + offset;
        if (page[properties] < 3) return 24;
        assert(properties + 3 < 127);
        return page[properties + 3];
    }
    assert.fail('No character formatting run for saved text');
}

export async function writeDocument({probe, tool, cwd, id, pid, desktop, launcher}) {
    const log = await probe('write.log', tool('wow-write-lifecycle.exe'),
        [cwd, id, pid, desktop, launcher, path.join(testMedia('WIN31'), 'WRITE.EXE')]);
    const owners = [...log.matchAll(/^WRITE worker=(\d+) reopen=([01]) closed=1\r?$/gm)];
    assert.deepEqual(owners.map(m => m[2]), ['0', '1']);
    assert(owners.every(m => m[1] === pid && +m[1] > 0));
    const bytes = fs.readFileSync(path.join(cwd, 'JOURNEY.WRI'));
    const end = bytes.readUInt32LE(14);
    const page = Math.ceil(end / 128) * 128;
    assert(page >= 256 && page + 128 <= bytes.length);
    const text = bytes.toString('latin1', 128, end);
    assert.match(text, /Note Title/);
    assert.match(text, /Revised /);
    const formatting = bytes.subarray(page, page + 128);
    const normal = halfPoints(formatting, 128 + text.indexOf('Note'));
    const enlarged = halfPoints(formatting, 128 + text.indexOf('Title'));
    assert(enlarged > normal, 'Character > Enlarge Font did not survive reopen: ' + [normal, enlarged]);
    return log;
}
