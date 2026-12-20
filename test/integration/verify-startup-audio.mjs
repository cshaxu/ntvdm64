import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import {buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson} from '../support/fixture-process.mjs';
import {runtimeWorkerPid, withPhysicalRuntimeStage} from './observation/runtime-package.mjs';
import {stageWin9x} from './setup/stage-win9x.mjs';
import {compareStartup, referenceLevels, verifyStartup} from './audio-output/startup-levels.mjs';

const {PackageRoot, Observer, InstallRoot, OutputRoot} =
    fixtureOptions(['PackageRoot', 'Observer', 'InstallRoot', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const file = name => path.join(out, name);
const source = fs.realpathSync(InstallRoot);
const media = path.join(source, 'WINDOWS/MEDIA/The Microsoft Sound.wav');
const originals = [media, ...['SYSTEM.DAT', 'USER.DAT', 'WIN.INI', 'SYSTEM.INI'].map(f => path.join(source, 'WINDOWS', f))];
const before = originals.map(f => hashFile(f));
assert.equal(fs.readFileSync(path.join(source, 'WINDOWS/PATCH/ROOT.DOS'), 'ascii').trim().toUpperCase(), 'C:\\WINDOWS');
const levels = referenceLevels(fs.readFileSync(media));

async function run(image, args, label, options = {}) {
    const result = await runOwned(image, args, {stdout: file(label + '.log'), stderr: file(label + '.err'),
        timeout: 180000, ...options});
    assert.equal(result.exit, 0, label + ' failed');
}

async function observe(stage, binary, win) {
    const patch = path.join(win, 'PATCH'), wrapper = file('run.cmd');
    fs.writeFileSync(wrapper, '@echo off\r\nchcp 936 >nul\r\ncall "' + path.join(patch, 'WIN.CMD') +
        '"\r\nexit /b %errorlevel%\r\n', 'ascii');
    const env = {SystemRoot: process.env.SystemRoot, ComSpec: process.env.ComSpec, WINDIR: process.env.SystemRoot,
        PATH: [binary, patch, path.join(process.env.SystemRoot, 'System32')].join(';'), TEMP: out, TMP: out,
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
        MVDM_OBSERVER_SERIAL_NTVDM: path.join(binary, 'ntvdm.exe')};
    const args = [process.env.ComSpec, win, file('observer.txt'), '/d', '/s', '/c', wrapper,
        '--observation-timeout-ms', '180000', '--observe-console-input-marker',
        'DOSONLY [0=host commands, 1=guest DOS] (default 0):', '--observe-console-input-escaped', '\\r',
        '--observe-console-input-next-marker', 'Registry Repair Results', '--observe-console-input-next-escaped', '\\r'];
    const stop = new AbortController();
    let exited = false;
    const vm = runOwned(Observer, args, {env, timeout: 225000, signal: stop.signal,
        stdout: file('vm.log'), stderr: file('vm.err'), onSpawn: pid => writeJson(file('vm.json'), {pid, args})})
        .catch(error => ({error})).finally(() => { exited = true; });
    try {
        let pid;
        for (let i = 0; i < 120 && !exited && !pid; ++i) {
            await delay(150);
            pid = runtimeWorkerPid(Observer, stage);
        }
        assert(pid, 'No private audio worker');
        await run(path.join(repo, 'build/.ninja/fixtures-x64/audio-output-observer.exe'),
            [file('ready.txt'), pid, '--startup'], 'levels');
        assert(!exited, 'Guest ended during startup capture');
    } finally {
        stop.abort();
        await vm;
    }
}

await run(Observer, ['--environment-check', '9', file('environment.txt')], 'environment');
const build = await buildFixture(['x64', 'audio-output-observer'], {stdout: file('audio-build.txt')});
assert.equal(build.exit, 0);
const copy = await buildFixture(['x64', 'guest-tree-copy'], {stdout: file('copy-build.txt')});
assert.equal(copy.exit, 0);
try {
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), Observer, async (stage, binary) => {
        const drive = path.join(stage, 'drivec'), win = path.join(drive, 'WINDOWS');
        await run(path.join(repo, 'build/.ninja/build-tools/guest-tree-copy.exe'), [source, drive], 'copy');
        const images = await stageWin9x(win, path.join(repo, 'assets/release'), undefined, run);
        writeJson(file('inputs.json'), {source, before, images, stage});
        // Expose the private runtime at its own DOS path and hide other drives.
        assert.notEqual(stage[0].toUpperCase(), 'C');
        const runtime = path.join(stage, 'driveroot'), guest = path.join(runtime, stage.slice(3));
        const empty = path.join(stage, 'empty');
        fs.mkdirSync(guest, {recursive: true});
        fs.mkdirSync(empty);
        for (const name of ['SYSTEM', 'SYSTEM32', 'SYSTEM.INI', 'tests']) {
            const src = path.join(stage, name);
            if (fs.existsSync(src)) fs.cpSync(src, path.join(guest, name), {recursive: true});
        }
        const roots = {C: drive, [stage[0].toUpperCase()]: runtime};
        const mappings = [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(letter => letter + '=' + (roots[letter] ?? empty));
        fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), ['\ufeff[Drives]', ...mappings].join('\r\n') + '\r\n', 'utf16le');
        await observe(stage, binary, win);
    }, {freshPackageIdentity: true, retireOwnedUsers: true});
} finally {
    assert.deepEqual(originals.map(f => hashFile(f)), before, 'Source installation changed');
}

const log = fs.readFileSync(file('levels.log'), 'utf8');
const captured = [...log.matchAll(/^rms ([\d.]+)/gm)].map(m => Number(m[1]));
const result = compareStartup(levels, captured);
writeJson(file('continuity.json'), result);
verifyStartup(result);
console.log('PASS startup audio', source, result);
