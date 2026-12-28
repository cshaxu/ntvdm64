import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';

const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));
const ini = path.join(repo, 'temp.ini');
assert(fs.lstatSync(ini).isFile(), 'Expected a regular temp.ini');
const policy = fs.readFileSync(ini, 'utf8').replaceAll('\r\n','\n').replaceAll('\\','/');
const fields = /^\[temp\]\nPath=([A-Za-z]:\/[^\n]+)\nMaxMB=([1-9]\d*)\n?$/.exec(policy);
assert(fields && Number.isSafeInteger(Number(fields[2])*1000000), 'Invalid temp.ini');
export const stamp = createHash('sha256').update(repo.replaceAll('\\','/') + '\n' + policy).digest('hex');
export const shortScratch = fields[1];
const root = path.resolve(shortScratch);
const relative = path.relative(repo, root);
assert((path.isAbsolute(relative) || relative === '..' || relative.startsWith('..' + path.sep)) &&
    shortScratch.slice(3).split('/').every(part => part && !/[<>:"|?*;%\x00-\x1f]|[. ]$|^(?:con|nul|aux|prn|com[0-9]|lpt[0-9])(?:\.|$)/i.test(part)), 'Invalid temp.ini Path');
export const workRoot = repo.toLowerCase().startsWith(root.toLowerCase() + path.sep) ?
    path.join(repo, 'scratch') : root;
