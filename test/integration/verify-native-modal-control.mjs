import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const { Observer, BuildRoot } = fixtureOptions(['Observer', 'BuildRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const built = await buildFixture(['x86', 'native-modal-probes'], { stdout: path.join(out, 'build.txt') });
assert.equal(built.exit, 0, 'Native modal fixture build failed');

const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const image = path.join(out, 'native-modal-control.exe');
const peer = path.join(out, 'peer.exe');
fs.copyFileSync(path.join(cache, 'native-modal-control.exe'), image, fs.constants.COPYFILE_EXCL);
fs.copyFileSync(path.join(cache, 'native-modal-peer.exe'), peer, fs.constants.COPYFILE_EXCL);
const inputs = [fileURLToPath(import.meta.url), image, peer, observer,
    ...['native_modal_control.c', 'wow_native_modal_probe.c'].map(name => path.join(repo, 'test/integration/observation', name))]
    .map(file => ({ file, sha256: hashFile(file) }));
writeJson(path.join(out, 'inputs.json'), inputs);
const report = path.join(out, 'observer.txt');
const cancel = new AbortController();
const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
Object.assign(env, ownedDesktop);
let completed = false;
let observerPid;
const watching = runOwned(observer, [image, out, report, '--observation-timeout-ms', '60000'], {
    cwd: out, env, timeout: 70000, stdout: report + '.stdout', stderr: report + '.stderr', signal: cancel.signal,
    onSpawn: pid => { observerPid = pid; }
}).then(result => {
    completed = true;
    return { result };
}, error => {
    completed = true;
    return { error };
});
try {
    const deadline = Date.now() + 10000;
    let targetPid;
    while (!completed && Date.now() < deadline) {
        if (fs.existsSync(report)) targetPid = /^pid=(\d+)\r?$/m.exec(fs.readFileSync(report, 'utf8'))?.[1];
        if (observerPid && targetPid) break;
        await delay(50);
    }
    assert(!completed && observerPid && targetPid, 'Private observer did not start the native modal target');
    writeJson(path.join(out, 'target.json'), { image, observerPid, targetPid });
    const peerResult = await runOwned(peer, [targetPid, 'NTVDMConsoleTest-' + observerPid], {
        cwd: out, timeout: 65000, stdout: path.join(out, 'native.stdout.txt'), stderr: path.join(out, 'native.stderr.txt')
    });
    writeJson(path.join(out, 'native-process.json'), peerResult);
    assert.equal(peerResult.exit, 0, 'Native modal peer did not complete normally');
    const { result, error } = await watching;
    if (error) throw error;
    assert.equal(result.pid, observerPid);
    assert.equal(result.exit, 0);
    const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(receipt.includes('pid=' + targetPid) && receipt.includes('result=exited') && receipt.includes('exit=0x00000000'));
    const console = fs.readFileSync(report + '.console.txt', 'utf8');
    const witnesses = ['NATIVE_CONTROL MessageBox=1', 'NATIVE_CONTROL ShellAbout=1'];
    for (const witness of witnesses) assert(console.includes(witness), 'Missing actual modal return: ' + witness);
    for (const { file, sha256 } of inputs) assert.equal(hashFile(file), sha256);
    writeJson(path.join(out, 'result.json'), { exit: 0, witnesses, observer: result, peer: peerResult });
} finally {
    if (!completed) cancel.abort(new Error('Native modal experiment ended'));
    await watching;
}
console.log('PASS native MessageBox and ShellAbout; direct exit 0');
