import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { checkedPath, scratchDirectory } from '../support/output-path.mjs';

const [image, profile, witness] = process.argv.slice(2);
const name = path.parse(image).name;
assert(/^compat-guest-(?:search-[a-z0-9_-]+|path-(?:contracts|concurrency))$/i.test(name));
checkedPath(image, { buildOnly: true, cache: true });
const root = scratchDirectory(profile ? name + '-' + profile : name);
try {
    const args = [root];
    if (profile) args.push(profile);
    if (witness === 'ON') {
        const file = path.join(root, 'host-file.txt');
        fs.writeFileSync(file, 'Native file outside the mapped drive root\n', { flag: 'wx' });
        args.push(file);
    }
    const result = spawnSync(image, args, { stdio: 'inherit', windowsHide: true, timeout: 40000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Guest file fixture failed');
} finally {
    fs.rmSync(checkedPath(root), { recursive: true });
}
