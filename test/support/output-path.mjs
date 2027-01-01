import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';

import { shortScratch, stamp, workRoot } from '../../tools/build/TempPolicy.mjs';
export { shortScratch, workRoot };

const repo = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));
if (process.env.NTVDM_TEMP_SCOPE !== stamp) {
    execFileSync('cmake', ['-P', path.join(repo, 'tools/build/TempPolicy.cmake')], { windowsHide: true });
    process.env.NTVDM_TEMP_SCOPE = stamp;
}
const build = path.join(repo,'build');
const short = path.resolve(shortScratch);
export const shortPattern = short.replace(/[.*+?^$(){}|[\]\\]/g, '\\$&');
const io = path.join(workRoot, 'test-io');
const tiers = { L0:io, L1:io, L2:io, L3:path.join(workRoot,'test-l3'), L4:path.join(workRoot,'test-l4') };
const ioRoots = Object.values(tiers);
export function testRoot(tier = process.env.NTVDM_TEST_TIER) {
    return checkedPath(tiers[tier] ?? short, {mkdir:true});
}
export const current = path.join(workRoot, 'current');
process.env.NTVDM_TEMP = workRoot;
const leases = new Map();
for (const key of ['TEMP','TMP','TMPDIR']) {
    const dir = process.env[key];
    if (!dir || !underneath(workRoot,dir)) process.env[key] = current;
}


function underneath(base, file) {
    const rel = path.relative(base, file);
    return !path.isAbsolute(rel) && !rel.split(path.sep).includes('..');
}

