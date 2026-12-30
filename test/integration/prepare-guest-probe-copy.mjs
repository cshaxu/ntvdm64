import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import {retireCopiedDrivers} from './setup/stage-win9x.mjs';
import assert from 'node:assert/strict';
import { claim, identity, shortPattern, shortSlot } from '../support/output-path.mjs';
import { spawnSync } from '../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { shortRoot, buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const winpath = path.join(repo, 'assets/release/WINPATH.EXE');
const targets = ['PATCH/MLTITASK.386', 'PATCH/INSIGNIA.386', 'PATCH/INTS.386', 'PATCH/RETIRE.386', 'SYSTEM/MOUSE.DRV'];

function discoverRoot(version, root, evidence) {
    const result = spawnSync(winpath, ['discover', version, root], {
        encoding: 'utf8', timeout: 30000,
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

export function verifyOriginal({Source, Original}) {
    const hashes = rows => new Map(rows.map(row => [row.path, row.sha256]));
    assert.deepEqual(hashes(inventory(Source)), hashes(Original), 'Original installation changed');
}

async function prepareCommand(task, log, name, args) {
    const image = path.join(repo, 'test/integration/setup', name + '.cmd');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(image, args)],
        { stdout: path.join(task, log + '.log'), timeout: 180000, windowsVerbatimArguments: true });
    assert.equal(result.exit, 0, 'Guest preparation failed: ' + path.join(task, log + '.log'));
}

const guestTemp = () => shortRoot() + path.sep;

export const defaultGuestInstallRoots = Object.freeze({ '30': 'O:/W30', '31': 'O:/W31', '95': 'O:/W95C/WINDOWS', '98': 'O:/W98C/WINDOWS', 'me': 'O:/WMEC/WINDOWS' });

export const mappedInstall = new RegExp(String.raw`^${shortPattern}\\w(?:95|98|me)c[0-9a-z]{0,2}\\WINDOWS$`, 'i');

export function guestWindowsPath(install) {
    return mappedInstall.test(install) ? 'C:\\WINDOWS' : install;
}

export function mapGuestDrive(stage, install) {
    if (!mappedInstall.test(install)) return;
    assert.match(stage, shortSlot);
    const ini = path.join(stage, 'ntvdm64.ini');
    const drive = path.dirname(install);
    if (!fs.existsSync(ini)) fs.writeFileSync(ini, '[Drives]\r\nC=' + drive + '\r\n', {flag: 'wx'});
    const entries = fs.readFileSync(ini, 'ascii').split(/\r?\n/).filter(line => /^C=/i.test(line));
    assert.deepEqual(entries, ['C=' + drive], 'Guest C: must use the owned installation');
}

// Keep the runtime visible at its DOS path, isolating unrequested drives.
export function mapWin9xDrives(stage, drive, extra = {}, encoding = 'utf16le') {
    const letter = stage[0].toUpperCase();
    assert(letter !== 'C' && !(letter in extra) && !('C' in extra));
    const runtime = path.join(stage, 'driveroot'), guest = path.join(runtime, stage.slice(3));
    const empty = path.join(stage, 'empty');
    fs.mkdirSync(guest, { recursive: true });
    fs.mkdirSync(empty);
    for (const name of ['SYSTEM', 'SYSTEM32', 'SYSTEM.INI', 'tests']) {
        const file = path.join(stage, name);
        if (fs.existsSync(file)) fs.cpSync(file, path.join(guest, name), { recursive: true });
    }
    const roots = { C: drive, [letter]: runtime, ...extra };
    const mappings = [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].filter(d => roots[d] !== null).map(d => d + '=' + (roots[d] ?? empty));
    const header = encoding === 'ascii' ? '[Drives]' : '\ufeff[Drives]';
    fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), [header, ...mappings, ''].join('\r\n'), encoding);
}

export function freshGuestProbePath(version, source) {
    if (['101', '203', '30', '31'].includes(version)) return reserveGuestPath('w' + version);
    assert(['95', '98', 'me'].includes(version), 'Unknown Windows test version');
    const install = fs.realpathSync(source);
    const marker = path.join(install, 'PATCH/ROOT.DOS');
    if (path.basename(install).toUpperCase() === 'WINDOWS' && fs.existsSync(marker) &&
        fs.readFileSync(marker, 'ascii').trim().toUpperCase() === 'C:\\WINDOWS') {
        const name = path.basename(path.dirname(install)).toLowerCase();
        return reserveGuestPath(/^w(95|98|me)c$/.test(name) ? name : 'w' + version + 'c', true);
    }
    return freshShortGuestPath(discoverRoot('95', install).length - guestTemp().length);
}

