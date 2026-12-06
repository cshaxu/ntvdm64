import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const names = ['native-input-geometry', 'native-window-sizing', 'ntvwm-carrier-guard', 'ntvwm-carrier-order',
    'ntvwm-close-priority', 'ntvwm-console-state', 'ntvwm-palette-geometry', 'native-console-capture'];
const options = fixtureOptions(['Suite', 'EvidenceRoot'], ['Architecture', 'Only']);
const { Suite: suite, Architecture: arch = 'x64', Only } = options;
assert(['native-payload-probes', 'window-contracts'].includes(suite), 'Unknown suite');
assert(['x86', 'x64'].includes(arch), 'Unknown architecture');
assert(suite === 'window-contracts' || (!options.Architecture && !Only), 'Architecture and case selection are for window contracts');
const only = Only?.split(',') ?? names;
assert(only.every(name => names.includes(name)), 'Unknown window contract');
const root = freshEvidence('EvidenceRoot', ['--evidence-root', path.resolve(repo, options.EvidenceRoot)]);
const cases = [], images = new Set();
const at = file => path.join(root, file);
const read = file => fs.readFileSync(at(file), 'utf8');
const cache = arch => path.join(repo, 'build/.ninja/fixtures-' + arch);

async function build(arch) {
    const name = 'build-' + arch;
    const result = await buildFixture([arch, suite], { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt') });
    cases.push({ case: name, ...result });
    assert.equal(result.exit, 0, 'Build failed: ' + name);
}

async function exec(name, image, args = [], expected = 0, timeout = 15000, command = false) {
    if (!command) images.add(image);
    const result = await runOwned(image, args, { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'),
        windowsVerbatimArguments: command, timeout });
    cases.push({ case: name, ...result });
    assert.equal(result.exit, expected, 'Unexpected exit: ' + name);
}

async function windows() {
    await build(arch);
    for (const name of names.filter(name => only.includes(name))) {
        const args = name === 'ntvwm-carrier-guard' ? [at('guard-result.txt')] : [];
        await exec(name, path.join(cache(arch), name + '.exe'), args, 0, 60000);
        const log = read(name + '.stdout.txt');
        if (name === 'ntvwm-carrier-guard') assert.match(read('guard-result.txt'), /PASS exact HWND/i);
        if (name === 'ntvwm-console-state') assert.match(log, /NTVWM-STATE PASS/i);
        if (name === 'native-window-sizing') {
            for (const style of ['fixed-caption', 'sizeable-caption', 'popup-border', 'minimized-caption'])
                assert.match(log, new RegExp(style + ' request=154,240 actual=\\d+,\\d+ style=', 'i'));
            assert.match(log, /minimized-caption after-move154-and-restore=\d+,\d+ iconic=0/i);
        }
    }
}

async function payloads() {
    for (const arch of ['x86', 'x64']) {
        await build(arch);
        await exec('observation-' + arch, path.join(cache(arch), 'native-observation-probe.exe'), [], 2);
        for (const kind of ['cui', 'gui']) {
            const name = 'batch-' + arch + '-' + kind;
            const image = path.join(cache(arch), 'mixed-batch-' + kind + '.exe');
            await exec(name + '-empty', image, [], 64);
            await exec(name, image, [at(name + '.txt'), 'probe', '37', 'space value'], 37);
            assert.equal(read(name + '.txt'), 'probe|bits=' + (arch === 'x64' ? 64 : 32) + '|arg=space value|hook=0\r\n');
        }
    }
    for (const kind of ['cui', 'gui'])
        await exec('unpaired-' + kind + '-empty', path.join(cache('x86'), 'unpaired-' + kind + '.exe'), ['--invalid'], 1);

    const pif = path.join(repo, 'assets/release/PIF.EXE');
    const copy = (name, template, leaf, exit = 0) => exec(name, process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/test/prepare-test-inputs.cmd'),
            [root, path.join(repo, 'test/observation/fixtures', template), leaf])], exit, 30000, true);
    await copy('pif-template', 'standard-profile.pif', 'probe.pif');
    await exec('pif', pif, ['update', at('probe.pif'), '--program', 'PROBE.EXE']);
    const hash = hashFile(at('probe.pif'));
    await copy('pif-existing', 'standard-profile.pif', 'probe.pif', 2);
    assert.equal(hashFile(at('probe.pif')), hash);
    assert.equal(fs.statSync(at('probe.pif')).size, 391);
    await exec('pif-read', pif, ['show', at('probe.pif')]);
    assert.match(read('pif-read.stdout.txt'), /^PROGRAM=PROBE\.EXE\r?$/m);
    assert.doesNotMatch(read('pif-read.stdout.txt'), /^(W386|NT31)\./m);
    for (const flag of [0, 1]) {
        const leaf = 'nt31-' + flag + '.pif';
        await copy('pif-nt-template-' + flag, 'nt31-profile.pif', leaf);
        await exec('pif-nt-update-' + flag, pif, ['update', at(leaf), '--program', 'MEM.EXE',
            '--arguments', '/?', '--nt31-flags', String(flag)]);
        await exec('pif-nt-read-' + flag, pif, ['show', at(leaf)]);
        const fields = read('pif-nt-read-' + flag + '.stdout.txt');
        assert.equal(fs.statSync(at(leaf)).size, 555);
        assert.match(fields, /^PROGRAM=MEM\.EXE\r?$/m);
        assert.match(fields, /^ARGUMENTS=\/\?\r?$/m);
        assert(fields.split(/\r?\n/).includes('NT31.FLAGS=0x0000000' + flag));
        assert.doesNotMatch(fields, /^W386\./m);
    }
    for (const name of ['probe', 'console-snapshot'])
        await exec('mouse-' + name + '-empty', path.join(cache('x64'), 'mouse-tools', name + '.exe'), [], 64);
    images.add(path.join(cache('x64'), 'mouse-tools/mouse-hook.dll'));
}

try {
    await (suite === 'window-contracts' ? windows() : payloads());
    writeJson(at('inputs.json'), Array.from(images, Path => ({ Path, Hash: hashFile(Path) })));
    writeJson(at('result.json'), { result: 'pass', suite, cases, product_changed: false, guest_changed: false });
    console.log('PASS ' + suite + ' (' + cases.length + ' processes)');
} catch (error) {
    writeJson(at('result.json'), { result: 'failed', suite, cases, error: error.message });
    throw error;
}
