// Maintainer entry only. No product or test build invokes this file.
import { execFileSync } from 'node:child_process';
import path from 'node:path';
import { inputs, imagePath } from './catalog.mjs';
import { refreshNative } from './host/inputs.mjs';

const root = import.meta.dirname;
const cwd = path.resolve(root, '../../..');
if (import.meta.main) for (const name of process.argv.slice(2)) {
    if (name.startsWith('host/') && Object.hasOwn(inputs, name)) { refreshNative(name); continue; }
    const file = name.toUpperCase();
    if (!Object.hasOwn(inputs, file)) throw Error('Unknown test image ' + name);
    const [source, ...args] = inputs[file];
    execFileSync('nasm', ['-f', 'bin', ...args, '-o', path.join(cwd, 'assets/test', imagePath(file)), path.join(root, source)],
        { cwd, windowsHide: true });
}
