import { execFile, spawn, spawnSync } from 'node:child_process';
import { deflateRawSync, inflateRawSync } from 'node:zlib';
import { promisify } from 'node:util';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildOwnedPath, checkedPath, withScratchDirectory } from './output-path.mjs';
export { buildOwnedPath, withScratchDirectory, scratchDirectory, shortRoot, shortScratch } from './output-path.mjs';

export const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));

// Direct Node probes and explicit logon environments can bypass the CMD entry.
const scratch = checkedPath(path.join(repo, 'build/current'), { mkdir: true });
function tempPaths(env) {
    const candidate = env.TMP || env.TEMP || env.TMPDIR;
    let dir = scratch;
    if (candidate && candidate !== scratch && path.isAbsolute(candidate)) {
        try {
            const local = checkedPath(candidate);
            if (fs.statSync(local, { throwIfNoEntry: false })?.isDirectory()) dir = local;
        } catch (error) {
            if (error.code !== 'ERR_ASSERTION') throw error;
        }
    }
    return { TMP: dir, TEMP: dir, TMPDIR: dir };
}
Object.assign(process.env, tempPaths(process.env));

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
        if (['OutputRoot', 'LogRoot', 'WorkRoot', 'BuildRoot', 'RunRoot', 'TempRoot', 'Out'].includes(key))
            checkedPath(result[key], { cache: true });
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

export async function withEvidence(name, destination, run) {
    return destination ? run(freshEvidence('OutputRoot', ['--output-root', destination]))
        : withScratchDirectory(name, run);
}

export function hashFile(file) {
    return hashBytes(fs.readFileSync(file));
}

export function hashBytes(bytes) {
    return createHash('sha256').update(bytes).digest('hex').toUpperCase();
}

export function writeJson(file, data) {
    fs.writeFileSync(checkedPath(file, { cache: true }), JSON.stringify(data, null, 2) + '\n');
}

