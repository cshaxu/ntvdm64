import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

const parent = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/cpu-integration/BATCH.COM');

// Append a plan to a disposable test parent. Child COM images are always unmodified.
export function prepareProbeBatch(directory, program, entries, prefix = '') {
    assert(entries.length && entries.length <= 10);
    const files = [];
    const records = entries.map(({ file, exit = 0, args = '' }, i) => {
        const name = 'P' + i + '.COM';
        const target = path.join(directory, name);
        fs.copyFileSync(file, target, fs.constants.COPYFILE_EXCL);
        files.push(target);
        // Expected AL, ASCIIZ name (16 bytes), DOS tail (length, optional " R", CR).
        const record = Buffer.alloc(21);
        assert(prefix.length + name.length < 16 && args.length <= 1);
        record[0] = exit;
        record.write(prefix + name, 1, 'ascii');
        record[17] = args ? 2 : 0;
        record.write(args ? ' ' + args + '\r' : '\r', 18, 'ascii');
        return record;
    });
    const image = path.join(directory, program);
    fs.writeFileSync(image, Buffer.concat([fs.readFileSync(parent), ...records, Buffer.from([255])]), {flag:'wx'});
    return [image, ...files];
}

export function probeScreens(screen, count) {
    let index = 0;
    const cases = screen.split(/#\d#/);
    assert.equal(cases.length, count + 1, 'Missing child output');
    for (const match of screen.matchAll(/#(\d)#/g)) assert.equal(Number(match[1]), index++);
    return cases.slice(1);
}
