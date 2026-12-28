import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot } = fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const build = await buildFixture(['x86', 'guest-lfn'], { stdout: path.join(out, 'build.log') });
assert.equal(build.exit, 0, 'LFN fixture assembly failed');
const env = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
    path.join(out, 'environment-process.json'));
Object.assign(env, privateDesktop);

const results = [];
try {
    await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
        const guests = [];
        async function awaitSearches(expectedGuests) {
            const deadline = Date.now() + 20000;
            do {
                let ready = true;
                for (const guest of expectedGuests) {
                    assert(!guest.completed, guest.kind + ' exited before the concurrent barrier');
                    if (fs.statSync(guest.ready, { throwIfNoEntry: false })?.size !== 4) ready = false;
                }
                if (ready) return;
                await delay(25);
            } while (Date.now() < deadline);
            throw new Error('Concurrent LFN barrier timeout');
        }
        try {
            for (const kind of ['COM', 'EXE']) {
                const probe = path.join(repo, kind === 'COM' ? 'assets/test' : 'build/.ninja/fixtures-x86/guest-probes/lfn', 'LFNTEST.' + kind);
                const work = path.join(runtime, 'tests', 'LFN' + kind);
                const evidence = path.join(out, kind);
                fs.mkdirSync(work, { recursive: true });
                fs.mkdirSync(evidence);
                const image = path.join(work, path.basename(probe));
                fs.copyFileSync(probe, image);
                saveRuntimeManifest(runtime, path.join(evidence, 'manifest.json'));
                writeJson(path.join(evidence, 'inputs.json'), [probe, fileURLToPath(import.meta.url),
                    path.join(repo, 'src/addon/test/observation/guest_lfn_probe.asm')].map(file => ({ file, sha256: hashFile(file) })));
                const log = path.join(evidence, 'observer.txt');
                const guest = { kind, work, evidence, log, ready: path.join(work, 'READY.BIN'), completed: false };
                guest.run = runOwned(observer, [path.join(binary, 'run16.exe'), work, log,
                    '--wait', image, '--observation-timeout-ms', '45000'], {
                    env, stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr'),
                    timeout: 50000
                }).then(result => {
                    guest.completed = true;
                    writeJson(path.join(evidence, 'process.json'), result);
                    return { result };
                }).catch(error => {
                    guest.completed = true;
                    return { error };
                });
                guests.push(guest);
                // Establish one broker before overlapping the two live searches.
                if (guests.length === 1) await awaitSearches(guests);
            }
            await awaitSearches(guests);
            for (const guest of guests) {
                const handles = fs.readFileSync(guest.ready);
                assert.notEqual(handles.readUInt16LE(0), handles.readUInt16LE(2), 'Search handles alias');
                fs.copyFileSync(guest.ready, path.join(guest.evidence, 'READY.BIN'));
            }
            writeJson(path.join(out, 'concurrency.json'), { simultaneouslyReady: 2, handlesPerGuest: 2,
                scope: 'Independent DOS and WOW workers' });
            for (const guest of guests) fs.writeFileSync(path.join(guest.work, 'GO'), '', { flag: 'wx' });
            for (const guest of guests) {
                const { result, error } = await guest.run;
                if (error) throw error;
                assert.equal(result.exit, 0, 'LFN observer failed');
                const log = fs.readFileSync(guest.log, 'utf8');
                assert(/^result=exited\r?$/m.test(log) && /^exit=0x00000000\r?$/m.test(log), 'LFN guest did not exit normally');
                const report = path.join(guest.evidence, 'RESULT.BIN');
                fs.copyFileSync(path.join(guest.work, 'RESULT.BIN'), report);
                const bytes = fs.readFileSync(report);
                assert(bytes.length === 652 && bytes.toString('ascii', 0, 4) === 'LFN1' && bytes.readUInt16LE(4) === 7,
                    'LFN operation sequence failed');
                const codepage = bytes.readUInt16LE(650);
                assert([437, 850].includes(codepage), 'Non-ASCII fixture requires guest CP437/850');
                const expected = Buffer.from('Long file caf\x82 renamed by guest.txt\0', 'latin1');
                assert.deepEqual(bytes.subarray(54, 54 + expected.length), expected, 'LFN enumeration OEM bytes differ');
                assert(!fs.existsSync(path.join(guest.work, 'Long directory created by guest')), 'LFN directory cleanup incomplete');
                results.push({ kind: guest.kind, codepage, exit: 0, phase: 7, enumerationOemBytes: 'exact', result: 'PASS' });
            }
        } finally {
            await Promise.all(guests.map(guest => guest.run));
        }
    }, { retireOwnedUsers: true });
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), error.stack + '\n');
    throw error;
}
writeJson(path.join(out, 'result.json'), results);
console.log('PASS DOS and WOW LFN, concurrent searches, exact OEM name bytes and normal exit');
