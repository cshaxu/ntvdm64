import { execFile, spawn, spawnSync } from './integration-process.mjs';
import { ensureDesktop } from './integration-desktop.mjs';
export { capturedTool } from './integration-process.mjs';
import { deflateRawSync, inflateRawSync } from 'node:zlib';
import { limitGates } from './gate-budget.mjs';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { current, workRoot, buildOwnedPath, checkedPath, withScratchDirectory } from './output-path.mjs';
export { current, workRoot, buildOwnedPath, withScratchDirectory, scratchDirectory, shortRoot, shortScratch } from './output-path.mjs';

export const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));

// Direct Node probes and explicit logon environments can bypass the CMD entry.
const scratch = checkedPath(current, { mkdir: true });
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

// A configured native graph records the selected compiler and resource
// compiler, not the user's environment. Reconstruct only the native tool
// search paths when those tools still match the installed defaults.
function nativeTools(arch, {setup, vc, version, sdk, kit}) {
    const tools = path.join(vc, 'Tools/MSVC', version);
    const bin = path.join(tools, 'bin/Hostx64'), sdkBin = path.join(sdk, 'bin', kit, 'x64');
    const cache = fs.readFileSync(path.join(repo, 'build/.ninja/fixtures-' + arch, 'CMakeCache.txt'), 'utf8');
    const matches = (key, file) => {
        const value = cache.match(new RegExp('^' + key + ':[A-Z]+=(.+)$', 'm'))?.[1];
        return value && !path.relative(value, file) && fs.existsSync(file);
    };
    if (!matches('CMAKE_C_COMPILER', path.join(bin, arch, 'cl.exe')) ||
        !matches('CMAKE_RC_COMPILER', path.join(sdkBin, 'rc.exe')) ||
        !process.env.PATH.split(path.delimiter).some(dir => matches('CMAKE_MAKE_PROGRAM', path.join(dir, 'ninja.exe')))) return;
    const env = {...process.env};
    const paths = [path.join(bin, arch), ...(arch === 'x86' ? [path.join(bin, 'x64')] : []), sdkBin];
    const includes = [path.join(tools, 'include'), ...['ucrt', 'um', 'shared', 'winrt', 'cppwinrt']
        .map(dir => path.join(sdk, 'Include', kit, dir))];
    const libs = [path.join(tools, 'lib', arch), ...['ucrt', 'um'].map(dir => path.join(sdk, 'Lib', kit, dir, arch))];
    if (![...paths, ...includes, ...libs].every(dir => fs.existsSync(dir))) return;
    const prepend = (key, values) => {
        const name = Object.keys(env).find(candidate => candidate.toUpperCase() === key) ?? key;
        env[name] = [...values, env[name]].filter(Boolean).join(';');
    };
    prepend('PATH', paths);
    prepend('INCLUDE', includes);
    prepend('LIB', libs);
    return {...env, VCToolsVersion: version,
        VCToolsInstallDir: tools + path.sep, WindowsSdkDir: sdk + path.sep, WindowsSDKVersion: kit + path.sep,
        VSCMD_ARG_TGT_ARCH: arch, VSCMD_ARG_HOST_ARCH: 'x64', NTVDM_ACTIVE_VS: setup};
}

