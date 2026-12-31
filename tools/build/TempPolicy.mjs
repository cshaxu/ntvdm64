import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';

const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));
const ini = path.join(repo, 'test.ini');
assert(fs.lstatSync(ini).isFile(), 'Expected a regular test.ini');
const identify = text => createHash('sha256').update(repo.replaceAll('\\','/') + '\n' + text).digest('hex');
const inherited = process.env.NTVDM_TEST_POLICY?.replaceAll('|','\n');
// Nested checkouts and direct invocations must resolve their own policy.
const policy = inherited && identify(inherited) === process.env.NTVDM_TEMP_SCOPE
    ? inherited : fs.readFileSync(ini, 'utf8').replaceAll('\r\n','\n').replaceAll('\\','/');
const [storage, cold, hot, ...extra] = policy.replace(/\n$/, '').split('\n\n');
const fields = /^\[temp\]\nPath=([A-Za-z]:\/[^\n]+)\nMaxMB=([1-9]\d*)$/.exec(storage);
assert(!extra.length, 'Unexpected test.ini section');
function limits(section, raw) {
    const [header, ...rows] = (raw ?? '').split('\n');
    const keys = ['Base', 'L0', 'L1', 'L2', 'L3', 'L4', 'L5'];
    assert(header === '[' + section + ']' && rows.length === keys.length, 'Invalid test.ini ' + section);
    return Object.fromEntries(keys.map((key, i) => {
        const value = rows[i].slice(key.length + 1);
        assert(rows[i].startsWith(key + '=') && /^[1-9]\d{0,8}$/.test(value), 'Invalid test.ini ' + section + '.' + key);
        return [key === 'Base' ? 'base' : key, Number(value) * 1000];
    }));
}
export const budgets = {cold: limits('cold', cold), hot: limits('hot', hot)};
assert(fields && Number.isSafeInteger(Number(fields[2])*1000000), 'Invalid test.ini');
export const stamp = identify(policy);
export const shortScratch = fields[1];
const root = path.resolve(shortScratch);
const relative = path.relative(repo, root);
assert((path.isAbsolute(relative) || relative === '..' || relative.startsWith('..' + path.sep)) &&
    shortScratch.slice(3).split('/').every(part => part && !/[<>:"|?*;%\x00-\x1f]|[. ]$|^(?:con|nul|aux|prn|com[0-9]|lpt[0-9])(?:\.|$)/i.test(part)), 'Invalid test.ini Path');
export const workRoot = repo.toLowerCase().startsWith(root.toLowerCase() + path.sep) ?
    path.join(repo, 'scratch') : root;
