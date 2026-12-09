import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const flags = ['LoadOnly', 'MciOle', 'OleServer', 'AppLocalMmsystem', 'NoTimer', 'UserTimer'];
const options = fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], [...flags, 'DebugObserver']);
for (const flag of flags) assert(options[flag] === undefined || ['0', '1'].includes(options[flag]), flag + ' requires 0 or 1');
const [loadOnly, mciOle, oleServer, appLocal, noTimer, userTimer] = flags.map(flag => options[flag] === '1');
assert(!userTimer || !flags.slice(0, -1).some(flag => options[flag] === '1'), 'USER timer is a separate mode');
assert(!(mciOle && oleServer) && (!(mciOle || oleServer) || !(loadOnly || noTimer || appLocal)), 'Choose one independent DLL probe mode');
const root = freshEvidence('BuildRoot', ['--build-root', options.BuildRoot]);
const observer = fs.realpathSync(options.Observer);
const observation = path.join(repo, 'test/integration/observation');
const pathAt = name => path.join(root, name);
const inputHashes = files => files.map(file => ({ file, sha256: hashFile(file) }));
const environmentImage = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
const probe = userTimer ? 'TMRPROBE' : 'MMTPROB';
const variant = oleServer ? 'MMTPROB-olesvr' : mciOle ? 'MMTPROB-mciole' : loadOnly ? 'MMTPROB-load'
    : noTimer ? 'MMTPROB-no-timer' : probe;
