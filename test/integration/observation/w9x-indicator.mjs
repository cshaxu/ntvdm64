import fs from 'node:fs';
import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import path from 'node:path';

// Check the offline guest Run key. An installed but disabled Internat must not block shutdown.
export function startsIndicator(destination, release) {
    const hive = path.join(destination, 'SYSTEM.DAT');
    const decode = hex => Buffer.from(hex, 'hex').toString('latin1').replace(/\0+$/, '');
    for (let cursor = 0; ; ) {
        const page = execFileSync(path.join(release, 'reg.exe'), ['list', hive, String(cursor), '256'],
            { timeout: 30000, encoding: 'ascii' }).trimEnd().split(/\r?\n/);
        assert(page.shift().startsWith('HIVE\t'));
        const [marker, next] = page.pop().split('\t');
        assert.equal(marker, 'NEXT');
        for (const line of page) {
            const [, , type, key, , value] = line.split('\t');
            if (type === '1' && decode(key).toLowerCase() === 'software\\microsoft\\windows\\currentversion\\run' &&
                /^\s*"?(?:[^"]*\\)?internat\.exe"?(?:\s|$)/i.test(decode(value))) return true;
        }
        if (next === 'END') return false;
        assert(+next === cursor + page.length && +next > cursor);
        cursor = +next;
    }
}

// Check the private installation before it disappears, including timeout paths.
export function faultWitness(win, out) {
    const file = path.join(win, 'FAULTLOG.TXT');
    const read = () => fs.existsSync(file) ? fs.readFileSync(file) : Buffer.alloc(0);
    const before = read();
    return () => {
        const after = read();
        const changed = !before.equals(after);
        fs.writeFileSync(path.join(out, 'fault-check.json'), JSON.stringify({
            changed, before: before.length, after: after.length
        }));
        if (changed) fs.writeFileSync(path.join(out, 'guest-fault.log'),
            after.subarray(0, before.length).equals(before) ? after.subarray(before.length) : after);
        assert(!changed, 'Guest FAULTLOG.TXT changed, see guest-fault.log');
    };
}
