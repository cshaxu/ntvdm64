import { createHash } from 'node:crypto';
import { toolIdentity } from './tool-identity.mjs';
import fs from 'node:fs';
import path from 'node:path';

const cached = path.resolve(import.meta.dirname, '../../assets/toolchains/headless-run/v2.0.0/headless-run.exe');
const digest = 'e3758a557a20fcfce2d7555f624ba76c4e233eaac059212235c875ce23d5d0d8';

let verified;

export function verifiedSupervisor() {
    const executable = path.resolve(process.env.NTVDM_HEADLESS_RUN || cached);
    if (!fs.existsSync(executable)) {
        throw Error('Install the verified tool with cmake -P tools/build/InstallHeadlessRun.cmake first');
    }
    const identity = JSON.stringify(toolIdentity(executable));
    if (identity !== verified) {
        if (createHash('sha256').update(fs.readFileSync(executable)).digest('hex') !== digest)
            throw Error('headless-run v2.0.0 SHA-256 mismatch');
        verified = identity;
    }
    return { executable, digest };
}

export function supervisorArguments(file, args, timeout) {
    return ['--tray=false', '--timeout', timeout + 'ms', '--', file, ...args];
}

export function headlessRun(file, args, timeout) {
    return {
        executable: verifiedSupervisor().executable,
        args: supervisorArguments(file, args, timeout)
    };
}