function fields(bytes, offset, names) {
    return Object.fromEntries(names.map((name, index) => [name, bytes.readUInt16LE(offset + 2 * index)]));
}
function checkUserTimer(bytes) {
    assert.equal(bytes.length, 66, 'Invalid USER timer receipt size');
    const records = Array.from({ length: 3 }, (_, index) => {
        const offset = index * 22;
        assert.equal(bytes.toString('ascii', offset, offset + 4), 'TMR1');
        return fields(bytes, offset + 4, ['phase', 'errors', 'ordinary', 'modal', 'killed', 'modal_result', 'freed', 'fonts', 'font_reads']);
    });
    writeJson(pathAt('guest-report.json'), records);
    assert(records.every((row, index) => row.phase === index && row.errors === 0), 'USER timer phase failed');
    assert(records[1].ordinary === 1 && records[1].modal === 0);
    assert.deepEqual(records[2], { phase: 2, errors: 0, ordinary: 1, modal: 1, killed: 2, modal_result: 1, freed: 1, fonts: 2, font_reads: 2 });
    return 'PASS original USER timers: ordinary and native modal callbacks, exact cancellation, nested EnumFonts and cleanup';
}
function checkMultimedia(bytes, runtime, binary) {
    assert(bytes.length === 276 && bytes.toString('ascii', 0, 4) === 'MMT1', 'Invalid multimedia receipt');
    const record = fields(bytes, 4, ['timer', 'before', 'stop', 'settled', 'final', 'bad']);
    const end = bytes.indexOf(0, 16);
    assert(end >= 16, 'Unterminated module path in guest receipt');
    record.modulePath = bytes.toString('ascii', 16, end);
    if (record.modulePath) record.moduleHash = hashFile(record.modulePath);
    writeJson(pathAt('guest-report.json'), record);
    if (oleServer) {
        assert(record.timer >= 32 && record.before >= 32 && record.settled === 0x1001 && !record.bad && record.stop === 18);
        assert.equal(record.moduleHash, hashFile(path.join(runtime, 'system/OLESVR.DLL')));
        return 'PASS original OLESVR version and invalid-handle return';
    }
    if (mciOle) {
        assert(record.timer >= 32 && record.before >= 32 && record.stop === 7 && !record.final && !record.bad);
        assert.equal(record.moduleHash, hashFile(path.join(binary, 'MCIOLE16.DLL')));
        return 'PASS original MCIOLE empty result, cleared output and intact guard';
    }
    if (loadOnly) {
        assert(record.timer >= 32 && record.before >= 32, 'Original MMSYSTEM or test DLL failed to load');
        return 'PASS original MMSYSTEM load control';
    }
    if (noTimer) {
        assert(!record.timer && !record.before && !record.stop && !record.final && !record.bad, 'No-event control differs');
        return 'PASS multimedia no-event control';
    }
    assert(record.timer && record.before >= 17 && record.stop === 0 && record.settled === record.final && !record.bad,
        'Multimedia callback or cancel contract failed');
    return 'PASS original Win16 multimedia periodic callback, user data and cancellation';
}
try {
    requirePrivateDesktop(observer, pathAt('environment.txt'));
    const token = await runOwned(path.join(process.env.SystemRoot, 'System32/whoami.exe'), ['/groups', '/fo', 'csv', '/nh'],
        { stdout: pathAt('token.out'), stderr: pathAt('token.err'), timeout: 15000 });
    assert.equal(token.exit, 0);
    const integrity = /S-1-16-\d+/.exec(fs.readFileSync(pathAt('token.out'), 'utf8'))?.[0];
    assert.equal(integrity, 'S-1-16-8192', 'Require desktop-capable medium token');
    writeJson(pathAt('runner-context.json'), { pid: process.pid, host: process.execPath, integrity });
    for (const [arch, target] of [['x86', 'win16-probes'], ['x64', 'logon-environment']]) {
        const build = await buildFixture([arch, target], { stdout: pathAt(target + '.log'), stderr: pathAt(target + '.err') });
        writeJson(pathAt(target + '.process.json'), build);
        assert.equal(build.exit, 0, target + ' build failed');
    }
    const where = spawnSync(path.join(process.env.SystemRoot, 'System32/where.exe'), ['nasm.exe'],
        { encoding: 'utf8', timeout: 5000, windowsHide: true });
    assert.equal(where.status, 0, 'NASM identity unavailable');
    const assembler = where.stdout.trim().split(/\r?\n/)[0];
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16');
    fs.copyFileSync(path.join(cache, variant + '.EXE'), pathAt(probe + '.EXE'));
    const input = [path.join(observation, userTimer ? 'win16_timer_probe.asm' : 'win16_multimedia_timer_probe.asm'),
        fileURLToPath(import.meta.url), observer, assembler, pathAt(probe + '.EXE'), environmentImage,
        path.join(observation, 'logon-environment.mjs')];
    const files = [pathAt(probe + '.EXE')];
    if (!userTimer) {
        fs.copyFileSync(path.join(cache, 'MMTPROBE.DLL'), pathAt('MMTPROBE.DLL'));
        files.push(pathAt('MMTPROBE.DLL'));
        input.push(pathAt('MMTPROBE.DLL'), path.join(observation, 'win16_multimedia_timer_library.asm'));
    }
    writeJson(pathAt('inputs.json'), inputHashes(input));
    const captured = await logonEnvironmentVariables(environmentImage, pathAt('environment-process.json'));
    const witness = await withPhysicalRuntimeStage(options.PackageRoot, observer, async (runtime, binary) => {
        saveRuntimeManifest(runtime, pathAt('manifest.json'));
        writeJson(pathAt('runtime-inputs.json'), inputHashes(fs.readdirSync(binary, { withFileTypes: true })
            .filter(entry => entry.isFile()).map(entry => path.join(binary, entry.name))));
        const tests = path.join(runtime, 'tests');
        if (appLocal) {
            const original = path.join(runtime, 'system/MMSYSTEM.DLL');
            const local = path.join(tests, 'MMSYSTEM.DLL');
            fs.copyFileSync(original, local);
            assert.equal(hashFile(local), hashFile(original), 'App-local MMSYSTEM differs');
        }
        const env = { ...captured, TEMP: runtime, TMP: runtime, MVDM_OBSERVER_PRIVATE_DESKTOP: '1',
            MVDM_WOW_CALLBACK_CPU_TRACE_PATH: pathAt('cpu.txt'), MVDM_WOW_DISPATCH_TRACE_PATH: pathAt('dispatch.txt'),
            MVDM_WOW_WINDOW_TRACE_PATH: pathAt('windows.txt') };
        writeJson(pathAt('environment-shape.json'), Object.entries(env).map(([name, value]) => ({ name, characters: name.length + value.length + 2 })));
        const report = pathAt('observer.txt');
        const args = [path.join(binary, 'run16.exe'), tests, report, '--wait',
            path.join(tests, probe + '.EXE'), '--observation-timeout-ms', '45000'];
        let image = observer;
        let argv = args;
        if (options.DebugObserver) {
            image = fs.realpathSync(options.DebugObserver);
            assert(args.every(value => !value.includes('"')), 'Unsupported diagnostic command argument');
            argv = ['--exe', observer, args.map(value => '"' + value + '"').join(' '), pathAt('exceptions.txt')];
            writeJson(pathAt('debugger-inputs.json'), inputHashes([image, path.join(observation, 'wow_exception_observer.c')]));
        }
        const binaryReport = path.join(tests, probe + '.BIN');
        let result;
        try {
            result = await runOwned(image, argv, { env, stdout: pathAt('observer.out'), stderr: pathAt('observer.err'),
                timeout: options.DebugObserver ? 135000 : 55000 });
        } finally {
            if (fs.existsSync(binaryReport)) fs.copyFileSync(binaryReport, pathAt('interim.bin'));
        }
        writeJson(pathAt('observer.process.json'), { ...result, args: argv });
        fs.writeFileSync(pathAt('observer.exit'), String(result.exit) + '\n');
        assert(!options.DebugObserver, 'Diagnostic debugger run; inspect exceptions separately');
        const observed = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && observed.includes('result=exited') && observed.includes('exit=0x00000000'),
            'Guest and launcher did not complete normally');
        fs.copyFileSync(binaryReport, pathAt('guest-report.bin'));
        const bytes = fs.readFileSync(binaryReport);
        return userTimer ? checkUserTimer(bytes) : checkMultimedia(bytes, runtime, binary);
    }, { freshPackageIdentity: true, testFiles: files, retireOwnedUsers: true });
    fs.writeFileSync(pathAt('result.txt'), witness + '\n');
    fs.writeFileSync(pathAt('exit.txt'), '0\n');
    console.log(witness);
} catch (error) {
    fs.writeFileSync(pathAt('failure.txt'), error.stack + '\n');
    fs.writeFileSync(pathAt('exit.txt'), '1\n');
    throw error;
}
