import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath, claim, identity, shortRoot } from '../../support/output-path.mjs';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { packageComponents } from '../../support/package-manifest.mjs';

const marker = '.ntvdm64-test-stage.json';
const images = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
const excluded = /^(builds|logs2?|\.git|\.hg|\.svn|\.ntvdm64-test-stage\.json)$/i;

function input(file) {
    checkedPath(file, { buildOnly: true, cache: true });
    return fs.realpathSync(file);
}

// Resolve all source files and collisions before touching the previous package.
function packagePlan(source, options) {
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
    const names = topLevelNames?.length ? topLevelNames : fs.readdirSync(source).filter(n => !excluded.test(n));
    for (const name of new Set(names)) {
        assert(name && path.basename(name) === name && !/[\\/:*?"<>|]|[. ]$/.test(name));
        include(name, path.join(source, name));
    }
    const bin = files.has('system32\\run16.exe') ? 'system32' : '';
    if (bin) assert(!packageComponents.some(n => files.has(n.toLowerCase())), 'Mixed package layout');
    const attach = (dir, file, replace = false) => {
        const src = input(file);
        assert(fs.statSync(src).isFile());
        include(path.join(dir, path.basename(src)), src, replace);
    };
    for (const peer of nativePeers) {
        assert(/\.dll$/i.test(peer));
        attach(bin, peer);
    }
    const tests = testBesideBinary ? bin : path.join(testInBinary ? bin : '', 'tests', sub || '');
    if (sub) assert(!files.has(tests.toLowerCase()));
    for (const file of testFiles) {
        if (testBesideBinary) assert(/\.exe$/i.test(file) && ![...images, 'ntmon.exe'].includes(path.basename(file).toLowerCase()));
        attach(tests, file, replaceTestFiles);
    }
    const binaries = runtimeImages.map(name => {
        const row = files.get(path.join(bin, name).toLowerCase());
        return { name, sha256: hashFile(row.file) };
    });
    return { files, binaries };
}

// Key by physical path. Cleanup receipts require the active path to disappear.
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
        else fs.unlinkSync(file);
    }
}

function inventory(files) {
    const names = new Set();
    for (let name of files.keys())
        for (; name !== '.' && !names.has(name); name = path.dirname(name)) names.add(name);
    return names;
}

function reserve(noUsers) {
    for (const digit of '0123456789abcdef') {
        const dir = path.join(shortRoot(), digit);
        if (slots.has(dir)) continue;
        const idle = dir + '.idle';
        const cached = slots.get(idle);
        const lease = cached?.lease ?? claim(dir, 'runtime');
        if (!lease) continue;
        const old = cached ?? lease.previous;
        const prior = fs.existsSync(idle) ? idle : dir;
        let verified = false;
        if (fs.existsSync(prior)) {
            assert(old && old.id === identity(prior), 'Unknown runtime slot: ' + prior);
            assert(prior === dir || !fs.existsSync(dir), 'Runtime slot collision');
            if (!cached) verified = noUsers(prior, old.source) === true;
            if (prior === idle) fs.renameSync(idle, dir);
        } else fs.mkdirSync(dir);
        slots.delete(idle);
        lease.keep = true;
        return { dir, lease, old, verified };
    }
    throw Error('All physical runtime slots in use');
}

export function stagePackage(packageRoot, options, noUsers) {
    const source = input(packageRoot);
    assert(path.relative(path.join(repo, 'build'), source), 'Do not stage the entire build tree');
    const { files, binaries } = packagePlan(source, options);
    const { dir, lease, old, verified } = reserve(noUsers);
    const names = inventory(files);
    const id = identity(dir);
    // Only an intact receipt plus a quiescent runtime can own guest-created results.
    prune(dir, names, verified ? undefined : old?.names ?? new Set(old?.files));
    lease.save({ id, source, files: [...names, marker] });
    try {
        for (const { name, file } of files.values()) {
            const dest = path.join(dir, name);
            fs.mkdirSync(file ? path.dirname(dest) : dest, { recursive: true });
            if (file) {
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
                if (options.testBesideBinary && /\.exe$/i.test(name)) assert.equal(hashFile(dest), hashFile(file));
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
    slots.set(dir, { id, lease, names });
    return { root: dir, source };
}

export function parkPackage(dir) {
    const state = slots.get(dir);
    assert(state?.lease.dir === dir && identity(dir) === state.id, 'Not the staged runtime owner');
    prune(dir, state.names);
    const idle = dir + '.idle';
    fs.renameSync(dir, idle);
    slots.delete(dir);
    slots.set(idle, state);
}

process.on('exit', () => {
    for (const [idle, state] of slots) {
        if (idle === state.lease.dir) continue;
        assert(identity(idle) === state.id);
        prune(idle, new Set(), state.names);
        fs.rmdirSync(idle);
        state.lease.release();
    }
});
