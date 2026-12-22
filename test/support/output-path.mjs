import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash, randomUUID } from 'node:crypto';

const repo = fileURLToPath(new URL('../../', import.meta.url));
const build = path.join(repo, 'build');
export const shortScratch = 'O:/tmp/n64';
const short = path.resolve(shortScratch);
const current = path.join(build, 'current');
const leases = new Map();

function underneath(base, file) {
    const rel = path.relative(base, file);
    return !path.isAbsolute(rel) && !rel.split(path.sep).includes('..');
}

// Check every ancestor before creating anything. Windows normalizes trailing
// dots/spaces, device names and streams independently of path.resolve().
export function checkedPath(value, { buildOnly = false, mkdir = false, cache = false } = {}) {
    assert(typeof value === 'string' && value && !/^(?:\\\\|\/\/|[a-z]:(?![\\/]))/i.test(value), 'Invalid output path');
    const file = path.resolve(value);
    const base = underneath(build, file) ? build : !buildOnly && underneath(short, file) ? short : null;
    assert(base, 'Output outside build and short scratch roots: ' + file);
    const parts = path.relative(base, file).split(path.sep).filter(Boolean);
    assert(cache || !['.ninja', '.ccache', '.tools'].includes(parts[0]?.toLowerCase()), 'Protected build cache');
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

export function buildOwnedPath(value) {
    const file = checkedPath(value, { buildOnly: true });
    assert(path.relative(build, file) && fs.statSync(path.dirname(file)).isDirectory(), 'Fresh disposable build evidence required');
    return file;
}

export function identity(dir) {
    const stat = fs.lstatSync(dir, { bigint: true });
    assert(stat.isDirectory() && !stat.isSymbolicLink(), 'Invalid slot directory');
    return [stat.dev, stat.ino, stat.birthtimeNs].join(':');
}

function live(pid) {
    try { process.kill(pid, 0); return true; }
    catch (error) { if (error.code !== 'ESRCH') throw error; return false; }
}

// The name of the single record is the ownership token. Renaming that
// exact record atomically elects one successor after a crash.
export function claim(dir, kind) {
    // A competing owner can be between mkdir and save, or unlink and rmdir.
    for (let attempt = 0; attempt < 50; ++attempt) {
        const lease = tryClaim(dir, kind);
        if (lease !== undefined) return lease;
        Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 5);
    }
    throw Error('Incomplete slot ownership: ' + dir);
}

function tryClaim(dir, kind) {
    dir = checkedPath(dir);
    assert([build, current, short].every(root => path.relative(root, dir)));
    const existing = leases.get(dir);
    if (existing) {
        if (kind !== 'scratch' || fs.existsSync(dir)) return null;
        existing.release();
    }
    const key = createHash('sha256').update(dir.toLowerCase()).digest('hex').slice(0, 24);
    const lock = checkedPath(path.join(current, '.owner-' + key));
    checkedPath(current, { mkdir: true });
    const token = process.pid + '-' + randomUUID();
    const record = path.join(lock, token);
    let previous;
    try {
        fs.mkdirSync(lock);
    } catch (error) {
        if (error.code !== 'EEXIST') throw error;
        let names;
        try { names = fs.readdirSync(lock); }
        catch (e) { if (e.code === 'ENOENT') return; throw e; }
        if (!names.length) return;
        assert(names.length === 1 && /^[1-9]\d*-[0-9a-f-]{36}$/.test(names[0]), 'Incomplete slot ownership: ' + dir);
        const old = checkedPath(path.join(lock, names[0]));
        if (live(Number(names[0].split('-')[0]))) return null;
        try { previous = JSON.parse(fs.readFileSync(old, 'utf8')); }
        catch (e) { if (e.code === 'ENOENT') return; throw e; }
        assert(previous.dir === dir && previous.kind === kind, 'Unknown slot ownership: ' + dir);
        try { fs.renameSync(old, record); }
        catch (e) { if (e.code === 'ENOENT') return; throw e; }
    }
    const lease = {
        dir, previous,
        save(state = {}) {
            fs.writeFileSync(record, JSON.stringify({ dir, kind, ...state }));
        },
        release() {
            fs.unlinkSync(record);
            fs.rmdirSync(lock);
            leases.delete(dir);
        }
    };
    if (!previous) lease.save();
    leases.set(dir, lease);
    return lease;
}

process.on('exit', () => {
    for (const lease of leases.values())
        if (!fs.existsSync(lease.dir) && !lease.keep) lease.release();
});

export function scratchDirectory(name, parent = current) {
    assert(/^[a-z0-9_-]+$/i.test(name), 'Invalid scratch name');
    const root = checkedPath(parent, { mkdir: true });
    for (let index = 0; index < 64; ++index) {
        const dir = path.join(root, name + (index || ''));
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
        lease.save({ id: identity(dir) });
        return dir;
    }
    throw Error('All scratch slots active: ' + name);
}

function cleanTree(dir) {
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
    const [mode, root] = process.argv.slice(2);
    assert(mode === 'build' || mode === 'guest');
    if (mode === 'build') {
        checkedPath(root, { buildOnly: true, cache: true });
        assert(path.relative(build, root));
    } else {
        const install = path.basename(root).toLowerCase() === 'patch' ? path.dirname(root) : root;
        checkedPath(root);
        assert(path.dirname(install).toLowerCase() === short.toLowerCase() ||
            /^O:\\tmp\\n64\\w(?:95|98|me)c[0-9a-z]{0,2}\\WINDOWS$/i.test(install), 'Invalid guest install');
        for (const file of fs.readdirSync(root, { withFileTypes: true }))
            assert(!file.isSymbolicLink() && (!file.isFile() || fs.lstatSync(path.join(root, file.name)).nlink === 1));
    }
}