// The runtime must retire before the guest drive can be removed.
export async function withWin9xRuntime(pkg, observer, source, out, run, use) {
    const original = path.join(source, 'WINDOWS');
    const install = freshGuestProbePath('95', original);
    const drive = path.dirname(install);
    try {
        assert(mappedInstall.test(install));
        const task = buildOwnedPath(out);
        assert(!fs.existsSync(path.join(source, '.ntvdm64-guest-owner')));
        createGuestInstall(install, task, original);
        await run(path.join(repo, 'build/.ninja/build-tools/guest-tree-copy.exe'), [source, drive, '--owned'], 'copy');
        for (const hive of ['SYSTEM.DAT', 'USER.DAT'])
            assert.equal(hashFile(path.join(install, hive)), hashFile(path.join(original, hive)), hive);
        return await withPhysicalRuntimeStage(pkg, observer, (stage, binary) => use(stage, binary, drive, install),
            {retireOwnedUsers: true, removeOnExit: true});
    } finally {
        removeGuestProbeCopy(install, out, original);
    }
}

// The copy scripts require an absent destination. Reserve its
// name across the gap before mkdir, including between parallel guest lanes.
const reserved = new Map();

export function freshShortGuestPath(length) {
    assert(Number.isInteger(length) && length >= 2 && length <= 12, 'Cannot allocate equal-length Windows installation path');
    const width = length > 8 ? length - 2 : length - 1;
    const split = Math.min(7, width - 1);
    return reserveGuestPath(attempt => {
        const digits = attempt.toString(36).padStart(width, '0');
        if (digits.length > width) return null;
        return 'q' + (length <= 8 ? digits : digits.slice(0, split) + '.' + digits.slice(split));
    });
}

function reserveGuestPath(base, drive = false) {
    for (let attempt = 0; attempt < 64; ++attempt) {
        const name = typeof base === 'string' ? base + (attempt || '') : base(attempt);
        if (!name) break;
        const slot = guestTemp() + name;
        const candidate = drive ? path.join(slot, 'WINDOWS') : slot;
        const lease = claim(slot, 'guest');
        if (!lease) continue;
        try {
            if (fs.existsSync(slot)) {
                const prior = lease.previous;
                assert(prior?.id === identity(slot) && prior.task, 'Unknown guest directory: ' + candidate);
                removeGuestProbeCopy(candidate, prior.task, prior.source);
            }
        } catch (error) {
            // Preserve the previous identity for retry after a busy or interrupted cleanup.
            if (!lease.previous || !fs.existsSync(slot)) lease.release();
            throw error;
        }
        reserved.set(candidate, lease);
        return candidate;
    }
    throw new Error('No fresh short guest probe path available');
}

export function createGuestInstall(destination, task, source) {
    const lease = reserved.get(destination);
    assert(lease, 'Expected a reserved installation directory');
    const slot = lease.dir;
    const owner = fs.realpathSync(buildOwnedPath(task));
    fs.mkdirSync(slot);
    fs.writeFileSync(path.join(slot, '.ntvdm64-guest-owner'), owner, {flag: 'wx'});
    lease.save({ id: identity(slot), task: owner, source });
}

function releaseGuestPath(destination) {
    reserved.get(destination)?.release();
    reserved.delete(destination);
}

