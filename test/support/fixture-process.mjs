import { execFile, spawn, spawnSync } from 'node:child_process';
import { promisify } from 'node:util';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));

export function fixtureOptions(required, optional = [], args = process.argv.slice(2)) {
    const result = {};
    for (let index = 0; index < args.length; index += 2) {
        const argument = args[index].toLowerCase();
        const key = [...required, ...optional].find(name => {
            const long = name.replace(/[A-Z]/g, (letter, offset) => (offset ? '-' : '') + letter.toLowerCase());
            return argument === '-' + name.toLowerCase() || argument === '--' + long;
        });
        if (!key || !args[index + 1] || Object.hasOwn(result, key)) throw new Error('Invalid fixture option: ' + args[index]);
        result[key] = args[index + 1];
    }
    for (const key of required) if (!Object.hasOwn(result, key)) throw new Error('Missing required fixture option: ' + key);
    return result;
}

export function freshEvidence(option, argument = process.argv.slice(2)) {
    const [name, destination] = argument;
    const dashName = option.replace(/[A-Z]/g, (letter, index) => (index ? '-' : '') + letter.toLowerCase());
    if (argument.length !== 2 || !destination || !['-' + option.toLowerCase(), '--' + dashName].includes(name.toLowerCase())) {
        throw new Error('Expected --' + dashName + ' <fresh build directory>');
    }
    const target = buildOwnedPath(destination);
    fs.mkdirSync(target);
    return target;
}

export function buildOwnedPath(destination) {
    const build = fs.realpathSync(path.join(repo, 'build'));
    const requested = path.resolve(destination);
    const lexical = path.relative(path.join(repo, 'build'), requested);
    const leaf = path.basename(requested);
    const target = path.join(fs.realpathSync(path.dirname(requested)), leaf);
    const relative = path.relative(build, target);
    const allowed = value => value && !path.isAbsolute(value) && value.split(path.sep).every(part =>
        !['..', '.ninja', '.ccache', '.tools'].includes(part.toLowerCase()));
    if (!allowed(lexical) || !allowed(relative) || /[ .]$/.test(leaf)) throw new Error('Fresh disposable build evidence required');
    return target;
}

export function hashFile(file) {
    return createHash('sha256').update(fs.readFileSync(file)).digest('hex').toUpperCase();
}

export function writeJson(file, data) {
    fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n');
}

export function cmdLine(script, args) {
    const quote = value => {
        if (/["%\r\n]/.test(value)) throw new Error('Unsupported CMD argument spelling');
        return '"' + value + '"';
    };
    return ['"', [script, ...args].map(quote).join(' '), '"'].join('');
}

// Keep the toolchain in the calling test process. Only builds receive it.
// cmd /u preserves non-ASCII paths. Never put the environment in receipts.
const toolchains = new Map();
export async function buildEnvironment(arch) {
    if (arch !== 'x86' && arch !== 'x64') throw Error('Invalid MSVC architecture');
    const setup = process.env.NTVDM_VSDEVCMD ||
        'C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\Tools\\VsDevCmd.bat';
    const key = arch + ':' + setup;
    if (!toolchains.has(key)) {
        const script = path.join(repo, 'tools/build/msvc.cmd');
        const command = 'call ' + cmdLine(script, [arch, setup]).slice(1, -1) + ' >nul && set';
        toolchains.set(key, promisify(execFile)(process.env.ComSpec || 'cmd.exe',
            ['/d', '/u', '/v:off', '/c', command], {
                cwd: repo, encoding: 'utf16le', windowsVerbatimArguments: true,
                windowsHide: true, timeout: 120000
            }).then(({ stdout }) => {
                const env = {};
                for (const row of stdout.split('\r\n')) {
                    const i = row.indexOf('=');
                    if (i > 0) env[row.slice(0, i)] = row.slice(i + 1);
                }
                if (env.VSCMD_ARG_TGT_ARCH !== arch || !env.NTVDM_ACTIVE_VS)
                    throw Error('MSVC setup did not select ' + arch);
                return env;
            }));
    }
    return toolchains.get(key);
}

// A developer environment is process-local. Prepare the two independent
// environments together without running two writers on any Ninja tree.
export async function prepareBuildEnvironments(architectures) {
    const results = await Promise.allSettled([...new Set(architectures)].map(buildEnvironment));
    const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
    if (errors.length) throw new AggregateError(errors, 'MSVC setup failed');
}

export async function buildFixture(args, options) {
    return runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/build-fixtures.cmd'), args)],
        { env: await buildEnvironment(args[0]), ...options, windowsVerbatimArguments: true, timeout: 300000 });
}

export async function runOwned(file, args, {
    stdin, stdout, stderr, overwrite = false, timeout = 60000, cwd = repo, windowsVerbatimArguments = false, env = process.env, signal, onSpawn
}) {
    signal?.throwIfAborted();
    const started = new Date().toISOString();
    const flags = overwrite ? 'w' : 'wx';
    const output = fs.openSync(stdout, flags);
    let errorOutput;
    let input;
    let child;
    try {
        if (stderr !== undefined) errorOutput = fs.openSync(stderr, flags);
        if (stdin !== undefined) input = fs.openSync(stdin, 'r');
        child = spawn(file, args, {
            cwd, env, windowsHide: true, windowsVerbatimArguments,
            stdio: [input ?? 'ignore', output, errorOutput ?? output]
        });
    } finally {
        if (input !== undefined) fs.closeSync(input);
        fs.closeSync(output);
        if (errorOutput !== undefined) fs.closeSync(errorOutput);
    }
    return new Promise((resolve, reject) => {
        let failure;
        const stop = error => {
            if (child.exitCode !== null || child.signalCode !== null || !child.pid) return;
            failure = error;
            const stop = spawnSync('taskkill.exe', ['/pid', String(child.pid), '/t', '/f'], { windowsHide: true, timeout: 10000 });
            if (stop.status !== 0 && child.exitCode === null) child.kill();
        };
        const timer = setTimeout(() => stop(new Error('Owned process deadline: ' + file)), timeout);
        const cancel = () => stop(signal.reason);
        signal?.addEventListener('abort', cancel, { once: true });
        const clear = () => {
            clearTimeout(timer);
            signal?.removeEventListener('abort', cancel);
        };
        if (onSpawn) child.once('spawn', () => {
            try { onSpawn(child.pid); } catch (error) { stop(error); }
        });
        child.once('error', error => {
            clear();
            reject(error);
        });
        child.once('close', (exit, exitSignal) => {
            clear();
            if (failure || exitSignal || exit === null) {
                reject(failure ?? new Error('Owned process interrupted: ' + file));
                return;
            }
            resolve({ pid: child.pid, exit, started, finished: new Date().toISOString() });
        });
    });
}
