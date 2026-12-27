import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { workRoot } from '../../test/support/output-path.mjs';

const cached = path.join(workRoot, '.tools/headless-run/v2.0.0/headless-run.exe');
const digest = 'e3758a557a20fcfce2d7555f624ba76c4e233eaac059212235c875ce23d5d0d8';

export function headlessRun(file, args, timeout) {
    const executable = path.resolve(process.env.NTVDM_HEADLESS_RUN || cached);
    if (!fs.existsSync(executable)) {
        throw Error('Install the verified tool with cmake -P tools/build/InstallHeadlessRun.cmake first');
    }
    if (!fs.lstatSync(executable).isFile() ||
        createHash('sha256').update(fs.readFileSync(executable)).digest('hex') !== digest) {
        throw Error('headless-run v2.0.0 SHA-256 mismatch');
    }
    return {
        executable,
        args: ['--tray=false', '--timeout', timeout + 'ms', '--', file, ...args]
    };
}