export function removeGuestProbeCopy(destination, task, source) {
    const mapped = mappedInstall.test(destination);
    const slot = mapped ? path.dirname(destination) : destination;
    if (!fs.existsSync(slot)) return releaseGuestPath(destination);
    const root = fs.realpathSync(slot);
    const evidence = fs.realpathSync(task);
    const temporary = shortRoot();
    const same = (a, b) => a.toLowerCase() === b.toLowerCase();
    const relative = path.relative(temporary, root);
    if (source) assert(!same(fs.realpathSync(source), mapped ? path.join(root, "WINDOWS") : root), 'Refuse cleanup of the guest source');
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep).every(part => /^[a-z0-9_.-]+$/i.test(part) && part !== '..') &&
        same(path.resolve(slot), root) && same(fs.realpathSync(temporary), temporary),
        'Refuse cleanup outside the owned guest copy or through a linked ancestor');
    buildOwnedPath(evidence);
    assert(same(path.resolve(task), evidence), 'Linked evidence directory');
    const owner = path.join(root, '.ntvdm64-guest-owner');
    const checkOwner = () => assert(fs.lstatSync(owner).isFile() && same(fs.readFileSync(owner, 'utf8').trim(), evidence),
        'Guest copy owner differs');
    checkOwner();
    const users = spawnSync(path.join(process.env.SystemRoot, 'System32/cscript.exe'),
        ['//NoLogo', path.join(repo, 'test/integration/observation/find-guest-copy-users.js'), root, String(process.pid), String(process.ppid)],
        { encoding: 'utf8', timeout: 10000 });
    if (users.error) throw users.error;
    assert.equal(users.status, 0, 'Guest process lookup failed: ' + users.stderr.trim());
    assert(!users.stdout.trim(), 'Guest copy is still in use: ' + users.stdout.trim());

    const entries = fs.readdirSync(root, { recursive: true, withFileTypes: true });
    assert(entries.every(entry => !entry.isSymbolicLink() && !['.git', '.hg', '.svn'].includes(entry.name.toLowerCase())),
        'Refuse cleanup of guest copy with links or version-control data');
    const patch = path.join(destination, 'PATCH');
    const witnesses = path.join(evidence, 'guest-witnesses');
    if (fs.existsSync(patch)) {
        for (const entry of fs.readdirSync(patch, { withFileTypes: true })) {
            if (!entry.isFile() || !/^(?:A|B|BOOT|READY|VMLOAD|DONE|REUSE|READERS|EDITORS|MENUSTG|MOUSE\d+)\.(?:BIN|TXT)$/i.test(entry.name)) continue;
            const file = path.join(patch, entry.name);
            const original = source && path.join(source, 'PATCH', entry.name);
            if (original && fs.existsSync(original) && hashFile(original) === hashFile(file)) continue;
            assert(fs.statSync(file).size <= 1024 * 1024, 'Unexpectedly large guest witness');
            if (!fs.existsSync(witnesses)) fs.mkdirSync(witnesses);
            assert(fs.lstatSync(witnesses).isDirectory() && same(fs.realpathSync(witnesses), witnesses), 'Linked witness directory');
            const saved = path.join(witnesses, entry.name);
            try {
                const existing = fs.lstatSync(saved);
                assert(existing.isFile() && existing.nlink === 1, 'Linked witness file');
            } catch (error) {
                if (error.code !== 'ENOENT') throw error;
            }
            fs.copyFileSync(file, saved);
        }
    }
    assert(same(fs.realpathSync(slot), root), 'Guest copy changed before cleanup');
    checkOwner();
    fs.rmSync(root, { recursive: true, maxRetries: 8, retryDelay: 150 });
    releaseGuestPath(destination);
}

export async function prepareGuestProbeCopy(options) {
    const { Version, InstallRoot, InstallSource, RetirementDriver } = options;
    let destination = InstallRoot && path.resolve(InstallRoot);
    try {
        assert(['30', '31', '95'].includes(Version) && (Version !== '95' || !RetirementDriver), 'Invalid guest preparation mode');
        const source = fs.realpathSync(InstallSource);
        if (!reserved.has(destination)) {
            const requested = destination;
            destination = freshGuestProbePath(Version, source);
            assert(!requested || !path.relative(destination, requested), 'Explicit path does not match the available Windows test slot');
        }
        return await prepareReserved(options, source, destination);
    } finally {
        const lease = reserved.get(destination);
        if (lease && !fs.existsSync(lease.dir)) releaseGuestPath(destination);
    }
}

