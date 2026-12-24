import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';

const { PackageRoot, Observer, BuildRoot, DdemlImage, ExpectedDdemlSha256, Case = 'init',
    SelfCallbackControl = '0', WindowWordControl = '0' } = fixtureOptions(
    ['PackageRoot', 'Observer', 'BuildRoot', 'DdemlImage', 'ExpectedDdemlSha256'], ['Case', 'SelfCallbackControl', 'WindowWordControl']);
const kind = Case.toLowerCase();
const register = kind === 'register';
assert(register || kind === 'init', 'Unknown DDEML probe case');
for (const flag of [SelfCallbackControl, WindowWordControl]) assert(flag === '0' || (register && flag === '1'), 'Callback/window controls require register');
const self = SelfCallbackControl === '1';
const words = WindowWordControl === '1';
const expectedHash = ExpectedDdemlSha256.toUpperCase();
assert.match(expectedHash, /^[A-F0-9]{64}$/);
const dll = fs.realpathSync(DdemlImage);
const observer = fs.realpathSync(Observer);
assert.equal(hashFile(dll), expectedHash, 'Original DDEML input differs');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const file = name => path.join(out, name);
const cmd = process.env.ComSpec || 'cmd.exe';
const probe = register ? 'DDREG' : 'DDINIT';
const variant = (words ? 'DDWORD' : probe) + (self ? '-self' : '');
const prepared = file('prepared');
const guestImage = path.join(prepared, probe + '.EXE');
const source = path.join(repo, 'test/integration/observation', 'win16_ddeml_' + (words ? 'window_word' : kind) + '_probe.asm');
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16');
const userenv = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
const witnessNames = ['DPRE.BIN', 'DPOST.BIN', 'DSTAGE.BIN', 'DINIT.BIN', 'DREG.BIN'];

function receipt(name, inputs) {
    const csv = item => '"' + item.replaceAll('"', '""') + '"';
    fs.writeFileSync(file(name), ['"Algorithm","Hash","Path"', ...inputs.map(input =>
        ['SHA256', hashFile(input), input].map(csv).join(',')), ''].join('\n'));
}

async function run(name, executable, args, timeout, env, verbatim = false) {
    const started = await runOwned(executable, args, {
        stdout: file(name + '.out'), stderr: file(name + '.err'), timeout, env, windowsVerbatimArguments: verbatim,
        onSpawn: pid => writeJson(file(name + '.process.json'), {
            pid, start: new Date().toISOString(), arguments: args, timeoutSeconds: timeout / 1000
        })
    });
    fs.writeFileSync(file(name + '.exit'), String(started.exit) + '\n');
    assert.equal(started.exit, 0, name + ' failed');
}

function validate() {
    const record = fs.readFileSync(file(register ? 'DREG.BIN' : 'DINIT.BIN'));
    const pathOffset = register ? 40 : 26;
    assert.equal(record.length, pathOffset + 260, 'Invalid DDEML guest receipt length');
    assert.equal(record.toString('ascii', 0, 4), register ? 'DDR1' : 'DDI1', 'Invalid DDEML guest receipt signature');
    const end = record.indexOf(0, pathOffset);
    assert(end >= pathOffset, 'Module path not terminated');
    const modulePath = record.toString('ascii', pathOffset, end);
    const sha256 = hashFile(modulePath);
    assert.equal(sha256, expectedHash, 'Loaded DDEML identity differs');
    const word = offset => record.readUInt16LE(offset);
    const dword = offset => record.readUInt32LE(offset);
    if (!register) {
        const row = { modulePath, sha256, invalidReserved: word(8), init: word(10), instance: dword(12),
            reinit: word(16), reinitInstance: dword(18), uninit: word(22), secondUninit: word(24) };
        writeJson(file('result.json'), row);
        assert(row.invalidReserved === 0x4006 && !row.init && row.instance && !row.reinit &&
            row.reinitInstance === row.instance && row.uninit && !row.secondUninit, 'Init/reinit/uninit differs');
        return;
    }
    const row = { modulePath, sha256, init: word(8), instance: dword(10), service: dword(14), register: dword(18),
        unregister: dword(22), free: word(26), uninit: word(28), callbackCount: word(30), registerCount: word(32),
        unregisterCount: word(34), firstType: word(36), lastType: word(38) };
    writeJson(file('result.json'), row);
    const direct = Number(self);
    assert(row.callbackCount === 2 + direct && row.registerCount === 1 + direct && row.unregisterCount === 2 + direct &&
        row.firstType === 0x80a2 && row.lastType === 0x80d2, 'Original registration callbacks differ');
    assert(!row.init && row.instance && row.service && row.register && row.unregister && row.free && row.uninit,
        'DDEML registration lifecycle differs');
}