export function cmdLine(script, args) {
    const quote = value => {
        if (/["%\r\n]/.test(value)) throw new Error('Unsupported CMD argument spelling');
        return '"' + value + '"';
    };
    return ['"', [script, ...args].map(quote).join(' '), '"'].join('');
}

// Only build commands receive active compiler variables. Supervised Node
// children consume the run-local delta before loading their entry point.
// cmd /u preserves non-ASCII paths. Never put the environment in receipts.
const toolchains = new Map();
const inherited = process.env.NTVDM_TEST_TOOLCHAINS;
delete process.env.NTVDM_TEST_TOOLCHAINS;

function setupScript() {
    return process.env.NTVDM_VSDEVCMD ||
        'C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\Tools\\VsDevCmd.bat';
}

function setupKey(setup = setupScript()) {
    const { PATH, INCLUDE, LIB, LIBPATH, VCToolsInstallDir, WindowsSdkDir, NTVDM_CMAKE_BIN } = process.env;
    return createHash('sha256').update(JSON.stringify([path.resolve(setup).toLowerCase(), fs.statSync(setup).mtimeMs,
        PATH, INCLUDE, LIB, LIBPATH, VCToolsInstallDir, WindowsSdkDir, NTVDM_CMAKE_BIN])).digest('hex');
}

if (inherited) {
    const { key, changes } = JSON.parse(inflateRawSync(Buffer.from(inherited, 'base64')).toString());
    if (key === setupKey()) {
        for (const [arch, delta] of changes) {
            const env = { ...process.env };
            for (const [name, value] of delta) {
                if (value === null) delete env[name];
                else env[name] = value;
            }
            if (env.VSCMD_ARG_TGT_ARCH !== arch || env.VSCMD_ARG_HOST_ARCH !== 'x64' ||
                path.relative(env.NTVDM_ACTIVE_VS, path.resolve(setupScript()))) throw Error('Invalid inherited MSVC selection');
            toolchains.set(arch + ':' + key, Promise.resolve(env));
        }
    }
}

export async function buildRunnerOptions() {
    const architectures = ['x86', 'x64'];
    await prepareBuildEnvironments(architectures);
    const changes = [];
    for (const arch of architectures) {
        const env = await buildEnvironment(arch);
        const delta = Object.entries(env).filter(([name, value]) => process.env[name] !== value);
        const keys = new Set(Object.keys(env).map(name => name.toUpperCase()));
        for (const name of Object.keys(process.env)) {
            if (!keys.has(name.toUpperCase())) delta.push([name, null]);
        }
        changes.push([arch, delta]);
    }
    const data = deflateRawSync(JSON.stringify({ key: setupKey(), changes })).toString('base64');
    return { args: ['--import', import.meta.url], env: { NTVDM_TEST_TOOLCHAINS: data } };
}

export async function buildEnvironment(arch, setup = setupScript()) {
    if (arch !== 'x86' && arch !== 'x64') throw Error('Invalid MSVC architecture');
    const key = arch + ':' + setupKey(setup);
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

// Only initialize toolchains concurrently. Graph writers still run in order.
export async function prepareBuildEnvironments(architectures) {
    const results = await Promise.allSettled([...new Set(architectures)].map(arch => buildEnvironment(arch)));
    const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
    if (errors.length) throw new AggregateError(errors, 'MSVC setup failed');
}

// A consumer may reuse only the matching files from this delivery's completed build.
const shared = new Map([
    ['x64/guest-tree-copy', ['../build-tools/guest-tree-copy.exe']],
    ['x64/logon-environment', ['logon-environment.exe']],
    ['x64/audio-output-observer', ['audio-output-observer.exe']],
    ['x86/guest-video-int10', ['guest-probes/video-int10/VIDTST.COM']],
    ['x86/guest-api', ['guest-probes/api/CTLPROBE.EXE']],
    ['x86/win16-shell-probes', ['MEDPROBE.EXE', 'SBAUDIO.COM', 'CLIPREJ-49153.EXE',
        'CLIPREJ-49154.EXE', 'CLIPREJ-49153-ole.EXE', 'CLIPREJ-49154-ole.EXE'].map(name => 'guest-probes/shell/' + name)]
]);

export function fixtureReceipt(arch, target, result) {
    const files = shared.get(arch + '/' + target);
    if (!files) return;
    if (result.exit !== 0) throw Error('Failed fixture graph: ' + arch);
    const root = path.join(repo, 'build/.ninja/fixtures-' + arch);
    return { ...result, hashes: files.map(file => hashFile(path.join(root, file))) };
}

export function verifyFixtureReceipt(key, prior, current) {
    if (JSON.stringify(current.hashes) !== JSON.stringify(prior.hashes))
        throw Error('Prepared fixture changed: ' + key);
    return { ...prior, reused: key };
}

const prepared = JSON.parse(process.env.NTVDM_TEST_FIXTURES ?? '{}');
delete process.env.NTVDM_TEST_FIXTURES;

export async function buildFixture(args, options) {
    const key = args.join('/');
    const prior = args.length === 2 && shared.has(key) && prepared[key];
    if (prior) {
        const current = fixtureReceipt(args[0], args[1], prior);
        const receipt = verifyFixtureReceipt(key, prior, current);
        fs.writeFileSync(checkedPath(options.stdout), JSON.stringify(receipt) + '\n', { flag: 'wx' });
        return receipt;
    }
    return runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/build-fixtures.cmd'), args)],
        { env: await buildEnvironment(args[0]), ...options, windowsVerbatimArguments: true, timeout: 300000 });
}

export async function runOwned(file, args, {
    stdin, stdout, stderr, overwrite = false, timeout = 60000, cwd = repo, windowsVerbatimArguments = false, env = process.env, signal, onSpawn
}) {
    signal?.throwIfAborted();
    // Select only the observed root launch, never rewrite nested command tails.
    const leaf = path.basename(file).toLowerCase();
    const instance = '--id=' + process.pid;
    if (leaf === 'console-startup-observer.exe' && args.length >= 4 &&
        !args[0].startsWith('--') && !args.includes('--observe-run16-id')) {
        const child = path.basename(args[0]).toLowerCase();
        if (child === 'run16.exe' && !args[3].startsWith('--id=')) {
            const at = args.at(-1) === '--observer-own-job' ? args.length - 1 : args.length;
            args = [...args.slice(0, at), '--observe-run16-id', String(process.pid), ...args.slice(at)];
        }
        if (child === 'cmd.exe' && args[5]?.toLowerCase() === 'call' &&
            /[\\/]run16\.exe$/i.test(args[6]) && !args[7]?.startsWith('--id='))
            args = [...args.slice(0, 7), instance, ...args.slice(7)];
    }
    if (leaf === 'monitor-rpc-test.exe' && !args.at(-1)?.startsWith('--id=')) args = [...args, instance];
    if (['run16.exe', 'ntmon.exe', 'ntsrv.exe'].includes(leaf) && !args[0]?.startsWith('--id='))
        args = [instance, ...args];
    // Pass the inactive handoff through nested test runners only. Keep
    // explicit environments, native observers and guest processes untouched.
    if (inherited && file === process.execPath && env === process.env && args[0]?.endsWith('.mjs') &&
        path.resolve(args[0]).startsWith(path.join(repo, 'test') + path.sep)) {
        args = ['--import', import.meta.url, ...args];
        env = { ...env, NTVDM_TEST_TOOLCHAINS: inherited };
    }
    const started = new Date().toISOString();
    const flags = overwrite ? 'w' : 'wx';
    checkedPath(stdout, { cache: true });
    if (stderr !== undefined) checkedPath(stderr, { cache: true });
    const output = fs.openSync(stdout, flags);
    let errorOutput;
    let input;
    let child;
    try {
        if (stderr !== undefined) errorOutput = fs.openSync(stderr, flags);
        if (stdin !== undefined) input = fs.openSync(stdin, 'r');
        if (env.TMP !== scratch || env.TEMP !== scratch || env.TMPDIR !== scratch)
            env = { ...env, ...tempPaths(env) };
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
