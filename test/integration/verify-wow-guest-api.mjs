import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { verifyClientView, verifyUserProfile } from './observation/verify-wow32-client-view-gap.mjs';

const guests = { kerning: 'KERNTEST', palette: 'PALTEST', embedding: 'EMBTEST', controls: 'CTLPROBE' };
const { Case, PackageRoot, OutputRoot, Observer, ExpectStall } = fixtureOptions(
    ['Case', 'PackageRoot', 'OutputRoot'], ['Observer', 'ExpectStall']);
assert(Case === 'all' || Object.hasOwn(guests, Case), 'Unknown WOW guest API case');
assert(ExpectStall === undefined || (ExpectStall === '1' && Case === 'embedding'), 'ExpectStall applies only to the embedding control');
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const packageRoot = fs.realpathSync(PackageRoot);
const packageHash = hashFile(path.join(packageRoot, 'product-system32-manifest.json'));

async function build(arch, target) {
    const result = await buildFixture([arch, target], { stdout: path.join(out, target + '-build.log') });
    assert.equal(result.exit, 0, target + ' build failed');
}
function words(bytes, offset, names) {
    return Object.fromEntries(names.map((name, index) => [name, bytes.readUInt16LE(offset + 2 * index)]));
}
function marker(bytes, offset, expected) {
    assert.equal(bytes.toString('ascii', offset, offset + 4), expected, 'Invalid guest API report');
}
function verifyControls(bytes, destination, lifetime) {
    assert.equal(bytes.length % 38, 0, 'Truncated control checkpoint');
    const fields = ['phase', 'errors', 'created', 'button', 'single', 'multi', 'list', 'combos', 'menus', 'destroyed',
        'leaving', 'task', 'wordCalls', 'wordNested', 'wordActions', 'scroll', 'drop'];
    const records = Array.from({ length: bytes.length / 38 }, (_, index) => {
        const offset = index * 38;
        marker(bytes, offset, 'CTL1');
        return words(bytes, offset + 4, fields);
    });
    writeJson(path.join(destination, 'records.json'), records);
    const failed = records.find(row => row.errors !== 0);
    if (failed) assert.fail(`Control error 0x${failed.errors.toString(16)} after phase ${failed.phase}`);
    assert.equal(records.length, 9, 'Incomplete controls report');
    assert(records.every((row, index) => row.phase === index && row.errors === 0), 'Control phases failed');
    const last = records.at(-1);
    assert(last.created === 14 && last.destroyed === 12 && last.leaving === 2 &&
        last.button === 1 && last.single === 1 && last.multi === 1 && last.list === 1 &&
        last.scroll === 1 && last.combos === 3 && last.drop === 2 && last.menus === 1 &&
        last.wordCalls && last.wordNested === last.wordCalls && (last.wordActions & 3) === 3,
        'Controls behavior incomplete');
    assert(last.task && records.every(row => row.task === last.task), 'Control task changed');
    const task = last.task.toString(16).padStart(8, '0');
    const retirement = new RegExp('^\\d+ TaskRetirement .*task=' + task + ' stage=complete status=0\\r?$', 'gim');
    assert.equal([...lifetime.matchAll(retirement)].length, 1, 'Control task did not retire exactly once');
    return { records };
}
function verifyEmbedding(bytes, observation) {
    assert([12, 24].includes(bytes.length), 'Invalid embedding receipt length');
    const offset = bytes.length - 12;
    marker(bytes, 0, 'EMB1');
    marker(bytes, offset, 'EMB1');
    const row = { ...words(bytes, offset + 4, ['phase', 'errors', 'returned', 'registryBytes']),
        recordBytes: bytes.length, expectedStall: Boolean(ExpectStall) };
    if (ExpectStall) {
        assert(row.phase === 1 && row.errors === 0 && bytes.length === 12 && observation.includes('result=timeout'),
            'Expected pre-fix enumeration stall was not observed');
    } else {
        assert(row.phase === 2 && row.errors === 0 && row.registryBytes === 6 && bytes.length === 24,
            'Embedding guest did not complete');
    }
    return row;
}

if (!Observer && Case !== 'controls') await build('x64', 'observation-tools');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
await build('x86', 'guest-api');
for (const selected of Case === 'all' ? Object.keys(guests) : [Case]) {
    const destination = Case === 'all' ? path.join(out, selected) : out;
    if (destination !== out) fs.mkdirSync(destination);
    const name = guests[selected];
    const image = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api', name + '.EXE');
    await withPhysicalRuntimeStage(packageRoot, observer, async (runtime, binary) => {
        let user;
        if (selected === 'controls') {
            verifyClientView(repo);
            user = verifyUserProfile(repo, path.join(binary, 'USER.EXE')).sha256;
        }
        if (selected === 'embedding') assert(!fs.existsSync(path.join(binary, 'NTVDM.REG')), 'Expected no shadow registry');
        const tests = path.join(runtime, 'tests');
        const report = path.join(destination, 'observer.txt');
        const trace = path.join(destination, 'lifetime.txt');
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
            path.join(tests, name + '.EXE'), '--observation-timeout-ms', '30000'], {
            timeout: 45000, stdout: path.join(destination, 'observer.stdout'), stderr: path.join(destination, 'observer.stderr'),
            env: { ...process.env, TEMP: runtime, TMP: runtime,
                ...(selected === 'controls' ? { MVDM_WOW_WINDOW_TRACE_PATH: trace } : {}),
                PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'), ...privateDesktop }
        });
        writeJson(path.join(destination, 'observer-process.json'), result);
        let lifetime = '';
        if (selected === 'controls' && result.exit === 0) {
            // run16 can return before the Win16 task has retired its remaining children.
            const deadline = Date.now() + 10000;
            do {
                if (fs.existsSync(trace)) lifetime = fs.readFileSync(trace, 'utf8');
                if (/TaskRetirement .* (?:stage=complete |task=00000000 stage=)/.test(lifetime)) break;
                await new Promise(resolve => setTimeout(resolve, 50));
            } while (Date.now() < deadline);
        }
        const binaryReport = path.join(destination, 'report.bin');
        fs.copyFileSync(path.join(tests, name + '.BIN'), binaryReport);
        const bytes = fs.readFileSync(binaryReport);
        const observation = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        if (!ExpectStall) assert(result.exit === 0 && observation.includes('result=exited') &&
            observation.includes('exit=0x00000000'), 'Guest failed ordinary exit');
        let row;
        if (selected === 'controls') row = verifyControls(bytes, destination, lifetime);
        else if (selected === 'embedding') row = verifyEmbedding(bytes, observation);
        else {
            assert.equal(bytes.length, 12, 'Invalid guest API receipt length');
            marker(bytes, 0, selected === 'kerning' ? 'KRN1' : 'PAL1');
            row = words(bytes, 4, ['errors', 'count', 'requested', 'returned']);
            assert(row.errors === 0 && row.count && row.returned === row.count && row.requested === row.count + 3,
                'Guest API output failed');
        }
        writeJson(path.join(destination, 'result.json'), { ...row, user, package: packageHash,
            wow: hashFile(path.join(binary, 'WOW32.DLL')), worker: hashFile(path.join(binary, 'ntvdm.exe')), pass: true });
    }, { testFiles: [image], retireOwnedUsers: true });
    console.log('PASS WOW guest API ' + selected);
}