try {
    await run('token', 'whoami.exe', ['/groups', '/fo', 'csv', '/nh'], 15000);
    const integrity = /S-1-16-\d+/.exec(fs.readFileSync(file('token.out'), 'utf8'))?.[0];
    assert.equal(integrity, 'S-1-16-8192', 'Require desktop-capable medium token');
    const script = fileURLToPath(import.meta.url);
    writeJson(file('runner-context.json'), { pid: process.pid, host: process.execPath, integrity, script_sha256: hashFile(script) });
    const assembler = execFileSync('where.exe', ['nasm.exe'], { windowsHide: true, encoding: 'utf8', timeout: 10000 }).split(/\r?\n/)[0];
    const built = await buildFixture(['x86', 'win16-probes'], { stdout: file('assemble.out'), stderr: file('assemble.err') });
    assert.equal(built.exit, 0, 'DDEML guest probe build failed');
    await run('prepare', cmd, ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'test/integration/setup/prepare-test-inputs.cmd'),
        [prepared, path.join(cache, variant + '.EXE'), probe + '.EXE', dll, 'DDEML.DLL'])], 120000, process.env, true);
    receipt('inputs.csv', [source, script, observer, assembler, guestImage, dll]);
    const reader = await buildFixture(['x64', 'logon-environment'], { stdout: file('environment-build.out'), stderr: file('environment-build.err') });
    assert.equal(reader.exit, 0, 'Current-token environment probe build failed');
    receipt('environment-inputs.csv', [userenv, path.join(repo, 'test/integration/observation/logon-environment.mjs')]);
    const user = await logonEnvironmentVariables(userenv, file('environment-process.json'));
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        saveRuntimeManifest(stage, file('manifest.json'));
        receipt('runtime-inputs.csv', fs.readdirSync(binary, { withFileTypes: true }).filter(entry => entry.isFile())
            .map(entry => path.join(binary, entry.name)));
        const env = { ...user, TEMP: stage, TMP: stage, MVDM_OBSERVER_PRIVATE_DESKTOP: '1',
            MVDM_WOW_DISPATCH_TRACE_PATH: file('dispatch.txt'), MVDM_WOW_WINDOW_TRACE_PATH: file('windows.txt') };
        try {
            await run('observer', observer, [path.join(binary, 'run16.exe'), tests, file('observer.txt'), '--wait',
                path.join(tests, probe + '.EXE'), '--observation-timeout-ms', '45000'], 55000, env);
        } finally {
            for (const witness of witnessNames) {
                const input = path.join(tests, witness);
                if (fs.existsSync(input)) fs.copyFileSync(input, file(witness));
            }
        }
        if (words) {
            const pre = fs.readFileSync(file('DPRE.BIN'));
            assert.equal(pre.length, 300, 'Invalid pre-registration receipt');
            assert.equal(pre.toString('ascii', 0, 4), 'DDR1', 'Invalid pre-registration signature');
            const row = { window: pre.readUInt16LE(32), windowWord: pre.readUInt16LE(34), instance: pre.readUInt32LE(10) };
            writeJson(file('window-word.json'), row);
            assert(row.window && row.windowWord && row.windowWord === (row.instance & 0xffff),
                'DMGClass window word must contain the low word of the live DDEML instance');
        }
        const observed = fs.readFileSync(file('observer.txt'), 'utf8');
        assert.match(observed, /^result=exited\r?$/m, 'Guest/launcher did not exit');
        assert.match(observed, /^exit=0x00000000\r?$/m, 'Guest/launcher exit was nonzero');
        validate();
    }, { testFiles: [guestImage, path.join(prepared, 'DDEML.DLL')], retireOwnedUsers: true });
    fs.writeFileSync(file('exit.txt'), '0\n');
    console.log('PASS DDEML ' + variant);
} catch (error) {
    fs.writeFileSync(file('failure.txt'), error.stack + '\n');
    fs.writeFileSync(file('exit.txt'), '1\n');
    throw error;
}
