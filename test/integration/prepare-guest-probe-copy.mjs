import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';

const winpath = path.join(repo, 'assets/release/WINPATH.EXE');
const targets = ['PATCH/NTVDM64.386', 'PATCH/INSIGNIA.386', 'PATCH/INTS.386', 'PATCH/RETIRE.386', 'SYSTEM/MOUSE.DRV'];

function discoverRoot(version, root, evidence) {
    const result = spawnSync(winpath, ['discover', version, root], {
        windowsHide: true, encoding: 'utf8', timeout: 30000,
    });
    if (result.error) throw result.error;
    if (evidence) fs.writeFileSync(evidence, result.stdout + result.stderr, { flag: 'wx' });
    const rows = result.stdout.split(/\r?\n/).filter(line => line.startsWith('OLD_ROOT='));
    assert(result.status === 0 && rows.length === 1, 'Cannot establish a unique installed Windows root: ' + result.stderr.trim());
    const installed = rows[0].slice(9).replace(/\\+$/, '');
    assert(/^[a-z]:\\[\x20-\x7e]+$/i.test(installed), 'Installed root must be an absolute DOS path');
    return installed;
}

function inventory(source) {
    const rows = fs.readdirSync(source, { recursive: true, withFileTypes: true });
    assert(rows.every(entry => !entry.isSymbolicLink()), 'Installed source contains a linked file or directory');
    return rows.filter(entry => entry.isFile()).map(entry => {
        const file = path.join(entry.parentPath, entry.name);
        return { path: file.slice(source.length), sha256: hashFile(file) };
    });
}

async function prepareCommand(task, log, name, args) {
    const image = path.join(repo, 'tools/test', name + '.cmd');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(image, args)],
        { stdout: path.join(task, log + '.log'), timeout: 180000, windowsVerbatimArguments: true });
    assert.equal(result.exit, 0, 'Guest preparation failed: ' + path.join(task, log + '.log'));
}

export function freshGuestProbePath(version, source) {
    const temporary = 'O:\\tmp\\';
    const length = version === '95' ? discoverRoot(version, fs.realpathSync(source)).length - temporary.length : 3;
    assert(length >= 2 && length <= 12, 'Cannot allocate equal-length Windows installation path');
    for (let attempt = 0; attempt < 64; ++attempt) {
        const random = randomUUID().replaceAll('-', '');
        const stem = length <= 8 ? length : Math.min(8, length - 2);
        const name = 'q' + random.slice(0, stem - 1) +
            (length <= 8 ? '' : '.' + random.slice(stem, length - 1));
        const candidate = temporary + name;
        if (!fs.existsSync(candidate)) return candidate;
    }
    throw new Error('No fresh short guest probe path available');
}

export function removeGuestProbeCopy(destination, task) {
    if (!fs.existsSync(destination)) return;
    const root = fs.realpathSync(destination);
    const evidence = fs.realpathSync(task);
    assert(/^O:\\tmp\\[a-z0-9_.-]+$/i.test(root) && path.resolve(destination).toLowerCase() === root.toLowerCase(),
        'Refuse cleanup outside the owned guest copy');
    buildOwnedPath(evidence);
    assert.equal(path.resolve(task).toLowerCase(), evidence.toLowerCase(), 'Linked evidence directory');
    const owner = path.join(root, '.ntvdm64-guest-owner');
    assert(!fs.lstatSync(owner).isSymbolicLink() &&
        fs.readFileSync(owner, 'utf8').trim().toLowerCase() === evidence.toLowerCase(), 'Guest copy owner differs');
    const entries = fs.readdirSync(root, { recursive: true, withFileTypes: true });
    assert(entries.every(entry => !entry.isSymbolicLink() && !['.git', '.hg', '.svn'].includes(entry.name.toLowerCase())),
        'Refuse cleanup of guest copy with links or version-control data');
    fs.rmSync(root, { recursive: true });
}