async function prepareReserved({ Version, DriverImage, OutputRoot, InstanceDriver, InterruptObserver,
    RetirementDriver, MouseDriver }, source, destination) {
    const task = buildOwnedPath(OutputRoot);
    const win95 = Version === '95';
    const profile = win95 ? '95' : '31';
    const args = [DriverImage, InstanceDriver, InterruptObserver, RetirementDriver, MouseDriver]
        .map(file => file ? fs.realpathSync(file) : '-');
    const mapped = win95 && mappedInstall.test(destination);
    const slot = reserved.get(destination).dir;
    assert(mapped || path.basename(destination).startsWith(win95 ? 'q' : 'w' + Version), 'Wrong Windows version slot');
    assert(!fs.existsSync(slot) && !destination.toLowerCase().startsWith(source.toLowerCase() + '\\'),
        'Use a fresh independent short guest copy');
    for (const name of ['WIN.COM', 'SYSTEM.INI']) {
        assert(fs.statSync(path.join(source, name)).isFile(), 'Missing installed guest file: ' + name);
    }
    const registered = win95 ? discoverRoot('95', source) : source;
    if (win95) {
        if (mapped) {
            assert.equal(registered.toUpperCase(), 'C:\\WINDOWS');
            assert.equal(path.basename(source).toUpperCase(), 'WINDOWS');
            assert.notEqual(path.dirname(source), path.parse(source).root);
        } else assert.equal(registered.length, destination.length, 'Hive relocation requires an equal-length destination');
        const autoexec = path.join(source, 'PATCH/AUTOEXEC.NT');
        if (fs.existsSync(autoexec)) {
            for (const [, root] of fs.readFileSync(autoexec, 'latin1').matchAll(/^\s*set\s+(?:windir|winbootdir)\s*=\s*([a-z]:\\[^\r\n]*)$/gim)) {
                assert.equal(root.trimEnd().toLowerCase(), registered.toLowerCase(), 'Source AUTOEXEC.NT points at another installation');
            }
        }
    }
    fs.mkdirSync(task);
    const original = inventory(source);
    writeJson(path.join(task, 'original.json'), original);
    try {
        createGuestInstall(destination, task, source);
        const result = await runOwned(path.join(process.env.SystemRoot, 'System32/robocopy.exe'),
            [mapped ? path.dirname(source) : source, slot, '/E', '/COPY:DAT', '/DCOPY:DAT', '/XJ', '/R:0', '/W:0',
                '/NFL', '/NDL', '/XF', '.ntvdm64-guest-owner', '.t479-owner'],
            { stdout: path.join(task, 'copy.log'), timeout: 180000 });
        assert(Number.isInteger(result.exit) && result.exit >= 0 && result.exit < 8, 'Guest copy failed');
        if (mapped) {
            fs.copyFileSync(path.join(slot, '.ntvdm64-guest-owner'), path.join(destination, '.ntvdm64-guest-owner'));
            for (const hive of ['SYSTEM.DAT', 'USER.DAT'])
                assert.equal(hashFile(path.join(destination, hive)), hashFile(path.join(source, hive)), hive);
        }
        if (win95 && fs.existsSync(path.join(destination, "PATCH"))) retireCopiedDrivers(path.join(destination, "PATCH"));
        const installed = !win95 && fs.existsSync(path.join(destination, 'PROGMAN.INI')) ?
            discoverRoot('31', destination, path.join(task, 'installed-root.txt')) : registered;
        if (win95 && !mapped) await prepareCommand(task, 'hive-relocation', 'relocate-guest-hives', [destination, registered, task]);
        if (!mapped) await prepareCommand(task, 'path-rebase', 'rebase-guest-paths', [destination, source, task, profile]);
        if (!mapped && installed.toLowerCase() !== source.toLowerCase()) {
            await prepareCommand(task, win95 ? 'registered-path-rebase' : 'installed-root-rebase',
                'rebase-guest-paths', [destination, installed, task, profile]);
        }
        await prepareCommand(task, 'driver-preparation', 'prepare-guest-ini', [destination, 'Drivers', task, profile, ...args]);
        const mouseSetting = win95 && MouseDriver ? fs.readFileSync(path.join(task, 'mouse-setting.txt'), 'latin1').trim() : '';
        const mouseTarget = mouseSetting.toLowerCase() === path.join(mapped ? registered : destination, 'PATCH/MOUSE.DRV').toLowerCase() ?
            'PATCH/MOUSE.DRV' : targets[4];
        const staged = args.map((file, index) => {
            if (file === '-') return null;
            const sha256 = hashFile(file);
            const target = index === 4 ? mouseTarget : targets[index];
            assert.equal(hashFile(path.join(destination, target)), sha256, 'Driver staging mismatch: ' + target);
            return sha256;
        });
        if (InstanceDriver) writeJson(path.join(task, 'instance-driver.json'), { source: args[1], sha256: staged[1], installed: staged[1] });
        if (MouseDriver) {
            if (win95) writeJson(path.join(task, 'mouse-driver.json'), {
                source: hashFile(path.join(source, mouseTarget)), tested: staged[4], asset: staged[4], target: mouseTarget,
            });
            else fs.writeFileSync(path.join(task, 'mouse-driver.sha256'), staged[4] + '\n');
        }
    } catch (error) {
        try {
            removeGuestProbeCopy(destination, task, source);
        } catch (cleanupError) {
            throw new AggregateError([error, cleanupError], 'Guest preparation failed and its copy was retained');
        }
        throw error;
    }
    return { Task: task, Source: source, Destination: destination, Original: original };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    if (process.argv[2] === 'cleanup') {
        const { Destination, Task, Source } = fixtureOptions(['Destination', 'Task', 'Source'], [], process.argv.slice(3));
        removeGuestProbeCopy(Destination, Task, Source);
        process.exit(0);
    }
    const options = fixtureOptions(['Version', 'DriverImage', 'InstallSource', 'OutputRoot'],
        ['InstallRoot', 'InstanceDriver', 'InterruptObserver', 'RetirementDriver', 'MouseDriver']);
    const receipt = await prepareGuestProbeCopy(options);
    console.log(JSON.stringify(receipt));
}
