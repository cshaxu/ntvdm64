import path from 'node:path';

const cached = path.resolve(import.meta.dirname, '../../assets/toolchains/headless-run/v2.0.0/headless-run.exe');
export function headlessRun(file, args, timeout) {
    return {
        executable: path.resolve(process.env.NTVDM_HEADLESS_RUN || cached),
        args: ['--tray=false', ...(timeout === null ? [] : ['--timeout', timeout + 'ms']), '--', file, ...args]
    };
}
