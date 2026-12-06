import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { packageBinaryRoot, requirePrivateDesktop, saveRuntimeManifest, verifiedPackageManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

function buildInput(input) {
    const resolved = fs.realpathSync(input);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), resolved);
    assert(relative && relative !== '..' && !relative.startsWith('..' + path.sep) && !path.isAbsolute(relative),
        'Expected a build-owned input: ' + resolved);
    return resolved;
}

function receiverPackage(source, receiver, evidence) {
    const candidate = path.join(evidence, 'receiver-package');
    fs.cpSync(source, candidate, { recursive: true, errorOnExist: true, force: false });
    const target = path.join(packageBinaryRoot(candidate), 'ntcon.exe');
    fs.copyFileSync(receiver, target);
    const manifest = path.join(candidate, 'product-system32-manifest.json');
    const rows = JSON.parse(fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, ''));
    const row = rows.find(entry => entry.Name.toLowerCase() === 'ntcon.exe');
    assert(row, 'Missing NTCON manifest row');
    row.Sha256 = row.InputSha256 = hashFile(target);
    const image = fs.readFileSync(target);
    row.Machine = image.readUInt16LE(image.readUInt32LE(60) + 4);
    writeJson(manifest, rows);
    return candidate;
}

function verifyFrames(file, launcher) {
    let receiver;
    let frameSerial;
    for (const line of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
        const identity = /^RECEIVER pid=(\d+)$/.exec(line);
        if (identity) receiver = identity[1];
        const frame = /^FRAME serial=(\d+) width=(\d+) height=(\d+) depth=8 a=(\d+) b=(\d+) other=0 paletteA=([0-9a-f]+) paletteB=([0-9a-f]+) pid=(\d+)$/i.exec(line);
        if (frame) {
            const [, serial, width, height, countA, countB, paletteA, paletteB, pid] = frame;
            const half = Number(width) * Number(height) / 2;
            if (launcher && pid === receiver && pid !== launcher && Number(countA) === half &&
                Number(countB) === half && paletteA.toLowerCase() !== paletteB.toLowerCase()) frameSerial = BigInt(serial);
        }
        const text = /^TEXT serial=(\d+) result=0$/.exec(line);
        if (text && frameSerial !== undefined && BigInt(text[1]) > frameSerial) return;
    }
    assert.fail('Independent receiver did not report known pixels, distinct palette and later TEXT');
}

const { GuestProbe, Observer, PackageRoot, LogRoot, Receiver } =
    fixtureOptions(['GuestProbe', 'Observer', 'PackageRoot', 'LogRoot'], ['Receiver']);
const source = buildInput(PackageRoot);
const probeInput = buildInput(GuestProbe);
const observer = fs.realpathSync(Observer);
const receiver = Receiver && buildInput(Receiver);
const evidence = freshEvidence('LogRoot', ['--log-root', path.resolve(LogRoot)]);
requirePrivateDesktop(observer, path.join(evidence, 'environment.txt'));
const [manifestEntry] = verifiedPackageManifest(source);
saveRuntimeManifest(source, path.join(evidence, 'source-manifest.json'));
const inputs = receiver ? [observer, probeInput, receiver] : [observer, probeInput];
writeJson(path.join(evidence, 'inputs.json'), inputs.map(file => ({ path: file, sha256: hashFile(file) })));

await withPhysicalRuntimeStage(receiver ? receiverPackage(source, receiver, evidence) : source, observer, async (stage, binary) => {
    saveRuntimeManifest(stage, path.join(evidence, 'stage-manifest.json'));
    const probe = path.join(stage, 'tests', 'FRAME', path.basename(probeInput));
    const report = path.join(evidence, 'observer.txt');
    const frames = path.join(evidence, 'frames.txt');
    const env = Object.fromEntries(Object.entries(process.env)
        .filter(([key]) => !/^(MVDM_OBSERVER_|MVDM_TEST_FRAME_REPORT$|PATH$)/i.test(key)));
    Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
    if (receiver) env.MVDM_TEST_FRAME_REPORT = frames;
    const args = [path.join(binary, 'run16.exe'), stage, report, probe, '--observation-timeout-ms', '20000'];
    const result = await runOwned(observer, args, { cwd: stage, env, timeout: 30000,
        stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
    const record = fs.readFileSync(report, 'utf8');
    const lines = record.split(/\r?\n/);
    const screen = fs.readFileSync(report + '.console.txt', 'utf8');
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000') &&
        screen.includes('GRAPHICS_FRAME_RETURN_OK'), 'Guest did not complete graphics-to-text and return 0');
    if (receiver) verifyFrames(frames, /^pid=(\d+)/m.exec(record)?.[1]);
    writeJson(path.join(evidence, 'result.json'), {
        sourcePackageId: manifestEntry.packageId, stage, instrumentedReceiver: Boolean(receiver), guestExit: 0,
    });
    console.log(receiver ? 'PASS independent receiver captured graphics and retired it on TEXT' :
        'PASS product graphics-to-text return and guest exit');
}, { freshPackageIdentity: true, testFiles: [probeInput], testSubdirectory: 'FRAME', retireOwnedUsers: true });
