// Maintainer entry only. No product or test build invokes this file.
import { execFileSync } from 'node:child_process';
import path from 'node:path';
import fs from 'node:fs';
import observation from './observation/inputs.mjs';
import windows from './ntvdm64-386/inputs.mjs';

const root = import.meta.dirname;
const cwd = path.resolve(root, '../../..');
export const inputs = { ...observation, ...windows };
for (const dir of ['dos', 'vdmboot']) {
    for (const name of fs.readdirSync(path.join(root, dir)).filter(name => name.endsWith('.asm')))
        inputs[name.slice(0, -4).toUpperCase() + '.COM'] = [dir + '/' + name, '-I', root + '/' + dir + '/'];
}
if (import.meta.main) for (const name of process.argv.slice(2)) {
    const file = name.toUpperCase();
    if (!Object.hasOwn(inputs, file)) throw Error('Unknown DOS test image ' + name);
    const [source, ...args] = inputs[file];
    execFileSync('nasm', ['-f', 'bin', ...args, '-o', path.join(cwd, 'assets/test', file), path.join(root, source)],
        { cwd, windowsHide: true });
}
