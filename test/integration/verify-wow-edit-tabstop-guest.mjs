import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, verifiedPackageManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { ProbePath, OutputRoot, PackageRoot, Observer, WowMap, WowDll } =
    fixtureOptions(['OutputRoot', 'PackageRoot', 'Observer', 'WowMap', 'WowDll'], ['ProbePath']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const packageRoot = fs.realpathSync(PackageRoot);
const manifest = verifiedPackageManifest(packageRoot);
const wow = manifest.find(row => row.name.toLowerCase() === 'wow32.dll');
assert(wow && hashFile(WowDll) === wow.sha256.toUpperCase(), 'Build/package identity mismatch');
const map = fs.readFileSync(WowMap, 'utf8');
const base = map.match(/Preferred load address is ([0-9a-f]+)/i);
const symbol = map.match(/^\s*[0-9a-f]+:[0-9a-f]+\s+_W32WordBreakProc\s+([0-9a-f]+)\s+wuman(?:\.c)?\.obj\s*$/im);
assert(base && symbol, 'Expected exact word-break provider map');
const rva = parseInt(symbol[1], 16) - parseInt(base[1], 16);
assert(rva > 0 && rva <= 0x7fffffff);
writeJson(path.join(out, 'identity.json'), { mapSha256: hashFile(WowMap), buildWowSha256: hashFile(WowDll), package: wow, rva });
if (!ProbePath) await build('x86', 'guest-api');
const source = fs.realpathSync(ProbePath ?? path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api/TABTEST.EXE'));
const probe = path.join(out, 'TABTEST.EXE');
fs.copyFileSync(source, probe, fs.constants.COPYFILE_EXCL);
await build('x64', 'tabstop-reader');
const reader = path.join(repo, 'build/.ninja/fixtures-x64/tabstop-reader.exe');
const result = await withPhysicalRuntimeStage(packageRoot, observer, observe, {
    testFiles: [probe], retireOwnedUsers: true
});
writeJson(path.join(out, 'result.json'), result);
console.log('PASS guest tab-stop set/reset and stable word-break value');

async function build(arch, target) {
    assert.equal((await buildFixture([arch, target], { stdout: path.join(out, target + '-build.log') })).exit, 0, target + ' build failed');
}

function logs(name) {
    return { stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr') };
}

async function observe(root, bin) {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const cwd = path.join(root, 'tests');
    const report = path.join(out, 'observer.txt');
    const guest = path.join(cwd, 'TABTEST.BIN');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$|TEMP$|TMP$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'), TEMP: root, TMP: root,
        ...privateDesktop });
    const control = new AbortController();
    let stopped = false;
    const running = runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report, '--wait', path.join(cwd, 'TABTEST.EXE'),
        '--observation-timeout-ms', '40000'], { ...logs('observer'), cwd, env, timeout: 45000, signal: control.signal })
        .then(receipt => ({ receipt }), error => ({ error })).finally(() => { stopped = true; });
    const snapshots = [];
    try {
        for (const [index, required] of [138, 184].entries()) {
            const stage = index + 1;
            const deadline = Date.now() + 30000;
            let bytes;
            do {
                bytes = fs.statSync(guest, { throwIfNoEntry: false })?.size ?? 0;
                if (bytes >= required || stopped) break;
                await delay(100);
            } while (Date.now() < deadline);
            assert(bytes >= required, 'Guest did not reach stage ' + stage);
            const worker = path.join(bin, 'ntvdm.exe');
            const rows = runtimePackageUsers(observer, root).split(/\r?\n/).map(line => line.split('\t'))
                .filter(([, image]) => image?.toLowerCase() === worker.toLowerCase());
            assert.equal(rows.length, 1, 'Expected one owned WOW worker');
            const [pid] = rows[0];
            const log = 'tabstop-stage-' + stage;
            const captured = await runOwned(reader, [pid, worker, rva.toString(16)], { ...logs(log), cwd, timeout: 10000 });
            assert.equal(captured.exit, 0, 'Word-break snapshot failed');
            const match = fs.readFileSync(logs(log).stdout, 'utf8').trim().match(/^pid=(\d+) base=([0-9a-f]+) value=([0-9a-f]{8})$/i);
            assert(match && match[1] === pid, 'Snapshot identity did not match the owned worker');
            snapshots.push({ stage, pid: Number(pid), image: worker, moduleBase: match[2], rva,
                wordBreak: parseInt(match[3], 16), recordSize: bytes, nonAtomic: true });
            fs.writeFileSync(path.join(out, 'memory.json'), JSON.stringify(snapshots, null, 2) + '\n');
            fs.writeFileSync(path.join(cwd, 'TABGO' + stage), 'x', { flag: 'wx' });
        }
        const { receipt, error } = await running;
        if (error) throw error;
        const [first, last] = snapshots;
        assert(first.pid === last.pid && first.moduleBase === last.moduleBase && first.wordBreak === last.wordBreak,
            'Tab-stop changed the word-break global or worker identity');
        const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(receipt.exit === 0 && record.includes('result=exited') && record.includes('exit=0x00000000'), 'Guest did not exit successfully');
        const data = fs.readFileSync(guest);
        fs.copyFileSync(guest, path.join(out, 'guest-report.bin'), fs.constants.COPYFILE_EXCL);
        assert(data.length >= 230 && data.length % 46 === 0, 'Invalid guest record extent');
        const records = [];
        for (let offset = 0; offset < data.length; offset += 46) {
            assert.equal(data.toString('ascii', offset, offset + 4), 'CTL1', 'Invalid guest record');
            const row = { phase: data.readUInt16LE(offset + 4), errors: data.readUInt16LE(offset + 6),
                tabstop: data.readUInt32LE(offset + 38), reset: data.readUInt32LE(offset + 42) };
            assert.equal(row.errors, 0, 'Guest control reported failure');
            records.push(row);
        }
        const final = records.at(-1);
        assert(final.phase === 3 && final.tabstop === 1 && final.reset === 1, 'Guest set/reset checks did not finish');
        return { snapshots, records, launcherExit: 0, probeSha256: hashFile(probe), readerSha256: hashFile(reader),
            stagedWow32Sha256: hashFile(path.join(bin, 'WOW32.DLL')) };
    } finally {
        if (!stopped) control.abort();
        await running;
    }
}
