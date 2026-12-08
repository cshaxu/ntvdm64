import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, TerminalObserver, GuestProbes, OutputRoot, Case, Modes, ExpectedEnumStatus } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case'], ['TerminalObserver', 'GuestProbes', 'Modes', 'ExpectedEnumStatus']);
assert(['remote', 'guest-boundary'].includes(Case), 'Select remote or guest-boundary');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = Case === 'remote' ? [await verifyRemote()] : await verifyGuestBoundary();
writeJson(path.join(out, 'result.json'), results);

async function build(label, args) {
    assert.equal((await buildFixture(['x86', ...args], { stdout: path.join(out, label + '.log') })).exit, 0, label + ' failed');
}

function environment(root, bin) {
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
        !/^(?:MVDM_OBSERVER_|MVDM_TEST_DIRECT_CMD$|TEST_RUNTIME_ROOT$|MVDM_TEST_INITIAL_COMMAND$|PATH$|TEMP$|TMP$)/i.test(key)));
    const system = process.env.SystemRoot;
    Object.assign(env, { PATH: bin + ';' + path.join(system, 'System32') + ';' + system, TEMP: root, TMP: root,
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
    return env;
}

function observe(image, name, args, env, cwd) {
    return runOwned(image, args, { cwd, env, timeout: 130000,
        stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr') });
}

async function verifyRemote() {
    await build('provider-build', ['redirector-server-enum']);
    const provider = path.join(repo, 'build/.ninja/msvc-x86-release/worker/remote-provider-test.exe');
    const output = path.join(out, 'provider.txt');
    const native = await runOwned(provider, ['--native-enum'], { cwd: out, timeout: 120000, stdout: output, stderr: path.join(out, 'provider.stderr') });
    assert.equal(native.exit, 0, 'Native remote provider contract failed');
    const status = fs.readFileSync(output, 'utf8').match(/^LOCAL_ENUM_STATUS=(\d+)\r?$/m);
    assert(status, 'Native enumeration status missing');
    if (ExpectedEnumStatus !== undefined) assert.equal(String(Number(ExpectedEnumStatus)), status[1], 'Requested enumeration status differs');
    await build('guest-build', ['guest-remote', status[1]]);
    const probe = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/remote/RAPTEST.COM');
    const result = await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
        saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
        const tests = path.join(root, 'tests');
        const report = path.join(out, 'observer.txt');
        const receipt = await observe(observer, 'guest', [path.join(bin, 'run16.exe'), tests, report, '--wait',
            path.join(tests, path.basename(probe)), '--observation-timeout-ms', '120000'], environment(root, bin), tests);
        const record = fs.readFileSync(report, 'utf8');
        assert(receipt.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record) &&
            fs.readFileSync(report + '.console.txt', 'utf8').includes('RAP-UNAVAILABLE-OK'), 'DOS RAP contract failed');
        return receipt;
    }, { testFiles: [probe], freshPackageIdentity: true, retireOwnedUsers: true });
    console.log('PASS native provider and corresponding DOS RAP/enum result');
    return { name: 'remote', nativeStatus: Number(status[1]), native, result, providerSha256: hashFile(provider), probeSha256: hashFile(probe) };
}

async function verifyGuestBoundary() {
    assert(TerminalObserver, 'Guest boundary requires the terminal observer');
    const terminal = fs.realpathSync(TerminalObserver);
    const names = { async: 'VDMPASY.COM', 'async-write': 'VDMPASW.COM', netapi: 'VDMNETAP.COM', message: 'VDMMSG.COM' };
    const modes = Modes?.split(',') ?? ['async', 'async-write', 'netapi'];
    assert(modes.length === new Set(modes).size && modes.every(mode => Object.hasOwn(names, mode)), 'Invalid guest boundary modes');
    if (modes.some(mode => mode.startsWith('async'))) {
        assert.equal(process.env.COMPUTERNAME?.toUpperCase(), 'NEKOGP4', 'Guest pipe probes require their recorded local machine name');
    }
    const cached = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/redir');
    if (!GuestProbes) await build('guest-build', ['guest-redir']);
    const probes = modes.map(mode => path.join(GuestProbes || cached, names[mode]));
    const cases = [];
    const terminalSha256 = hashFile(terminal);
    const started = performance.now();
    let preparationMs, lastModeEnded;
    await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
        const manifest = path.join(out, 'runtime-manifest.json');
        saveRuntimeManifest(root, manifest);
        const baseline = stageInventory(root);
        preparationMs = Math.round(performance.now() - started);
        const env = environment(root, bin);
        Object.assign(env, {
            TEST_RUNTIME_ROOT: root, MVDM_TEST_INITIAL_COMMAND: path.join(bin, 'COMMAND.COM'),
            PATH: path.join(process.env.SystemRoot, 'System32') + ';' + process.env.SystemRoot
        });

        for (const [index, mode] of modes.entries()) {
            fs.copyFileSync(manifest, path.join(out, mode + '-manifest.json'), fs.constants.COPYFILE_EXCL);
            const modeStarted = performance.now();
            const result = await observe(terminal, mode, ['80', '30', path.join(out, mode + '.raw'), '--vdmredir-' + mode], env, root);
            assert.equal(result.exit, 0, 'Guest redirector contract failed: ' + mode);
            const modeFinished = performance.now();
            // The terminal owns one job and pipe instance per invocation.
            // Prove the stage is ready to be used again before starting a new job.
            assert.equal(runtimePackageUsers(observer, root), '', 'Runtime survived the observer job: ' + mode);
            assert.deepEqual(stageInventory(root), baseline, 'Runtime files changed in mode: ' + mode);
            lastModeEnded = performance.now();
            cases.push({ name: mode, result, probeSha256: hashFile(probes[index]), terminalSha256,
                bodyMs: Math.round(modeFinished - modeStarted), resetMs: Math.round(lastModeEnded - modeFinished) });
            writeJson(path.join(out, 'result.json'), cases);
            console.log('PASS guest redirector ' + mode);
        }
    }, { testFiles: probes, freshPackageIdentity: true, retireOwnedUsers: true });
    const finished = performance.now();
    writeJson(path.join(out, 'timing.json'), { stages: 1, preparationMs,
        totalMs: Math.round(finished - started), cleanupMs: Math.round(finished - lastModeEnded),
        cases: cases.map(({ name, bodyMs, resetMs }) => ({ name, bodyMs, resetMs })) });
    return cases;
}

function stageInventory(root) {
    const entries = fs.readdirSync(root, { recursive: true, withFileTypes: true });
    return entries.map(entry => {
        const file = path.join(entry.parentPath, entry.name);
        const relative = path.relative(root, file);
        if (entry.isDirectory()) return relative + '/';
        assert(entry.isFile(), 'Unexpected stage entry: ' + relative);
        return relative + ':' + hashFile(file);
    }).sort();
}
