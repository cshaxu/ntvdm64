import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';

const options = fixtureOptions(['Suite', 'OutputRoot'], ['BuildRoot', 'NativeBuild', 'ReleaseRoot', 'Observer', 'Cases']);
const { Suite: suite } = options;
const suites = ['frontend-base', 'vm-frontends', 'commands', 'window-library', 'broker-protocol', 'native-worker'];
assert(suite === 'all' || suites.includes(suite), 'Unknown component fixture suite');
const output = freshEvidence('OutputRoot', ['--output-root', options.OutputRoot]);
const worker = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const results = [];

function builtRoot(input, fallback) {
    const directory = fs.realpathSync(input ?? fallback);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), directory);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..',
        'Use an image directory inside this worktree build tree');
    return directory;
}
async function build(target) {
    const result = await buildFixture(['x86', target], {
        stdout: path.join(output, target + '.build.log'), stderr: path.join(output, target + '.build.err')
    });
    assert.equal(result.exit, 0, target + ' build failed');
}
async function run(name, image, args = [], { expected = 0, timeout = 60000, pattern, observer } = {}) {
    const stdout = path.join(output, name + '.stdout');
    const report = path.join(output, name + '.observer');
    const cwd = path.dirname(image);
    const result = await runOwned(observer ?? image, observer ? [image, cwd, report, ...args, '--observation-timeout-ms', '60000'] : args, {
        cwd, stdout, stderr: path.join(output, name + '.stderr'), timeout,
        env: observer ? { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' } : process.env
    });
    results.push({ name, image, sha256: hashFile(image), expected, ...result });
    writeJson(path.join(output, 'results.json'), results);
    assert.equal(result.exit, expected, name + ' failed');
    if (pattern) assert(fs.readFileSync(stdout, 'utf8').includes(pattern), 'Missing assertion witness for ' + name);
    if (observer) {
        const text = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(text.includes('result=exited') && text.includes('exit=0x00000000'), name + ' did not retire normally');
    }
}
for (const selected of suite === 'all' ? suites : [suite]) {
    if (selected === 'frontend-base') {
        const names = options.Cases?.split(',') ?? ['channel', 'service', 'video'];
        assert(names.every(name => ['channel', 'service', 'video'].includes(name)), 'Invalid frontend-base fixture');
        const directory = builtRoot(options.BuildRoot, worker);
        for (const name of names) await run('frontend-base-' + name, path.join(directory, 'frontend-base-' + name + '-test.exe'),
            [], { pattern: 'PASS frontend-base ' + name });
    } else if (selected === 'vm-frontends') {
        const directory = builtRoot(options.BuildRoot, worker);
        await run('registry', path.join(directory, 'ntvdm-vm-frontend-test.exe'));
        const cases = {
            'input-terminal': 0, 'console-exit-request': 0, 'natural-exit': 0, 'natural-loss': 0,
            'command-start-control': 0, 'wow-start-control': 0, 'natural-wow': 0, 'natural-wow-loss': 0,
            'natural-console-ready': 73, 'natural-console': 0, 'lifecycle-console': 73,
            'lifecycle-wow': 74, 'lifecycle-loss': 74, 'lifecycle-pending': 73
        };
        for (const [name, expected] of Object.entries(cases)) {
            await run(name, path.join(directory, 'console-client-test.exe'), ['--' + name], { expected });
        }
    } else if (selected === 'commands') {
        const directory = builtRoot(options.BuildRoot, worker);
        for (const name of ['ntvdm-command-capture', 'ntvdm-command-launch']) await run(name, path.join(directory, name + '-test.exe'));
    } else if (selected === 'window-library') {
        const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'src/ntcon-exe/nxvm-import.json'), 'utf8'));
        assert.equal(hashFile(path.join(repo, 'src/lib-nxvm/LICENSE.nxvm')), manifest.licenseSha256.toUpperCase());
        for (const row of manifest.files) {
            assert(/^lib-nxvm\/lib\/(types|base|kvm-base|kvm-window)\/[A-Za-z0-9_./-]+$/.test(row.path) && !row.path.includes('..'));
            assert.equal(hashFile(path.join(repo, 'src', row.path)), row.sha256.toUpperCase(), row.path);
        }
        await build('frontend-library');
        for (const name of ['frontend-window-library', 'frontend-window-keyboard']) {
            const image = path.join(output, name + '-test.exe');
            fs.copyFileSync(path.join(worker, path.basename(image)), image, fs.constants.COPYFILE_EXCL);
            await run(name, image, [], { timeout: 30000 });
        }
        writeJson(path.join(output, 'nxvm-import.json'), {
            files: manifest.files.length, compiled: manifest.files.filter(row => row.compile).length
        });
    } else if (selected === 'broker-protocol') {
        await build('broker-protocol-fixtures');
        const image = path.join(worker, 'vdm-protocol-test.exe');
        const map = fs.readFileSync(image + '.map', 'utf8').split(/\r?\n/);
        for (const [name, object] of [
            ['broker_vdm_payload_encode', 'vdm_payload'], ['broker_vdm_payload_validate', 'vdm_payload'],
            ['broker_vdm_message_read', 'vdm_message']
        ]) assert(map.some(line => line.includes('common-base-srv-transport:' + object + '.obj') &&
            new RegExp('\\s_' + name + '\\s').test(line)), 'Missing real protocol provider: ' + name);
        const bytes = fs.readFileSync(image);
        assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(0x3c) + 4), 0x14c, 'Expected x86 fixture');
        await run('vdm-protocol', image, [], { timeout: 10000 });
    } else {
        const directory = builtRoot(options.NativeBuild, path.join(repo, 'build/.ninja/msvc-x64-release/worker'));
        const release = fs.realpathSync(options.ReleaseRoot ?? path.join(repo, 'assets/release'));
        const observer = fs.realpathSync(options.Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
        requirePrivateDesktop(observer, path.join(output, 'environment.txt'));
        const fixture = path.join(output, 'fixture');
        fs.mkdirSync(fixture);
        const inputs = [];
        for (const [root, names] of [[directory, ['ntvwm-execution-lifetime-test.exe', 'ntvwm-presentation-test.exe']],
            [release, ['nthook32.dll', 'nthook64.dll', 'run16.exe']]]) {
            for (const name of names) {
                const file = path.join(fixture, name);
                fs.copyFileSync(path.join(root, name), file);
                inputs.push({ file: name, sha256: hashFile(file) });
            }
        }
        writeJson(path.join(output, 'inputs.json'), inputs);
        for (const [name, image, args] of [
            ['presentation', 'ntvwm-presentation-test.exe', []],
            ['input-return', 'ntvwm-presentation-test.exe', ['--input-return']],
            ['lifetime', 'ntvwm-execution-lifetime-test.exe', []]
        ]) await run(name, path.join(fixture, image), [path.join(output, name + '.txt'), ...args], { observer, timeout: 70000 });
    }
    console.log('PASS ' + selected);
}