export async function prepareGuestProbeCopy(options) {
    const { Version, DriverImage, InstallSource, InstallRoot, OutputRoot, InstanceDriver,
        InterruptObserver, RetirementDriver, MouseDriver } = options;
    assert(['31', '95'].includes(Version) && (Version === '31' || !RetirementDriver), 'Invalid guest preparation mode');
    const source = fs.realpathSync(InstallSource);
    const destination = path.resolve(InstallRoot);
    const task = buildOwnedPath(OutputRoot);
    const win95 = Version === '95';
    const args = [DriverImage, InstanceDriver, InterruptObserver, RetirementDriver, MouseDriver]
        .map(file => file ? fs.realpathSync(file) : '-');
    assert(/^O:\\tmp\\[a-z0-9_.-]+$/i.test(destination) && !fs.existsSync(destination) &&
        !destination.toLowerCase().startsWith(source.toLowerCase() + '\\'), 'Use a fresh independent O:/tmp guest copy');
    for (const name of ['WIN.COM', 'SYSTEM.INI']) {
        assert(fs.statSync(path.join(source, name)).isFile(), 'Missing installed guest file: ' + name);
    }
    const registered = win95 ? discoverRoot('95', source) : source;
    if (win95) {
        assert.equal(registered.length, destination.length, 'Hive relocation requires an equal-length destination');
        const autoexec = path.join(source, 'PATCH/AUTOEXEC.NT');
        if (fs.existsSync(autoexec)) {
            for (const [, root] of fs.readFileSync(autoexec, 'latin1').matchAll(/^\s*set\s+(?:windir|winbootdir)\s*=\s*([a-z]:\\[^\r\n]*)$/gim)) {
                assert.equal(root.trimEnd().toLowerCase(), source.toLowerCase(), 'Source AUTOEXEC.NT points at another installation');
            }
        }
    }
    fs.mkdirSync(task);
    const original = inventory(source);
    writeJson(path.join(task, 'original.json'), original);
    await prepareCommand(task, 'copy', 'copy-guest-probe', [source, destination, task]);
    const installed = !win95 && fs.existsSync(path.join(destination, 'PROGMAN.INI')) ?
        discoverRoot('31', destination, path.join(task, 'installed-root.txt')) : registered;
    if (win95) await prepareCommand(task, 'hive-relocation', 'relocate-guest-hives', [destination, registered, task]);
    await prepareCommand(task, 'path-rebase', 'rebase-guest-paths', [destination, source, task, Version]);
    if (installed.toLowerCase() !== source.toLowerCase()) {
        await prepareCommand(task, win95 ? 'registered-path-rebase' : 'installed-root-rebase',
            'rebase-guest-paths', [destination, installed, task, Version]);
    }
    await prepareCommand(task, 'driver-preparation', 'prepare-guest-ini', [destination, 'Drivers', task, Version, ...args]);
    const staged = args.map((file, index) => {
        if (file === '-') return null;
        const sha256 = hashFile(file);
        assert.equal(hashFile(path.join(destination, targets[index])), sha256, 'Driver staging mismatch: ' + targets[index]);
        return sha256;
    });
    if (InstanceDriver) writeJson(path.join(task, 'instance-driver.json'), { source: args[1], sha256: staged[1], installed: staged[1] });
    if (MouseDriver) {
        if (win95) writeJson(path.join(task, 'mouse-driver.json'), {
            source: hashFile(path.join(source, targets[4])), tested: staged[4], asset: staged[4],
        });
        else fs.writeFileSync(path.join(task, 'mouse-driver.sha256'), staged[4] + '\n');
    }
    return { Task: task, Source: source, Destination: destination, Original: original };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const options = fixtureOptions(['Version', 'DriverImage', 'InstallSource', 'InstallRoot', 'OutputRoot'],
        ['InstanceDriver', 'InterruptObserver', 'RetirementDriver', 'MouseDriver']);
    const receipt = await prepareGuestProbeCopy(options);
    console.log(JSON.stringify(receipt));
}
