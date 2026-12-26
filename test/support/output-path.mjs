import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';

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
    assert(parts[0]?.toLowerCase() !== 'fixtures', 'Read-only build inputs');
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
            release() {
                if (fs.existsSync(record)) fs.unlinkSync(record);
                leases.delete(dir);
                fs.closeSync(fd);
            }
        };
        leases.set(dir, lease);
        return lease;
    } catch (error) { fs.closeSync(fd); throw error; }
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
        lease.save({ id: identity(dir) });
        return dir;
    }
    throw Error('All scratch slots active: ' + name);
}

export async function withScratchDirectory(name, run, parent) {
    const dir = scratchDirectory(name, parent);
    const lease = leases.get(dir);
    const id = identity(dir);
    try {
        return await run(dir);
    } finally {
        assert.equal(leases.get(dir), lease, 'Scratch ownership changed');
        if (fs.existsSync(dir)) {
            assert.equal(identity(dir), id, 'Scratch directory replaced: ' + dir);
            cleanTree(dir);
        }
        lease.release();
    }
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
