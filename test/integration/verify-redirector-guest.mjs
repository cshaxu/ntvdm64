import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { limitGates } from '../support/gate-budget.mjs';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';
import { verifyDlc } from './verify-dlc-provider-boundary.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest } from './observation/runtime-package.mjs';

if (import.meta.main) await verifyRedirector(fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case'], ['TerminalObserver', 'GuestProbes', 'Provider', 'ExpectedEnumStatus', 'Slots']));

export async function verifyRedirector({ PackageRoot, Observer, TerminalObserver, GuestProbes, Provider, OutputRoot, Case, ExpectedEnumStatus, Slots = '1' }, lease) {
    assert(['1', '2'].includes(Slots));
    assert(['remote', 'guest-boundary', 'all'].includes(Case), 'Select remote, guest-boundary or all');
    const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const observer = fs.realpathSync(Observer);
    const desktop = () => requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    if (!lease) desktop();
    const redir = GuestProbes || path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/redir');
    if (!GuestProbes) await build('guest-build', ['guest-redir']);
    if (Case === 'guest-boundary') await withDosProbeSession(PackageRoot, observer, verifyGuestBoundary);
    else {
        const remote = Case === 'all' ? freshEvidence('OutputRoot',
            ['--output-root', path.join(path.dirname(out), 'dos-redirector-remote')]) : out;
        writeJson(path.join(remote, 'result.json'), [await verifyRemote(remote)]);
    }

    async function build(label, args, folder = out) {
        assert.equal((await buildFixture(['x86', ...args], { stdout: path.join(folder, label + '.log') })).exit, 0, label + ' failed');
    }

    function environment(root, bin) {
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
            !/^(?:MVDM_OBSERVER_|MVDM_TEST_DIRECT_CMD$|TEST_RUNTIME_ROOT$|MVDM_TEST_INITIAL_COMMAND$|PATH$|TEMP$|TMP$)/i.test(key)));
        const system = process.env.SystemRoot;
        Object.assign(env, { PATH: bin + ';' + path.join(system, 'System32') + ';' + system, TEMP: root, TMP: root,
            ...ownedDesktop });
        return env;
    }

    function observe(image, name, args, env, cwd, folder = out) {
        return runOwned(image, args, { cwd, env, timeout: 130000,
            stdout: path.join(folder, name + '.stdout'), stderr: path.join(folder, name + '.stderr') });
    }

    async function verifyRemote(remote) {
        if (!Provider) await build('provider-build', ['redirector-server-enum'], remote);
        const provider = Provider ? fs.realpathSync(Provider) : path.join(repo, 'build/.ninja/msvc-x86-release/worker/remote-provider-test.exe');
        const output = path.join(remote, 'provider.txt');
        const probe = path.join(redir, 'RAPTEST.COM');
        // Both probes drain on failure. A single-slot run must also execute both.
        const probeSlot = lease ?? limitGates(run => run(), Number(Slots));
        const pair = await Promise.allSettled([
            probeSlot(() => runOwned(provider, ['--native-enum'], {cwd:remote, timeout:120000, stdout:output, stderr:path.join(remote, 'provider.stderr')}), 'native-enum'),
            probeSlot(() => {
                if (lease) desktop();
                return withDosProbeSession(PackageRoot, observer, session => verifyGuests(session, probe, remote));
            }, 'dos-enum')
        ]);
        const [native, {result, guestStatus}] = pair.map(item => {
            if (item.status === 'rejected') throw item.reason;
            return item.value;
        });
        assert.equal(native.exit, 0, 'Native remote provider contract failed');
        const status = fs.readFileSync(output, 'utf8').match(/^LOCAL_ENUM_STATUS=(\d+)\r?$/m);
        assert(status, 'Native enumeration status missing');
        const nativeStatus = Number(status[1]);
        if (ExpectedEnumStatus !== undefined) assert.equal(Number(ExpectedEnumStatus), nativeStatus);
        assert.equal(guestStatus, nativeStatus, 'DOS and native enumeration differ');
        console.log('PASS native provider and corresponding DOS RAP/enum result');
        return { name: 'remote', nativeStatus, native, result, providerSha256: hashFile(provider), probeSha256: hashFile(probe) };
    }

    async function verifyGuests(session, probe, remote) {
        if (Case === 'all') {
            await verifyGuestBoundary(session);
            const input = path.join(redir, 'VDMDLC.COM');
            await session([input], (root, bin) =>
                verifyDlc(root, bin, input, observer, path.join(path.dirname(out), 'dos-dlc')));
        }
        return session([probe], async (root, bin) => {
            saveRuntimeManifest(root, path.join(remote, 'runtime-manifest.json'));
            const tests = path.join(root, 'tests');
            const report = path.join(remote, 'observer.txt');
            const result = await observe(observer, 'guest', [path.join(bin, 'run16.exe'), tests, report, '--wait',
                path.join(tests, path.basename(probe)), '--observation-timeout-ms', '120000'], environment(root, bin), tests, remote);
            const record = fs.readFileSync(report, 'utf8');
            assert(result.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000000\r?$/m.test(record),
                'DOS RAP contract failed');
            const guest = fs.readFileSync(report + '.console.txt', 'utf8')
                .match(/RAP-UNAVAILABLE-OK 96 calls; local wksta OK; enum=([0-9A-F]{4})/);
            assert(guest, 'DOS enumeration status missing');
            return { result, guestStatus: parseInt(guest[1], 16) };
        });
    }

    async function verifyGuestBoundary(session) {
        assert(TerminalObserver, 'Guest boundary requires the terminal observer');
        const terminal = fs.realpathSync(TerminalObserver);
        const names = ['VDMPASY', 'VDMPASW', 'VDMNETAP', 'VDMMSG', 'VDMPRDR', 'VDMPTX', 'VDMPCAL',
            'VDMPTMO', 'VDMMAIL', 'VDMNEI', 'VDMUSE', 'VDMWKSTA', 'VDMWKSS', 'VDMSVC', 'VDMNETB'];
        const probes = names.map(name => path.join(redir, name + '.COM'));
        const started = performance.now();
        const result = await session(probes, async (root, bin) => {
            const manifest = path.join(out, 'runtime-manifest.json');
            saveRuntimeManifest(root, manifest);
            const baseline = stageInventory(root);
            const env = environment(root, bin);
            Object.assign(env, {
                TEST_RUNTIME_ROOT: root, MVDM_TEST_INITIAL_COMMAND: path.join(bin, 'COMMAND.COM'),
                PATH: path.join(root, 'tests') + ';' + env.PATH
            });

            const receipt = await observe(terminal, 'redir', ['80', '30', path.join(out, 'redir.raw'), '--vdmredir'], env, root);
            assert.equal(receipt.exit, 0, 'Guest redirector contract failed');
            assert.equal(runtimePackageUsers(observer, root), '', 'Runtime survived the observer job');
            assert.deepEqual(stageInventory(root), baseline, 'Runtime files changed');
            return receipt;
        });
        const inputs = probes.map(file => ({file:path.basename(file), sha256:hashFile(file)}));
        console.log('PASS guest redirector', inputs.length, 'probes');
        writeJson(path.join(out, 'result.json'), [{ name:'guest-boundary', result, inputs,
            terminalSha256:hashFile(terminal), totalMs:Math.round(performance.now() - started) }]);
    }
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
