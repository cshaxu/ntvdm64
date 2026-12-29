import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo, runOwned } from '../../support/fixture-process.mjs';
import { ownedDesktop } from '../../support/integration-process.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, OutputRoot, FullDeadlines, Surface } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'FullDeadlines', 'Surface']);
const out = leaf => path.join(OutputRoot, leaf);
const build = (...parts) => path.join(repo, 'build/.ninja', ...parts);
const fixture = (arch, file) => build('fixtures-' + arch, file + '.exe');
const read = name => fs.readFileSync(name, 'utf8');
const env = { ...process.env, ...ownedDesktop };
fs.mkdirSync(OutputRoot);

async function observe(name, image, cwd, args, code = 0, options = env) {
    const log = out(name + '.txt');
    const start = Date.now();
    const result = await runOwned(Observer, [image, cwd, log, ...args, '--observation-timeout-ms', '60000'],
        { cwd, env: options, timeout: 90000, stdout: log + '.out', stderr: log + '.err' });
    const record = read(log);
    assert.equal(result.exit, 0, record);
    assert.match(record, /^result=exited\r?$/m);
    assert.equal(Number(/^exit=(0x[\da-f]+)\r?$/im.exec(record)?.[1]), code, record);
    console.log('Terminal', name, 'ms', Date.now() - start);
    return log;
}

// Compare both producer widths to the Windows console, including split writes,
// complete frames, native and VGA projection, and byte-exact file/pipe output.
if (Surface === 'projection') {
    const report = out('palette');
    await observe('vt', build('msvc-x64-release/frontend/native-vt-fidelity.exe'), OutputRoot,
        [report, fixture('x86', 'native-vt-producer'), fixture('x64', 'native-vt-producer')]);
    for (const suffix of ['', '.x64']) assert.match(read(report + suffix), /^RESULT checks=[1-9]\d* failures=0\r?$/m);
    // Input return needs a fresh queue after geometry generated resize events.
    for (const [name, ...args] of [['presentation'], ['return', '--input-return']]) {
        const receipt = out(name + '.result');
        await observe(name, build('msvc-x64-release/worker/ntvwm-presentation-test.exe'), OutputRoot,
            [receipt, ...args, '--dedicated-console']);
        assert.match(read(receipt), /^NTVWM-PRESENTATION checks=[1-9]\d* failures=0 /m);
    }
} else await bridge();

async function bridge() {
    assert.equal(Surface, 'bridge');
    const peers = ['native-gui-startup-probe', 'frontend-gui-boundary-test', 'broker-frontend-bootstrap-test'];
    const testFiles = peers.map(name => build('msvc-x86-release/worker', name + '.exe'));
    await withPhysicalRuntimeStage(PackageRoot, Observer, async (root, bin) => {
        const image = name => path.join(bin, name + '.exe');
        const launcher = image('run16');
        const gui = image(peers[0]);
        const settings = { ...env, PATH: bin + ';' + path.join(env.SystemRoot, 'System32') };
        async function launch(name, args, code, vars = {}, target = launcher) {
            const log = await observe(name, target, root, args, code, { ...settings, ...vars });
            const screen = read(log + '.console.txt');
            assert.doesNotMatch(screen, /not recognized as an internal|Bad command or filename/i);
            return screen;
        }

        const host = out('windows.txt');
        const batch = path.join(repo, 'test/integration/native-console/frontend-segments.cmd');
        const history = await launch('segments', ['cmd.exe', '/d', '/c', batch, launcher,
            image(peers[1]), image(peers[2]), out('segments.out'), String(process.pid), gui,
            fixture('x64', 'native-host-root-probe')], 37,
            {HOST_ROOT_REPORT: host, NtvdmSystemRoot: 'C:\\wrong-root', MVDM_OBSERVER_SHORT_HISTORY: '1'});
        assert.match(history, /ROOT-SHELL-VISIBLE[^]*DOS-BEFORE-GUI[^]*GUI-SEGMENT-RETURN-37[^]*DOS-AFTER-GUI/);
        assert.match(history, /^# buffer=80,300/);
        assert.match(history, /prior shell output/);
        assert.match(history, /NATIVE-HOST-ROOT-PASS/);
        const rows = fs.readFileSync(host, 'utf16le').toLowerCase().split(/\r?\n/);
        for (const key of ['SYSTEMROOT', 'Windows', 'System']) {
            const dir = key === 'System' ? path.join(env.SystemRoot, 'System32') : env.SystemRoot;
            assert(rows.includes((key + '=' + dir).toLowerCase()), key);
        }

        // A detached GUI target must survive the text carrier and report its
        // own result when released. The explicit wait path returns that code.
        const full = FullDeadlines === '1';
        const resident = await launch('survival', [full ? '--survival-full' : '--survival'], 0, {}, gui);
        assert(resident.includes('PASS GUI-SURVIVAL-EXIT-37') && resident.includes('PASS GUI-RESIDENCY-' + (full ? 'True' : 'False')));
        assert.match(history, /GUI-RETURN-37/);
        assert.equal(history.match(/GUI-NO-FRONTEND-CAPABILITY/g)?.length, 4);
        const [before, inner, after] = ['BEFORE', 'INNER', 'AFTER'].map(label => {
            const ids = [...history.matchAll(new RegExp('FRONTEND-' + label + '=([1-9]\\d*)', 'g'))];
            assert.equal(ids.length, 1, history);
            return ids[0][1];
        });
        assert.equal(before, after);
        assert.notEqual(inner, before);
    }, {testFiles, testBesideBinary: true, retireOwnedUsers: true});
}
