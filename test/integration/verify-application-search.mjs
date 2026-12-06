import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Probe, Observer, RunRoot, Case = 'all' } =
    fixtureOptions(['PackageRoot', 'RunRoot'], ['Probe', 'Observer', 'Case']);
assert(['all', 'search', 'handoff'].includes(Case), 'Unknown application search suite');
const root = freshEvidence('RunRoot', ['--run-root', path.resolve(repo, RunRoot)]);
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
if (!Probe) {
    const built = await buildFixture(['x64', 'native-payload-probes'], { stdout: path.join(root, 'build.log') });
    assert.equal(built.exit, 0, 'Application identity probe build failed');
}
const probe = fs.realpathSync(Probe ?? path.join(repo, 'build/.ninja/fixtures-x64/application-search-identity.exe'));
const probeHash = hashFile(probe);
const baseEnv = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
    !/^(PATH$|SEARCH_IDENTITY_REPORT$|NtvdmSystemRoot$|MVDM_OBSERVER_)/i.test(key)));
const results = [];

function copyProbe(file) {
    fs.copyFileSync(probe, file, fs.constants.COPYFILE_EXCL);
    assert.equal(hashFile(file), probeHash, 'Copied probe identity differs');
}

function checkPath(report, expected) {
    const image = fs.readFileSync(report, 'utf16le').replace(/^\uFEFF/, '');
    assert.equal(image.toLowerCase(), expected.toLowerCase(), 'Wrong image selected');
    return image;
}

async function search(stage, binary) {
    const out = path.join(root, 'search');
    fs.mkdirSync(out);
    saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
    const cwd = path.join(out, 'cwd space');
    const first = path.join(out, 'path-first');
    const second = path.join(out, 'path-\u4e8c');
    for (const dir of [cwd, first, second]) fs.mkdirSync(dir);
    const leaf = 'search-identity.exe';
    for (const dir of [stage, cwd, first, second]) copyProbe(path.join(dir, leaf));
    for (const [dir, name] of [[first, 'directory-first.exe'], [second, 'directory-first.com'],
        [cwd, 'suffix.com'], [cwd, 'suffix.exe']]) copyProbe(path.join(dir, name));

    const regularPath = first + ';' + second;
    async function run(name, argument, expected, { value = regularPath, workdir = cwd, unset = false } = {}) {
        const report = path.join(out, name + '.image.txt');
        const env = { ...baseEnv, SEARCH_IDENTITY_REPORT: report, NtvdmSystemRoot: 'C:\\not-the-package' };
        if (!unset) env.PATH = value;
        const result = await runOwned(path.join(binary, 'run16.exe'), ['--wait', argument], {
            cwd: workdir, env, timeout: 20000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        if (expected) assert.equal(result.exit, 37, 'Application did not run: ' + name);
        else assert(result.exit !== 0 && !fs.existsSync(report), 'Unexpected image fallback: ' + name);
        const actual = expected ? checkPath(report, expected) : 'not executed';
        results.push({ case: name, exit: result.exit, image: actual, expected });
        console.log('PASS ' + name);
    }

    const relative = path.parse(cwd).root.slice(0, 2);
    const com = path.join(cwd, 'suffix.com');
    await run('cwd-before-package-and-path', leaf, path.join(cwd, leaf));
    await run('explicit-second', path.join(second, leaf), path.join(second, leaf));
    await run('suffix-com-before-exe', 'suffix', com);
    await run('explicit-suffix-exe', 'suffix.exe', path.join(cwd, 'suffix.exe'));
    await run('relative-explicit', '.\\suffix', com);
    await run('drive-relative', relative + 'suffix', com);
    await run('explicit-missing-never-path', '.\\directory-first.exe');
    await run('drive-relative-missing-never-path', relative + 'directory-first.exe');
    await run('directory-before-extension', 'directory-first', path.join(first, 'directory-first.exe'));
    fs.unlinkSync(path.join(cwd, leaf));
    await run('first-path-not-package', leaf, path.join(first, leaf));
    await run('reverse-path-unicode', leaf, path.join(second, leaf), { value: second + ';' + first });
    await run('empty-path-does-not-find-package', leaf, undefined, { value: '' });
    await run('unset-path-does-not-find-package', leaf, undefined, { unset: true });
    await run('empty-path-cwd-still-valid', 'suffix', com, { value: '' });
    await run('quoted-and-empty-path-entries', leaf, path.join(second, leaf), { value: ';"' + second + '";;' + first + ';' });
    await run('package-explicit-path', leaf, path.join(stage, leaf), { value: stage + ';' + first });
    await run('package-ordinary-cwd', leaf, path.join(stage, leaf), { value: '', workdir: stage });
}

async function handoff(stage, binary) {
    const out = path.join(root, 'handoff');
    fs.mkdirSync(out);
    requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
    const tests = path.join(stage, 'tests');
    fs.mkdirSync(tests, { recursive: true });
    const image = path.join(tests, 'SEARCH.EXE');
    const batch = path.join(tests, 'STREAM.CMD');
    copyProbe(image);
    fs.writeFileSync(batch, '@echo off\r\necho S3_INTERNAL_STDOUT\r\necho S3_INTERNAL_STDERR 1>&2\r\nexit /b 0\r\n',
        { encoding: 'ascii', flag: 'wx' });
    for (const [name, args] of [['internal-interpreter', ['cmd', '/c', batch]], ['dos-selected-native', ['SEARCH.EXE']]]) {
        const report = path.join(out, name + '.txt');
        const identity = path.join(out, name + '.image.txt');
        const env = { ...baseEnv, PATH: path.join(process.env.SystemRoot, 'System32'), SEARCH_IDENTITY_REPORT: identity,
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_SHORT_HISTORY: '1' };
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), tests, report,
            path.join(binary, 'COMMAND.COM'), '/c', ...args, '--observation-timeout-ms', '20000'], {
            cwd: tests, env, timeout: 30000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Handoff failed: ' + name);
        if (name === 'internal-interpreter') {
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            assert(screen.includes('S3_INTERNAL_STDOUT') && screen.includes('S3_INTERNAL_STDERR'));
            results.push({ case: name, exit: 0, stdout: true, stderr: true });
        } else {
            // COMMAND can return before the selected GUI writes its own receipt.
            const deadline = Date.now() + 5000;
            const bytes = Buffer.byteLength(image, 'utf16le');
            while ((fs.statSync(identity, { throwIfNoEntry: false })?.size ?? 0) < bytes && Date.now() < deadline) {
                await delay(50);
            }
            results.push({ case: name, exit: 0, image: checkPath(identity, image) });
        }
        console.log('PASS ' + name);
    }
}

for (const [name, run] of [['search', search], ['handoff', handoff]]) {
    if (Case === 'all' || Case === name) {
        await withPhysicalRuntimeStage(PackageRoot, observer, run, { freshPackageIdentity: true, retireOwnedUsers: true });
    }
}
assert.equal(hashFile(probe), probeHash);
writeJson(path.join(root, 'results.json'), { probeHash, results });