// Check every ancestor before creating anything. Windows normalizes trailing
// dots/spaces, device names and streams independently of path.resolve().
export function checkedPath(value, { buildOnly = false, mkdir = false, cache = false } = {}) {
    assert(typeof value === 'string' && value && !/^(?:\\\\|\/\/|[a-z]:(?![\\/]))/i.test(value), 'Invalid output path');
    const file = path.resolve(value);
    const base = cache && underneath(build, file) ? build :
        underneath(buildOnly ? current : short, file) && !underneath(repo, file) ? short :
        workRoot !== short && underneath(buildOnly ? current : workRoot, file) ? workRoot : null;
    assert(base, 'Output outside build and short scratch roots: ' + file);
    const parts = path.relative(base, file).split(path.sep).filter(Boolean);
    assert(parts[0]?.toLowerCase() !== 'fixtures', 'Read-only build inputs');
    if (base === build) assert(['.ninja', '.ccache'].includes(parts[0]) && parts.length > 1, 'Protected build cache');
    else assert(!['.tools', '.ninja', '.ccache'].includes(parts[0]?.toLowerCase()), 'Protected inputs');
    assert(parts.every(p => !/[<>:"|?*\x00-\x1f]|[. ]$|^(?:con|nul|aux|prn|com[0-9]|lpt[0-9])(?:\.|$)/i.test(p)), 'Invalid output name');
    let cursor = base === build ? repo : path.parse(short).root;
    for (const part of path.relative(cursor, file).split(path.sep)) {
        cursor = path.join(cursor, part);
        let stat = fs.lstatSync(cursor, { throwIfNoEntry: false });
        if (!stat && mkdir) {
            fs.mkdirSync(cursor, { recursive: true });
            stat = fs.lstatSync(cursor);
        }
        if (!stat) break;
        assert(!stat.isSymbolicLink() && (stat.isDirectory() ||
            (cursor === file && !mkdir && stat.isFile() && stat.nlink === 1)), 'Linked or invalid output: ' + cursor);
    }
    return file;
}

export function shortRoot() {
    return checkedPath(short, { mkdir: true });
}

export function testOutputPath(value, options) {
    const file = checkedPath(value, options);
    if (options?.cache && underneath(build, file)) return file;
    return ioRoots.some(root => underneath(root, file) && file !== root) ? file : buildOwnedPath(file);
}

export function buildOwnedPath(value) {
    const file = checkedPath(value, { buildOnly: true });
    assert(path.relative(current, file) && fs.statSync(path.dirname(file)).isDirectory(), 'Fresh disposable build evidence required');
    return file;
}

export function identity(dir) {
    const stat = fs.lstatSync(dir, { bigint: true });
    assert(stat.isDirectory() && !stat.isSymbolicLink(), 'Invalid slot directory');
    return [stat.dev, stat.ino, stat.birthtimeNs].join(':');
}

// Windows libuv UV_FS_O_EXLOCK and CRT _O_TEMPORARY. Process death
// releases the handle and removes the lock, never the recovery receipt.
const exclusive = fs.constants.O_CREAT | fs.constants.O_RDWR | 0x10000000 | 0x40;

export function claim(dir, kind) {
    dir = checkedPath(dir);
    assert([build, current, short].every(root => path.relative(root, dir)));
    const key = createHash('sha256').update(dir.toLowerCase()).digest('hex').slice(0, 24);
    const lock = path.join(checkedPath(current, { mkdir: true }), '.owner-' + key);
    let fd;
    try { fd = fs.openSync(checkedPath(lock), exclusive); }
    catch (error) { if (error.code === 'EBUSY') return null; throw error; }
    try {
        const record = checkedPath(lock + '.json'), temp = checkedPath(record + '.new');
        const previous = fs.existsSync(record) ? JSON.parse(fs.readFileSync(record, 'utf8')) : undefined;
        assert(previous === undefined || (previous?.dir === dir && previous.kind === kind), 'Unknown slot ownership: ' + dir);
        if (fs.existsSync(temp)) fs.unlinkSync(temp);
        const lease = {
            dir, previous, kind,
            save(state) {
                fs.writeFileSync(temp, JSON.stringify({ dir, kind, ...state }), { flag: 'wx' });
                fs.renameSync(temp, record);
            },
            release(keepReceipt = false) {
                if (!keepReceipt && fs.existsSync(record)) fs.unlinkSync(record);
                leases.delete(dir);
                fs.closeSync(fd);
            }
        };
        leases.set(dir, lease);
        return lease;
    } catch (error) { fs.closeSync(fd); throw error; }
}

// After the suite Job closes, quarantine only slots left by this run.
export function retireInterruptedSlots(attemptId, delivery) {
    assert(attemptId);
    for (const name of fs.readdirSync(current)) {
        if (!/^\.owner-[a-f0-9]{24}\.json$/.test(name)) continue;
        const record = JSON.parse(fs.readFileSync(checkedPath(path.join(current, name)), 'utf8'));
        if (record.attemptId !== attemptId) continue;
        const media = record.kind === 'media' && ['dos','win16','win32'].includes(path.basename(record.dir))
            && path.dirname(record.dir) === short;
        const parent = path.dirname(record.dir);
        const scratch = record.kind === 'scratch' && (parent === current || parent === short || ioRoots.includes(parent));
        const runtime = record.kind === 'runtime' && (parent === short || ioRoots.includes(parent))
            && /^[0-9a-f]$/i.test(path.basename(record.dir));
        const product = delivery && record.kind === 'product' && path.dirname(record.dir) === short
            && /^winnt(?:[1-9]|1[0-5])?$/.test(path.basename(record.dir))
            && record.original === path.resolve(delivery, 'package');
        if (!product && !scratch && !media && !runtime) continue;
        const lease = claim(record.dir, record.kind);
        if (!lease) continue;
        let keep = true;
        try {
            if (lease.previous?.attemptId !== attemptId) continue;
            if (fs.existsSync(record.dir)) {
                assert.equal(identity(record.dir), lease.previous.id, 'Replaced runtime slot');
                if (product) {
                    const target = checkedPath(lease.previous.original, {buildOnly:true});
                    assert.equal(target, path.resolve(delivery, 'package'));
                    assert(!fs.existsSync(target), 'Candidate destination occupied');
                    fs.renameSync(record.dir, target);
                } else if (media || scratch) cleanTree(record.dir);
                else {
                    const dir = fs.mkdtempSync(path.join(current, 'failed-test-'));
                    fs.renameSync(record.dir, path.join(dir, 'slot-' + path.basename(record.dir)));
                    console.error('Interrupted runtime evidence', dir);
                }
            }
            keep = false;
        } finally {
            lease.release(keep);
        }
    }
}

process.on('exit', () => {
    for (const lease of leases.values())
        if (!fs.existsSync(lease.dir) && !lease.keep) lease.release();
});

export function scratchDirectory(name, parent = process.env.NTVDM_TEST_TIER ? testRoot() : current, fixed = false) {
    assert(/^[a-z0-9_-]+$/i.test(name), 'Invalid scratch name');
    const root = checkedPath(parent, { mkdir: true });
    for (let index = 0; index < (fixed ? 1 : 64); ++index) {
        const dir = path.join(root, name + (index || ''));
        if (leases.get(dir)?.kind === 'scratch' && !fs.existsSync(dir)) leases.get(dir).release();
        const lease = claim(dir, 'scratch');
        if (!lease) continue;
        if (fs.existsSync(dir)) {
            if (lease.previous?.id !== identity(dir)) {
                lease.release();
                throw Error('Unowned scratch directory: ' + dir);
            }
            cleanTree(dir);
        }
        fs.mkdirSync(dir);
        lease.id = identity(dir);
        lease.save({ id: lease.id, attemptId:process.env.NTVDM_TEST_BATCH });
        return dir;
    }
    throw Error('All scratch slots active: ' + name);
}

export function releaseScratch(dir) {
    const lease = leases.get(dir);
    if (fs.existsSync(dir)) {
        assert.equal(identity(dir), lease.id, 'Scratch directory replaced: ' + dir);
        cleanTree(dir);
    }
    lease.release();
}

export async function withScratchDirectory(name, run, parent, fixed) {
    const dir = scratchDirectory(name, parent, fixed);
    try { return await run(dir); }
    finally { releaseScratch(dir); }
}

export function cleanTree(dir) {
    checkedPath(dir);
    assert(dir !== build && dir !== current && dir !== short);
    identity(dir);
    for (const entry of fs.readdirSync(dir, { recursive: true, withFileTypes: true }))
        assert(!entry.isSymbolicLink() && (!entry.isFile() || fs.lstatSync(path.join(entry.parentPath, entry.name)).nlink === 1)
            && !['.git','.hg','.svn'].includes(entry.name.toLowerCase()),
            'Linked or version-controlled slot content');
    fs.rmSync(dir, { recursive: true, maxRetries: 4, retryDelay: 100 });
}

// The generated CMD launchers use this same check before their first write.
if (process.argv[1] && !path.relative(process.argv[1], fileURLToPath(import.meta.url))) {
    const [mode, root, owner] = process.argv.slice(2);
    assert(['build', 'current', 'guest', 'output', 'create'].includes(mode));
    if (owner) checkedPath(owner, { buildOnly: true });
    if (mode === 'build' || mode === 'current') {
        checkedPath(root, { buildOnly: true, cache: mode === 'build' });
        assert(path.relative(current, root));
    } else if (mode === 'output') {
        const dir = checkedPath(root);
        assert(path.relative(build, dir) && path.relative(short, dir));
    } else if (mode === 'create') {
        assert.equal(path.dirname(checkedPath(root)).toLowerCase(), short.toLowerCase());
    } else {
        checkGuestDirectory(root);
    }
}

function checkGuestDirectory(root) {
    const install = path.basename(root).toLowerCase() === 'patch' ? path.dirname(root) : root;
    checkedPath(root);
    assert(path.dirname(install).toLowerCase() === short.toLowerCase() ||
        /^w(?:95|98|me)c[0-9a-z]{0,2}\\WINDOWS$/i.test(path.relative(short, install)), 'Invalid guest install');
    for (const file of fs.readdirSync(root, { withFileTypes: true }))
        assert(!file.isSymbolicLink() && (!file.isFile() || fs.lstatSync(path.join(root, file.name)).nlink === 1));
}