async function prepareNativeTools() {
    if (process.env.NTVDM_VSDEVCMD || inherited || process.env.LIB || process.env.LIBPATH ||
        Object.keys(process.env).some(key => /^(VC_|VCTools|VCINSTALLDIR|WindowsSDK|VSCMD_ARG_|VSCMD_VER|VSINSTALLDIR)/i.test(key))) return;
    try {
        const setup = setupScript();
        const {stdout} = await execFile(path.join(process.env.SystemRoot, 'System32/reg.exe'),
            ['query', 'HKLM\\SOFTWARE\\Microsoft\\Microsoft SDKs\\Windows\\v10.0', '/reg:32', '/v', 'InstallationFolder']);
        const folder = stdout.match(/InstallationFolder\s+REG_SZ\s+(.+)/)?.[1];
        if (!folder || !path.isAbsolute(folder)) return;
        const sdk = path.resolve(folder);
        const vc = path.resolve(path.dirname(setup), '../../VC');
        const version = fs.readFileSync(path.join(vc, 'Auxiliary/Build/Microsoft.VCToolsVersion.default.txt'), 'utf8').trim();
        const kits = fs.readdirSync(path.join(sdk, 'Include')).filter(name =>
            /^10\.\d+\.\d+\.\d+$/.test(name) && fs.existsSync(path.join(sdk, 'Include', name, 'um/winsdkver.h')));
        if (kits.length !== 1 || !/^\d+\.\d+\.\d+$/.test(version)) return;
        const environments = ['x86', 'x64'].map(arch => nativeTools(arch, {setup, vc, version, sdk, kit: kits[0]}));
        if (environments.every(Boolean)) for (const env of environments)
            toolchains.set(env.VSCMD_ARG_TGT_ARCH + ':' + setupKey(), Promise.resolve(env));
    } catch (error) {
        if (!error.code) throw error;
        // Unconfigured graph or unavailable SDK lookup. Use the normal VS setup.
    }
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

export async function prepareSuiteDesktop() {
    const limit = Number(process.env.NTVDM_GATE_LIMIT ?? 4);
    if (!Number.isInteger(limit) || limit < 1 || limit > 4) throw Error('Suite requires 1..4 slots');
    process.env.CMAKE_BUILD_PARALLEL_LEVEL = '1';
    if (!process.env.NTVDM_SUITE_DESKTOP) {
        const start = performance.now();
        await prepareNativeTools();
        const runner = await buildRunnerOptions(Math.min(2, limit));
        console.log(JSON.stringify({compilerSetupMs: Math.round(performance.now() - start)}));
        ensureDesktop(true, await buildEnvironment('x64'), runner.env);
    }
    await ensureDesktop(true, undefined, undefined, limit);
    return limit;
}

export async function buildRunnerOptions(slots = 2) {
    const architectures = ['x86', 'x64'];
    const prepared = await prepareBuildEnvironments(architectures, slots);
    const changes = [];
    for (const [index, arch] of architectures.entries()) {
        const env = prepared[index];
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
        const args = [arch, setup];
        if (process.env.NTVDM_CMAKE_BIN && process.env.NTVDM_TEMP_SCOPE && process.env.TEMP === scratch)
            args.push('prepared');
        const command = 'call ' + cmdLine(script, args).slice(1, -1) + ' >nul && set';
        toolchains.set(key, execFile(process.env.ComSpec || 'cmd.exe',
            ['/d', '/u', '/v:off', '/c', command], {
                cwd: repo, encoding: 'utf16le', windowsVerbatimArguments: true,
                // VsDevCmd otherwise starts a detached PowerShell per architecture.
                env: {...process.env, VSCMD_SKIP_SENDTELEMETRY: '1'},
                timeout: 120000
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
export async function prepareBuildEnvironments(architectures, slots = 1) {
    const prepare = limitGates(arch => buildEnvironment(arch), slots);
    const results = await Promise.allSettled([...new Set(architectures)].map(arch => prepare(arch)));
    const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
    if (errors.length) throw new AggregateError(errors, 'MSVC setup failed');
    return results.map(row => row.value);
}

// A consumer may reuse only the matching files from this delivery's completed build.
const probes = (directory, names) => names.map(name => 'guest-probes/' + directory + '/' + name);
const win16Files = probes('win16', ['PDCANCEL', 'PDGPROBE', 'RAWPROBE', 'THPROBE', 'WOACALL',
    'DISCOVER', 'DCPROBE', 'DLGPROBE', 'CDLPROBE'].flatMap(name => [name + '.EXE', name + '.lst']));
const nativePayloads = ['application-search-identity.exe', 'native-host-root-probe.exe',
    'mixed-batch-cui.exe', 'mixed-batch-gui.exe'];
const mouseTools = ['mouse-tools/mouse-hook.dll', 'mouse-tools/probe.exe', 'mouse-tools/surface.exe',
    'mouse-tools/console-snapshot.exe'];
const shared = new Map([
    ['x86/guest-early', probes('early', ['WTIME.EXE'])],
    ['x86/guest-vdmboot', probes('vdmboot', ['CHECK.COM', 'MOVE.COM', 'KERNEL8.COM', 'NATIVE.COM', 'PROBE.COM'])],
    ['x86/guest-win3-box', probes('vdmboot', ['VX.COM'])],
    ['x86/win3-pixel', probes('win31-matrix', ['PATINV.EXE'])],
    ['x86/win3-modes', probes('win31-matrix', ['W31CHECK.EXE', 'M31CTX.COM', 'PROFILE.EXE', 'DDE.EXE', 'PATINV.EXE'])],
    ['x64/win31-probe-paths', ['win31-probe-paths.exe']],
    ['x86/drive-pe-return', [path.join(workRoot, 'private-drives/XPROOF.exe')]],
    ['x64/drive-pe-return', [path.join(workRoot, 'private-drives/YPROOF.exe')]],
    ['x64/private-mouse-tools', mouseTools],
    ['x86/native-payload-probes', [...nativePayloads,
        'console-prepend-native.exe', 'frontend-capability-inheritance.exe', 'wow-console-native.exe',
        'native-guest-output.exe', 'native-guest-output.bat', 'unpaired-cui.exe', 'unpaired-gui.exe']],
    ['x64/native-payload-probes', [...nativePayloads, 'console-handoff-pty.exe', ...mouseTools]],
    ['x64/window-contracts', ['native-window-sizing.exe', 'ntvwm-carrier-guard.exe',
        'ntvwm-close-priority.exe', 'ntvwm-console-state.exe', 'ntvwm-palette-geometry.exe']],
    ['x64/guest-tree-copy', ['../build-tools/guest-tree-copy.exe']],
    ['x64/serial-port-mask', ['serial-port-mask.exe']],
    ['x64/logon-environment', ['logon-environment.exe']],
    ['x64/audio-output-observer', ['audio-output-observer.exe']],
    ...['x86', 'x64'].map(arch => [arch + '/native-vt-producer', ['native-vt-producer.exe']]),
    ['x86/guest-forcedos', ['guest-probes/forcedos/DUAL.EXE', 'guest-probes/forcedos/PARENT.EXE',
        'forcedos-parent.exe', 'guest-probes/generic-normal/GENHOST.DLL']],
    ['x86/guest-command', probes('command', ['G7.COM', 'S2EXIT7.COM', 'TSR.COM', 'S2NZ.BAT', 'S2NN.BAT'])],
    ['x86/guest-video-int10', ['guest-probes/video-int10/VIDTST.COM']],
    ['x86/guest-dos-audio', ['guest-probes/dos-audio/SBAUDIO.COM']],
    ['x86/guest-lfn', probes('lfn', ['LFNTEST.COM', 'LFNTEST.EXE'])],
    ['x86/ccpu-alu-oracle', ['ccpu-alu-oracle.exe']],
    ['x86/cpu-guest-probes', [
        'guest-probes/system/SYSTST.COM', 'guest-probes/disks/D28.COM',
        ...probes('cpu-integration', [
            ...['Transfer', 'SignFlags', 'Control', 'BiosDispatch', 'DummyInt', 'VideoInvalid']
                .flatMap(name => [name, name + '-negative']),
            'SystemDevices-negative', 'DiskReset-negative', 'Alu', 'BitMemory', 'Mapping', 'CallReturn',
            'RtcEntry', 'RtcAlarm', 'SlaveBios', 'PICIRQ', 'BATCH'
        ].map(name => name + '.COM'))
    ]],
    ['x86/drive-ordered-command', [path.join(workRoot, 'private-drives/ORDER.exe')]],
    ['x86/win95-lfncmp95', ['win95-lfncmp95/LFNTEST.EXE']],
    ['x64/tabstop-reader', ['tabstop-reader.exe']],
    ['x86/wow-reply-payload', ['wow-reply-payload.exe']],
    ...[6, 70, 134, 31, 38, 262, 518, 1542].map(mask => {
        const files = ['MSGSEND.EXE', 'MSGRECV.EXE', 'SEND.lst', 'RECV.lst'];
        const prebuiltPeer = [6, 70, 134].includes(mask);
        if (!prebuiltPeer) files.push('MSGHOST.DLL', 'MSGHOST.lib');
        return ['x86/win16-message' + (prebuiltPeer ? '-guest-' : '-') + mask, probes('message/' + mask, files)];
    }),
    ['x86/guest-dos-api', probes('api', [
        'FCBTEST.COM', 'O37.COM', 'MSTATE.COM', 'VDDIO.COM', 'CURSOR.COM', 'MCTEXT.COM', 'MCROUTE.COM',
        'MCCOUNT.COM', 'MCVIDEO.COM', 'WMS7.COM', 'DEFAULTS.COM', 'AAA.TST', 'BBB.TST', 'CCC.TST'
    ])],
    ['x86/guest-profiles', probes('profiles', [
        'DEM-NoDelete.COM', 'DEM-NoPressure.COM', 'DEM-Deleted.COM', 'WATCH.COM', 'LIFE.COM',
        'LIFEFREE.COM', 'INT21-low.COM', 'INT21-high.COM', 'FATAL16.COM', 'FATAL32.COM',
        'XMS-Boundaries.COM', 'XMS-Existing.COM', 'XMS-InvalidRange.COM', 'XMS-InvalidDescriptor.COM',
        'VIDEO7-default.COM', 'VIDEO7-all.COM', 'GRID.COM', 'QUERY.COM', 'DRVTEST.COM', 'DRVOPEN.COM',
        'DRVLFIO.COM', 'DRVADD.COM', 'DRVSUB.COM', 'DRVNAT.COM', 'DRVNHST.COM'
    ])],
    ['x86/guest-api', probes('api', ['CTLPROBE.EXE', 'KERNTEST.EXE', 'PALTEST.EXE', 'EMBTEST.EXE', 'TABTEST.EXE'])],
    ['x86/win16-controls', [...probes('win16-controls', ['DIRP.EXE', 'GDIPROBE.EXE']),
        ...probes('win16', ['WSKPROBE', 'Completion', 'Cancel', 'TaskLoss', 'AsyncSelect', 'AsyncSelectTaskLoss']
            .flatMap(name => [name + '.EXE', name + '.lst']))]],
    ['x86/win16-discovery', ['wow-discovery-peer.exe', ...win16Files]],
    ['x86/win16-probes', [...win16Files, ...probes('win16', ['DDINIT.EXE', 'DDREG.EXE', 'DDREG-self.EXE',
        'DDWORD.EXE', 'DDWORD-self.EXE', 'MMTPROBE.DLL', 'MMTPROB.EXE', 'TMRPROBE.EXE', 'MMTPROB-load.EXE',
        'MMTPROB-mciole.EXE', 'MMTPROB-olesvr.EXE', 'MMTPROB-no-timer.EXE'])]],
    ['x86/wow-multi-dialog', ['wow-multi-dialog.exe']],
    ...['wow-sol-gameplay', 'wow-sol-options', 'wow-write-lifecycle'].map(name => ['x86/' + name, [name + '.exe']]),
    ['x86/wow-idle-probes', ['wow-idle-workers.exe', 'wow-idle-tasks.exe',
        ...probes('idle', ['CDLPROBE.EXE', 'CDLHOST.DLL']),
        ...['separate', 'shared'].flatMap(mode => probes('idle/' + mode, ['IDLPROBE.EXE', 'IDLPEER.EXE', 'first.lst', 'peer.lst']))]],
    ...['normal', 'mismatch'].map(mode => ['x86/wow-generic-' + mode,
        ['guest-probes/mine/generic.exe', 'guest-probes/generic-' + mode + '/GENHOST.DLL']]),
    ['x86/wow-mine-probes', ['wow-mine-host.exe', 'wow-thread-snapshot.exe', 'guest-probes/mine/GENHOST.DLL',
        ...probes('mine', ['generic', 'fault', 'shell', 'shell-ignore', 'shell-abort', 'shell-ignore-abort', 'child',
            ...Array.from({ length: 32 }, (_, i) => 'dialog-' + (i + 1))].flatMap(name => [name + '.exe', name + '.lst']))]],
    ['x86/win16-shell-probes', probes('shell', ['SHLPROBE.EXE', 'SHLCHILD.EXE', 'WORDPROB.EXE',
        'CBTPROB.EXE', 'CBTPROB-stay.EXE', 'CARETPRB.EXE', 'CARHOST.DLL', 'KEYPROBE.EXE', 'S44BOP.COM',
        'MEDPROBE.EXE', 'CLIPREJ-49153.EXE', 'CLIPREJ-49154.EXE', 'CLIPREJ-49153-ole.EXE',
        'CLIPREJ-49154-ole.EXE'])]
]);

export function fixtureReceipt(arch, target, result) {
    const files = shared.get(arch + '/' + target);
    if (!files) return;
    if (result.exit !== 0) throw Error('Failed fixture graph: ' + arch);
    const root = path.join(repo, 'build/.ninja/fixtures-' + arch);
    return { ...result, hashes: files.map(file => hashFile(path.resolve(root, file))) };
}

export function verifyFixtureReceipt(key, prior, current) {
    if (JSON.stringify(current.hashes) !== JSON.stringify(prior.hashes))
        throw Error('Prepared fixture changed: ' + key);
    return { ...prior, reused: key };
}

// Take private inputs before any native observer or guest can inherit them.
export const testLogon = process.env.NTVDM_TEST_LOGON;
export const desktopReport = process.env.NTVDM_TEST_DESKTOP;
delete process.env.NTVDM_TEST_LOGON;
delete process.env.NTVDM_TEST_DESKTOP;
const receipts = process.env.NTVDM_TEST_FIXTURES;
const prepared = JSON.parse(receipts ?? '{}');
delete process.env.NTVDM_TEST_FIXTURES;
// A mixed suite may build the mouse tools transitively through the native
// bundle. Use that graph's original hashes, never a new snapshot at use time.
const bundle = prepared['x64/native-payload-probes'];
if (bundle) prepared['x64/private-mouse-tools'] ??= {
    ...bundle, hashes: mouseTools.map(file => bundle.hashes[shared.get('x64/native-payload-probes').indexOf(file)])
};

export async function buildFixture(args, options) {
    const key = args.length === 3 && ['win16-message', 'win16-message-guest'].includes(args[1])
        ? args[0] + '/' + args[1] + '-' + args[2] : args.join('/');
    const prior = shared.has(key) && prepared[key];
    if (prior) {
        const current = fixtureReceipt(...key.split('/'), prior);
        const receipt = verifyFixtureReceipt(key, prior, current);
        fs.writeFileSync(checkedPath(options.stdout), JSON.stringify(receipt) + '\n', { flag: 'wx' });
        return receipt;
    }
    return runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/build-fixtures.cmd'), args)],
        { env: await buildEnvironment(args[0]), ...options, windowsVerbatimArguments: true, timeout: 300000 });
}

// Per-runner totals, including simultaneous launches. Neither command lines
// nor environment values belong in the timing receipt.
export const ownedTimes = {starts: 0, spawnMs: 0, lifetimeMs: 0, drainMs: 0};
export async function runOwned(file, args, {
    stdin, stdout, stderr, capture, overwrite = false, timeout = 60000, cwd = repo, windowsVerbatimArguments = false, env = process.env, signal, onSpawn, onMessage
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
        env = { ...env, NTVDM_TEST_TOOLCHAINS: inherited, NTVDM_TEST_FIXTURES: receipts,
            NTVDM_TEST_LOGON: testLogon, NTVDM_TEST_DESKTOP: desktopReport };
    }
    const started = new Date().toISOString();
    const flags = overwrite ? 'w' : 'wx';
    if (!capture) {
        checkedPath(stdout, { cache: true });
        if (stderr !== undefined) checkedPath(stderr, { cache: true });
    }
    const output = capture ? 'pipe' : fs.openSync(stdout, flags);
    let errorOutput;
    let input;
    let child;
    let spawned, exited;
    try {
        if (capture) errorOutput = 'pipe';
        else if (stderr !== undefined) errorOutput = fs.openSync(stderr, flags);
        if (stdin !== undefined) input = fs.openSync(stdin, 'r');
        if (env.TMP !== scratch || env.TEMP !== scratch || env.TMPDIR !== scratch)
            env = { ...env, ...tempPaths(env) };
        const begin = performance.now();
        child = spawn(file, args, {
            cwd, env, windowsVerbatimArguments,
            // The L0 parent supplies a null stdin. Reuse the descriptor when
            // capturing both streams so Windows need not create a new console.
            stdio: [input ?? (capture ? 0 : 'ignore'), output, errorOutput ?? output, ...(onMessage ? ['ipc'] : [])]
        });
        spawned = performance.now();
        ++ownedTimes.starts;
        ownedTimes.spawnMs += spawned - begin;
        child.once('exit', () => { exited = performance.now(); });
    } finally {
        if (input !== undefined) fs.closeSync(input);
        if (!capture) fs.closeSync(output);
        if (!capture && errorOutput !== undefined) fs.closeSync(errorOutput);
    }
    if (capture) {
        for (const stream of ['stdout', 'stderr']) {
            capture[stream] = '';
            child[stream].setEncoding('utf8').on('data', chunk => { capture[stream] += chunk; });
        }
    }
    return new Promise((resolve, reject) => {
        let failure;
        const stop = error => {
            if (child.exitCode !== null || child.signalCode !== null || !child.pid) return;
            failure = error;
            const stop = spawnSync('taskkill.exe', ['/pid', String(child.pid), '/t', '/f'], { timeout: 10000 });
            if (stop.status !== 0 && child.exitCode === null) child.kill();
        };
        const timer = setTimeout(() => stop(new Error('Owned process deadline: ' + file)), timeout);
        const cancel = () => stop(signal.reason);
        signal?.addEventListener('abort', cancel, { once: true });
        const clear = () => {
            clearTimeout(timer);
            signal?.removeEventListener('abort', cancel);
        };
        if (onMessage) child.once('message', message => onMessage(message, child));
        if (onSpawn) child.once('spawn', () => {
            try { onSpawn(child.pid); } catch (error) { stop(error); }
        });
        child.once('error', error => {
            clear();
            reject(error);
        });
        child.once('close', (exit, exitSignal) => {
            if (exited) {
                ownedTimes.lifetimeMs += exited - spawned;
                ownedTimes.drainMs += performance.now() - exited;
            }
            clear();
            if (failure || exitSignal || exit === null) {
                reject(failure ?? new Error('Owned process interrupted: ' + file));
                return;
            }
            resolve({ pid: child.pid, exit, started, finished: new Date().toISOString() });
        });
    });
}
