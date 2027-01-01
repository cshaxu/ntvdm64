import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath, claim, identity, shortRoot } from '../../support/output-path.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { inputs as fixedHost } from '../../../src/addon/test/host/inputs.mjs';
import { packageComponents } from '../../support/package-manifest.mjs';

const marker = '.ntvdm64-test-stage.json';
const images = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
const excluded = /^(builds|logs2?|\.git|\.hg|\.svn|\.ntvdm64-test-stage\.json)$/i;

function input(file) {
    checkedPath(file, { buildOnly: true, cache: true });
    return fs.realpathSync(file);
}

// Resolve all source files and collisions before touching the previous package.
export function packagePlan(source, options, workOnly = false) {
    const { runtimeImages = images, topLevelNames, nativePeers = [], testFiles = [],
        testSubdirectory: sub, testInBinary, testBesideBinary, replaceTestFiles } = options;
    assert(runtimeImages.length && runtimeImages.every(name => images.includes(name.toLowerCase())));
    assert(!sub || (/^[a-z0-9_-]+$/i.test(sub) && testFiles.length));
    assert(!testInBinary || testFiles.length);
    assert(!replaceTestFiles || testBesideBinary);
    assert(!testBesideBinary || (testFiles.length && !testInBinary && !sub));
    const files = new Map();
    function include(name, file, replace = false) {
        const key = name.toLowerCase();
        assert(!excluded.test(path.basename(name)) && (!files.has(key) || replace), 'Stage collision: ' + name);
        const stat = fs.lstatSync(file);
        assert(!stat.isSymbolicLink() && (stat.isDirectory() || stat.isFile()), 'Linked package input');
        files.set(key, { name, file: stat.isDirectory() ? null : file });
        if (stat.isDirectory()) for (const child of fs.readdirSync(file))
            include(path.join(name, child), path.join(file, child));
    }
    const names = workOnly ? [] : topLevelNames?.length ? topLevelNames : fs.readdirSync(source).filter(n => !excluded.test(n));
    for (const name of new Set(names)) {
        assert(name && path.basename(name) === name && !/[\\/:*?"<>|]|[. ]$/.test(name));
        include(name, path.join(source, name));
    }
    const bin = files.has('system32\\run16.exe') ? 'system32' : '';
    if (bin) assert(!packageComponents.some(n => files.has(n.toLowerCase())), 'Mixed package layout');
    const attach = (dir, file, replace = false) => {
        // Only declared, read-only attachments may come from assets. Package
        // roots and every output remain subject to the scratch-root policy.
        const key = path.relative(path.join(repo, 'assets/test'), file).split(path.sep).join('/');
        const fixed = Object.hasOwn(fixedHost, key);
        const src = fixed ? fs.realpathSync(file) : input(file);
        if (fixed) assert.equal(src.toLowerCase(), path.resolve(file).toLowerCase(), 'Linked payload');
        assert(fs.statSync(src).isFile());
        include(path.join(dir, path.basename(src)), src, replace);
    };
    for (const peer of nativePeers) {
        assert(/\.dll$/i.test(peer));
        attach(bin, peer);
    }
    const tests = testBesideBinary ? bin : path.join(testInBinary ? bin : '', 'tests', sub || '');
    if (sub) assert(!files.has(tests.toLowerCase()));
    // Source directories precede their files. Only attached tests can add a new parent.
    if (testFiles.length && tests && !files.has(tests.toLowerCase()))
        files.set(tests.toLowerCase(), { name: tests, file: null });
    for (const file of testFiles) {
        if (testBesideBinary) assert(/\.exe$/i.test(file) && ![...images, 'ntmon.exe'].includes(path.basename(file).toLowerCase()));
        attach(tests, file, replaceTestFiles);
    }
    const binaries = workOnly ? [] : runtimeImages.map(name => {
        const row = files.get(path.join(bin, name).toLowerCase());
        row.sha256 ??= hashFile(row.file);
        return { name, sha256: row.sha256 };
    });
    return { files, binaries };
}

// Hold the lease across cases. A read handle on any descendant can block a Windows directory rename.
const slots = new Map();


// Keep only the reusable input files within a batch. No guest result,
// mutable installation or prior receipt may become an input to the next case.
function prune(root, keep, known) {
    const entries = fs.readdirSync(root, { recursive: true, withFileTypes: true });
    const names = entries.map(entry => {
        const file = path.join(entry.parentPath, entry.name);
        const key = path.relative(root, file).toLowerCase();
        assert(!entry.isSymbolicLink() && !['.git', '.hg', '.svn'].includes(entry.name.toLowerCase()));
        assert(entry.isDirectory() || (entry.isFile() && fs.lstatSync(file).nlink === 1), 'Unsafe stage file');
        if (known) assert(known.has(key), 'Unrecognized abandoned stage entry: ' + key);
        return { file, key, directory: entry.isDirectory() };
    });
    for (const { file, key, directory } of names.reverse()) {
        if (keep.has(key)) continue;
        if (directory) fs.rmdirSync(file);
        else releaseFile(file);
    }
}

// An image section can outlive its last visible process. Wait only on a
// sharing failure, never relaunch a case or discard a different file.
function releaseFile(file) {
    let first;
    for (let waits = 0; ; ++waits) {
        try { return fs.unlinkSync(file); }
        catch (error) {
            if (waits === 4 || !['EPERM', 'EBUSY'].includes(error.code) || !/\.(exe|dll)$/i.test(file)) throw error;
            first ??= fs.lstatSync(file, { bigint: true });
            Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 50 * (waits + 1));
            const now = fs.lstatSync(file, { bigint: true });
            assert(now.isFile() && now.nlink === 1n && now.dev === first.dev && now.ino === first.ino);
        }
    }
}

function inventory(files) {
    const names = new Set();
    for (let name of files.keys())
        for (; name !== '.' && !names.has(name); name = path.dirname(name)) names.add(name);
    return names;
}

const digits = '0123456789abcdef';
function reserve(noUsers, root = shortRoot()) {
    // Reuse our leased files before competing for a newly freed lower slot.
    const parked = [...slots.keys()].find(dir => path.dirname(dir) === root && slots.get(dir).parked);
    for (const digit of parked ? path.basename(parked) : digits) {
        const dir = path.join(root, digit);
        const cached = slots.get(dir);
        if (cached && !cached.parked) continue;
        const lease = cached?.lease ?? claim(dir, 'runtime');
        if (!lease) continue;
        assert(!fs.existsSync(dir + '.idle'), 'Legacy runtime slot: ' + dir);
        const old = cached ?? lease.previous;
        let verified = false;
        if (fs.existsSync(dir)) {
            assert(old && old.id === identity(dir), 'Unknown runtime slot: ' + dir);
            if (!cached) verified = noUsers(dir, old.source) === true && !old.batch;
        } else {
            assert(!cached, 'Missing runtime slot: ' + dir);
            fs.mkdirSync(dir);
        }
        slots.delete(dir);
        lease.keep = true;
        return { dir, lease, old, verified };
    }
    throw Error('All physical runtime slots in use');
}

// WOW resolves these two writable names at the installation root. A registry
// commit replaces the file but preserves its entire base before the overlay.
export async function withWowProfile(run) {
    let owned, failure;
    function create(dir, name, data) {
        assert(!owned && (name === 'NTVDM.REG' || name === 'PROGMAN.INI'));
        const file = checkedPath(path.join(dir, name));
        const base = name === 'NTVDM.REG' ? ';WOW ' + process.pid + ' ' + process.hrtime.bigint() + '\r\n' : null;
        const fd = fs.openSync(file, 'wx');
        try {
            owned = {file, base, id: fs.fstatSync(fd, {bigint:true})};
            fs.writeFileSync(fd, base ?? data);
        } finally { fs.closeSync(fd); }
    }
    try { return await run(create); }
    catch (error) { failure = error; throw error; }
    finally {
        if (owned) {
            try { releaseProfile(owned, !failure); }
            catch (error) {
                if (!failure) throw error;
                throw new AggregateError([failure, error], failure.message + ' / ' + error.message);
            }
        }
    }
}

function releaseProfile({file, base, id}, success) {
    const now = fs.lstatSync(checkedPath(file), {bigint:true});
    const same = now.dev === id.dev && now.ino === id.ino && now.birthtimeNs === id.birthtimeNs;
    assert(now.isFile() && now.nlink === 1n, 'Unexpected WOW profile ' + file);
    const committed = base && now.size <= 65536n &&
        fs.readFileSync(file, 'latin1').startsWith(base + ';NTVDM64-OVERLAY-V1\r\n');
    assert(same || committed, 'Replaced WOW profile ' + file);
    fs.unlinkSync(file);
    if (base && success) assert(committed, 'Missing WOW registry commit ' + file);
}

export async function withCaseDirectory(source, options, run) {
    const {files} = packagePlan(source, options, true);
    const {dir, lease, old} = reserve(() => false);
    const id = identity(dir);
    if (old) {
        try { prune(dir, new Set(), old.names ?? new Set(old.files)); }
        catch (error) { lease.release(true); throw error; }
    }
    try {
        lease.save({id, source, attemptId:process.env.NTVDM_TEST_BATCH, files: [...inventory(files)]});
        for (const {name, file} of files.values()) {
            const dest = path.join(dir, name);
            if (file) fs.copyFileSync(file, dest, fs.constants.COPYFILE_EXCL);
            else fs.mkdirSync(dest, {recursive:true});
        }
        return await run(dir);
    } finally {
        assert.equal(identity(dir), id);
        discard(dir, {lease});
    }
}

export function stagePackage(packageRoot, options, noUsers) {
    const source = input(packageRoot);
    assert(path.relative(path.join(repo, 'build'), source), 'Do not stage the entire build tree');
    const { files, binaries } = packagePlan(source, options);
    const slotRoot = options.slotRoot && checkedPath(options.slotRoot, { buildOnly: true });
    const { dir, lease, old, verified } = reserve(noUsers, slotRoot);
    const names = inventory(files);
    const id = identity(dir);
    // Only an intact receipt plus a quiescent runtime can own guest-created results.
    prune(dir, names, verified ? undefined : old?.names ?? new Set(old?.files));
    lease.save({ id, source, attemptId:process.env.NTVDM_TEST_BATCH, files: [...names, marker] });
    try {
        for (const { name, file, sha256 } of files.values()) {
            const dest = path.join(dir, name);
            if (!file) fs.mkdirSync(dest, { recursive: true });
            else {
                // Compare guest media too. Always refresh configuration and logs.
                const image = /\.(exe|dll|com|sys|drv|hlp|cpi|mod|pro)$/i.test(name);
                const expected = (old || options.testBesideBinary) && image ? sha256 ?? hashFile(file) : null;
                if (expected && old && fs.existsSync(dest) && hashFile(dest) === expected) continue;
                try { fs.copyFileSync(file, dest); }
                catch (error) {
                    // Windows may deny writes to mapped or hidden guest DLLs.
                    // Reuse identical bytes, otherwise update only
                    // the existing, validated file and preserve its identity.
                    if (error.code !== 'EPERM' || !old) throw error;
                    const bytes = fs.readFileSync(file);
                    if (!fs.readFileSync(dest).equals(bytes)) {
                        const fd = fs.openSync(dest, 'r+');
                        try {
                            fs.ftruncateSync(fd, 0);
                            fs.writeFileSync(fd, bytes);
                        } finally { fs.closeSync(fd); }
                    }
                }
                if (expected) assert.equal(hashFile(dest), expected);
            }
        }
        fs.writeFileSync(path.join(dir, marker), JSON.stringify({
            schema: 1, source, createdUtc: new Date().toISOString(), binaries
        }), { flag: 'wx' });
    } catch (error) {
        assert.equal(identity(dir), id);
        prune(dir, new Set(), new Set([...names, marker]));
        fs.rmdirSync(dir);
        lease.release();
        throw error;
    }
    slots.set(dir, { id, lease, names, source, slotRoot });
    return { root: dir, source, slotRoot };
}

function discard(dir, state) {
    prune(dir, new Set(), state.parked ? state.names : undefined);
    fs.rmdirSync(dir);
    slots.delete(dir);
    state.lease.release();
}

function activePackage(dir) {
    const state = slots.get(dir);
    assert(state && !state.parked && identity(dir) === state.id, 'Not the staged runtime owner');
    return state;
}

export function resetPackage(dir) {
    prune(dir, new Set([...activePackage(dir).names, marker]));
}

export function parkPackage(dir, remove = false) {
    const state = activePackage(dir);
    if (remove) return discard(dir, state);
    prune(dir, state.names);
    state.parked = true;
}

process.on('exit', () => {
    for (const [dir, state] of slots) {
        if (!state.parked) continue;
        assert(identity(dir) === state.id);
        discard(dir, state);
    }
});

// The delivery already contains the complete candidate. Lend its directory
// to the batch by rename on the same volume. Never overwrite an unknown tree.
export function lendPackage(source) {
    const original = checkedPath(source, { buildOnly: true });
    const id = identity(original);
    for (let index = 0; index < 16; index++) {
        // NTDOS stores the short root twice in its 64-byte SHELL record
        // alongside a 35-byte command suffix including NUL.
        const base = shortRoot();
        const root = path.join(base, 'winnt' + (index || ''));
        assert(Buffer.byteLength(root) <= 14, 'Shorten test.ini Path for the NTDOS SHELL record');
        const lease = claim(root, 'product');
        if (!lease) continue;
        try {
            assert(!fs.existsSync(root), 'Occupied batch package: ' + root);
            lease.save({id, original, attemptId:process.env.NTVDM_TEST_BATCH});
            fs.renameSync(original, root);
        } catch (error) {
            lease.release(!!lease.previous);
            throw error;
        }
        return { root, restore() {
            assert.equal(identity(root), id, 'Batch package identity changed');
            assert(!fs.existsSync(original), 'Candidate destination occupied');
            fs.renameSync(root, original);
            lease.release();
        }};
    }
    throw Error('All batch packages in use');
}
