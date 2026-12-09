import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { OutputRoot, BuildCache = 'build/.ninja/msvc-x86-release/worker', PackageRoot, Observer } =
    fixtureOptions(['OutputRoot'], ['BuildCache', 'PackageRoot', 'Observer']);
assert(Boolean(PackageRoot) === Boolean(Observer), 'Supply PackageRoot and Observer together for the real DOS probes');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const cache = fs.realpathSync(path.resolve(repo, BuildCache));
const exe = path.join(cache, 'pic-reset-eoi-test.exe');
const map = exe + '.map';
const graph = path.join(cache, 'build.ninja');
const readText = file => fs.readFileSync(file, 'utf8');
const mapText = readText(map);
const owners = {
    ica_outb: 'original-softpc-system:ica.obj',
    ica_intack: 'original-softpc-system:ica.obj',
    RtcIntEoiHook: 'original-softpc-system:cmosnt.obj',
    MouseEoiHook: 'original-softpc-host-fixture-roots:nt_mouse.obj',
    FlushMouseEvents: 'original-softpc-host-fixture-roots:nt_event.obj'
};
for (const [symbol, owner] of Object.entries(owners)) {
    assert(mapText.split(/\r?\n/).some(line => line.trimEnd().endsWith(' ' + owner) && line.split(/\s+/).includes('_' + symbol)),
        'Wrong linked provider for ' + symbol);
}
const ninja = readText(graph);
assert.match(ninja, /\/DNTVDM\b/);
assert.match(ninja, /\/DCPU_40_STYLE\b/);
assert.doesNotMatch(ninja, /\/DCPU_30_STYLE\b/);
const inputs = [exe, map, graph, path.join(repo, 'src/mvdm-host/softpc.new/base/system/ica.c')]
    .map(file => ({ file, sha256: hashFile(file) }));
const stdout = path.join(out, 'native.stdout.txt');
const stderr = path.join(out, 'native.stderr.txt');
const native = await runOwned(exe, [], { stdout, stderr, timeout: 10000 });
assert.equal(native.exit, 0);
const text = readText(stdout) + '\n' + readText(stderr);
const markers = ['PIC_RESET_EOI assertions=24 failures=0',
    'PASS PIC reset retires pending and in-service master ownership',
    'PASS PIC reset retains controller-local cascade ownership',
    'PASS PIC reset distinguishes callback-requeued ownership',
    'PASS actual RTC reset cancellation and periodic requeue',
    'PASS actual mouse reset cancellation flushes without requeue'];
for (const witness of markers) assert(text.includes(witness), 'Missing fixture marker: ' + witness);
for (const { file, sha256 } of inputs) assert.equal(hashFile(file), sha256);
writeJson(path.join(out, 'result.json'), { native, markers, inputs, profile: 'x86 /MT NTVDM CCPU40' });
console.log('PASS PIC reset and EOI native boundary');

if (PackageRoot) {
    const observer = fs.realpathSync(Observer);
    requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    const build = await buildFixture(['x86', 'cpu-guest-probes'], { stdout: path.join(out, 'build.log') });
    assert.equal(build.exit, 0, 'PIC guest probe build failed');
    const input = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/cpu-integration/PICIRQ.COM');
    const source = path.join(repo, 'test/integration/observation/pic_reset_eoi_guest.asm');
    writeJson(path.join(out, 'guest-inputs.json'), [source, input, observer].map(file => ({ file, sha256: hashFile(file) })));
    const results = [];
    await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
        saveRuntimeManifest(root, path.join(out, 'manifest.json'));
        const tests = path.join(root, 'tests');
        const probe = path.join(tests, 'PICIRQ.COM');
        assert.equal(hashFile(probe), hashFile(input));
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
        for (const mode of ['control', 'reinit']) {
            const report = path.join(out, mode + '.txt');
            const args = [path.join(binary, 'run16.exe'), tests, report, '--wait', probe,
                ...(mode === 'reinit' ? ['R'] : []), '--observation-timeout-ms', '10000'];
            const result = await runOwned(observer, args, { cwd: tests, env, timeout: 20000,
                stdout: report + '.stdout', stderr: report + '.stderr' });
            const receipt = readText(report).split(/\r?\n/);
            assert(result.exit === 0 && receipt.includes('result=exited') && receipt.includes('exit=0x00000000'));
            assert.match(readText(report + '.console.txt'), /PIC-REAL-IRQ0-PASS/);
            results.push({ mode, exit: 0, witness: 'PIC-REAL-IRQ0-PASS' });
            console.log('PASS real DOS IRQ0 ' + mode);
        }
    }, { testFiles: [input], retireOwnedUsers: true });
    writeJson(path.join(out, 'guest-result.json'), results);
}
