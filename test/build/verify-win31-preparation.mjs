import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { packageBinaryRoot } from '../observation/runtime-package.mjs';
import { prepareGuestProbeCopy } from '../integration/prepare-guest-probe-copy.mjs';

const { BuildRoot, InstallSource, PackageRoot } = fixtureOptions(['BuildRoot', 'InstallSource', 'PackageRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(BuildRoot)]);
const at = (...parts) => path.join(out, ...parts);
const release = (...parts) => path.join(repo, 'assets/release', ...parts);
const binary = packageBinaryRoot(fs.realpathSync(PackageRoot));
const read = file => fs.readFileSync(file, 'latin1');
const results = [];

async function command(name, image, args = [], expected = 0) {
    const cmd = /\.cmd$/i.test(image);
    const result = await runOwned(cmd ? process.env.ComSpec || 'cmd.exe' : image,
        cmd ? ['/d', '/v:off', '/s', '/c', cmdLine(image, args)] : args,
        { stdout: at(name + '.log'), cwd: out, windowsVerbatimArguments: cmd, timeout: 120000 });
    const text = fs.readFileSync(at(name + '.log'), 'utf8');
    assert.equal(result.exit, expected, name + ' failed: ' + text);
    results.push({ name, exit: result.exit });
    return text;
}

const testCommand = (name, image, args, exit) => command(name, path.join(repo, 'tools/test', image + '.cmd'), args, exit);

async function withPreparedCopy(name, use) {
    const task = at(name);
    const target = path.join('O:\\tmp', 'e' + randomBytes(1).toString('hex'));
    assert(!fs.existsSync(target), 'Guest fixture path already exists');
    try {
        const copy = await prepareGuestProbeCopy({ Version: '31', DriverImage: release('ntvdm64.386'),
            InstanceDriver: release('insignia.386'), InstallSource, InstallRoot: target, OutputRoot: task });
        await use(copy);
        for (const original of copy.Original) {
            assert.equal(hashFile(copy.Source + original.path), original.sha256, 'Installed source changed: ' + original.path);
        }
    } finally {
        // Preparation-only tests never launch a guest. All native preparation
        // commands have completed here, and only this receipt owns the copy.
        if (fs.existsSync(target)) {
            const owner = path.join(target, '.ntvdm64-guest-owner');
            assert(/^O:\\tmp\\e[0-9a-f]{2}$/i.test(fs.realpathSync(target)) && fs.lstatSync(owner).isFile() &&
                read(owner).trim().toLowerCase() === fs.realpathSync(task).toLowerCase(), 'Guest copy owner mismatch');
            assert(fs.readdirSync(target, { recursive: true, withFileTypes: true })
                .every(item => !item.isSymbolicLink() && item.name.toLowerCase() !== '.git'), 'Guest copy contains a link or Git data');
            fs.rmSync(target, { recursive: true });
        }
    }
}

await withPreparedCopy('copy', async ({ Destination: dest, Task: task }) => {
    const winIni = path.join(dest, 'WIN.INI');
    const systemIni = path.join(dest, 'SYSTEM.INI');
    const patch = path.join(dest, 'PATCH');
    const win = read(winIni);
    const system = read(systemIni);
    await testCommand('editors', 'prepare-win31-editors', [dest, task, fs.realpathSync(PackageRoot), '-', '1', '0', '1', '0']);
    assert.equal(read(winIni), win.replace(/^load=[^\r\n]*/gim, () => 'load=' + patch + '\\A.PIF ' + patch + '\\B.PIF'));
    assert.equal(read(systemIni), system.replace(/^\[386Enh\]/gim, '[386Enh]\r\ndevice=*vmd'));
    for (const id of ['A', 'B']) {
        const shown = (await command('pif-' + id, release('PIF.EXE'), ['show', path.join(patch, id + '.PIF')])).split(/\r?\n/);
        assert(shown.includes('DIRECTORY=' + patch) && shown.includes('PROGRAM=' + path.join(patch, 'COMMAND.COM')),
            'Editor PIF target mismatch');
        assert.equal(fs.statSync(path.join(patch, id + '.TXT')).size, 0, 'Save witness not empty');
    }
    assert.equal(hashFile(path.join(patch, 'COMMAND.COM')), hashFile(path.join(binary, 'COMMAND.COM')));
    const foreign = at('identity-input');
    fs.mkdirSync(foreign);
    const mem = path.join(binary, 'MEM.EXE');
    const hash = hashFile(mem);
    for (const [placement, name, expected] of [
        ['GuestPatch', 'MEM.EXE', path.join(patch, 'MEM.EXE')],
        ['GuestRoot', 'STAGED.COM', path.join(dest, 'STAGED.COM')],
    ]) {
        const action = '-' + placement;
        assert(!fs.existsSync(expected), 'Witness already exists');
        await testCommand(placement + '-wrong-owner', 'prepare-test-inputs', [action, dest, foreign, mem, name], 2);
        assert(!fs.existsSync(expected), 'Wrong owner staged a file');
        await testCommand(placement + '-right-owner', 'prepare-test-inputs', [action, dest, task, mem, name]);
        assert.equal(hashFile(expected), hash, 'Staged bytes differ');
        if (placement === 'GuestRoot') assert(!fs.existsSync(path.join(patch, name)), 'Root fixture was placed in PATCH');
    }
    const matrix = at('matrix');
    fs.mkdirSync(matrix);
    await command('guest-probes', process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
        'win31', '--output-root', matrix]);
    const saved = [winIni, path.join(patch, 'CONFIG.NT'), path.join(patch, 'AUTOEXEC.NT')].map(file => [file, hashFile(file)]);
    await testCommand('prepare', 'prepare-win31-matrix', ['prepare', dest, matrix, '0', '0']);
    for (const [index, mode] of ['0', '1', '0'].entries()) {
        await testCommand('matrix-' + index, 'prepare-win31-matrix', ['case', dest, matrix, mode, '0']);
        assert.equal([...read(saved[1][0]).matchAll(/^\s*dosonly\s*$/gim)].length, Number(mode));
    }
    await testCommand('restore', 'prepare-win31-matrix', ['restore', dest, matrix, '0', '0']);
    for (const [file, sha256] of saved) assert.equal(hashFile(file), sha256, 'Restore changed ' + file);
    await testCommand('reused-prepare', 'prepare-win31-matrix', ['prepare', dest, matrix, '0', '0'], 2);
});
await withPreparedCopy('empty-load', async ({ Destination: dest, Task: task }) => {
    await testCommand('empty-load-launch', 'prepare-win31-matrix', ['launch', dest, task, '1', '0', 'none', '0']);
    assert.match(read(path.join(dest, 'WIN.INI')), /^load=\r?$/im);
    assert.match(read(path.join(dest, 'PATCH/CONFIG.NT')), /^dosonly\r?$/im);
});
writeJson(at('result.json'), { result: 'pass', checks: results, dosOnly: [0, 1, 0] });
console.log('PASS Windows 3.1 guest preparation, owned inputs, matrix restoration and empty-load profile');
