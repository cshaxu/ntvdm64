import assert from 'node:assert/strict';
import { privateDesktop } from '../support/integration-process.mjs';
import { copyProbeInputs, recordProbeTools } from './observation/win16-inputs.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';

const { PackageRoot, Observer, BuildRoot, DdemlImage, ExpectedDdemlSha256 } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot', 'DdemlImage', 'ExpectedDdemlSha256']);
const expectedHash = ExpectedDdemlSha256.toUpperCase();
assert.match(expectedHash, /^[A-F0-9]{64}$/);
const dll = fs.realpathSync(DdemlImage);
const observer = fs.realpathSync(Observer);
assert.equal(hashFile(dll), expectedHash, 'Original DDEML input differs');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const shared = name => path.join(root, name);
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16');
const userenv = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
const witnessNames = ['DPRE.BIN', 'DPOST.BIN', 'DSTAGE.BIN', 'DINIT.BIN', 'DREG.BIN'];

function receipt(name, inputs) {
    const csv = item => '"' + item.replaceAll('"', '""') + '"';
    fs.writeFileSync(name, ['"Algorithm","Hash","Path"', ...inputs.map(input =>
        ['SHA256', hashFile(input), input].map(csv).join(',')), ''].join('\n'));
}

async function run(file, name, executable, args, timeout, env) {
    const started = await runOwned(executable, args, {
        stdout: file(name + '.out'), stderr: file(name + '.err'), timeout, env,
        onSpawn: pid => writeJson(file(name + '.process.json'), {
            pid, start: new Date().toISOString(), arguments: args, timeoutSeconds: timeout / 1000
        })
    });
    fs.writeFileSync(file(name + '.exit'), String(started.exit) + '\n');
    assert.equal(started.exit, 0, name + ' failed');
}

function validate(file, register, self, words) {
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

const script = fileURLToPath(import.meta.url);
const assembler = recordProbeTools(root);
const built = await buildFixture(['x86', 'win16-probes'], { stdout: shared('assemble.out'), stderr: shared('assemble.err') });
assert.equal(built.exit, 0, 'DDEML guest probe build failed');
const reader = await buildFixture(['x64', 'logon-environment'], { stdout: shared('environment-build.out'), stderr: shared('environment-build.err') });
assert.equal(reader.exit, 0, 'Current-token environment probe build failed');
receipt(shared('environment-inputs.csv'), [userenv, path.join(repo, 'test/integration/observation/logon-environment.mjs')]);
const user = await logonEnvironmentVariables(userenv, shared('environment-process.json'));

// Share immutable inputs only. Each case starts with a fresh worker and witnesses.
for (const variant of ['DDINIT', 'DDREG', 'DDREG-self', 'DDWORD', 'DDWORD-self']) {
    const register = variant !== 'DDINIT';
    const words = variant.startsWith('DDWORD');
    const self = variant.endsWith('-self');
    const probe = register ? 'DDREG' : 'DDINIT';
    const kind = words ? 'window_word' : register ? 'register' : 'init';
    const source = path.join(repo, 'test/integration/observation', 'win16_ddeml_' + kind + '_probe.asm');
    const out = shared(variant);
    fs.mkdirSync(out);
    const file = name => path.join(out, name);
    const prepared = file('prepared');
    const guestImage = path.join(prepared, probe + '.EXE');
    try {
        fs.mkdirSync(prepared);
        copyProbeInputs(prepared, [path.join(cache, variant + '.EXE'), probe + '.EXE', dll, 'DDEML.DLL']);
        receipt(file('inputs.csv'), [source, script, observer, assembler, guestImage, dll]);
        await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
            const tests = path.join(stage, 'tests');
            saveRuntimeManifest(stage, file('manifest.json'));
            receipt(file('runtime-inputs.csv'), fs.readdirSync(binary, { withFileTypes: true }).filter(entry => entry.isFile())
                .map(entry => path.join(binary, entry.name)));
            const env = { ...user, TEMP: stage, TMP: stage, ...privateDesktop,
                MVDM_WOW_DISPATCH_TRACE_PATH: file('dispatch.txt'), MVDM_WOW_WINDOW_TRACE_PATH: file('windows.txt') };
            try {
                await run(file, 'observer', observer, [path.join(binary, 'run16.exe'), tests, file('observer.txt'), '--wait',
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
            validate(file, register, self, words);
        }, { testFiles: [guestImage, path.join(prepared, 'DDEML.DLL')], retireOwnedUsers: true });
        fs.writeFileSync(file('exit.txt'), '0\n');
        console.log('PASS DDEML ' + variant);
    } catch (error) {
        fs.writeFileSync(file('failure.txt'), error.stack + '\n');
        fs.writeFileSync(file('exit.txt'), '1\n');
        throw error;
    }
}
