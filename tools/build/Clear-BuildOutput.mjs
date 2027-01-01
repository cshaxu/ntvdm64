import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import { workRoot as workspace } from './TempPolicy.mjs';
export { workspace };

const repository = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));
const persistent = new Set(['.tools', 'fixtures', 'locks', 'test-l4/proofs']);
const tierRoots = new Set(['test-io', 'test-l3', 'test-l4']);
const generated = new Set('obj o lib a pdb map res ilk exp tlog log txt json jsonl csv tsv xml html png jpg bmp etl dmp ninja cmd bat ps1 mjs js py c h cpp def rsp exe dll manifest err out'.split(' '));
const sha256 = input => createHash('sha256').update(input).digest('hex').toUpperCase();
// A verified zero-length regular file has exactly one possible content digest.
const emptyDigest = sha256('');
const fileDigest = (file, stat) => stat.size === 0n ? emptyDigest : sha256(fs.readFileSync(file));
const windowsTicks = stat => stat.mtimeNs / 100n + 621355968000000000n;
const keyFor = (root, file) => path.relative(root, file).replaceAll(path.sep, '/');

function checkEntry(file, stat) {
    if (stat.isSymbolicLink()) {
        throw new Error('Link/junction refused: ' + file);
    }
    if (stat.isFile() && stat.nlink !== 1n) throw new Error('Hard link refused: ' + file);
    if (!stat.isFile() && !stat.isDirectory()) throw new Error('Unsupported filesystem entry: ' + file);
    return stat;
}

function inspected(file, stat = fs.lstatSync(file, { bigint: true }), real) {
    checkEntry(file, stat);
    if ((real ?? fs.realpathSync.native(file)).toLowerCase() !== file.toLowerCase())
        throw new Error('Link/junction refused: ' + file);
    return stat;
}

function exactTarget(repo, relative) {
    const parts = relative.split(/[\\/]/);
    if ((repo !== repository && /^(build|winnt[0-9]*|dos|win16|win32|w3[012]c)$/i.test(parts[0])) ||
        parts.some(part => !part || /[:*?\[\]\x00-\x1f]/.test(part) || /[ .]$/.test(part))) {
        throw new Error('Exact root-relative build target required: ' + relative);
    }
    const cache = parts[repo === repository ? 1 : 0].toLowerCase();
    if (persistent.has(cache) || persistent.has(parts.slice(0, 2).join('/').toLowerCase()) ||
        (tierRoots.has(cache) && parts.length === 1) || (cache === '.ninja' && repo !== repository)) {
        throw new Error('Persistent cache refused: ' + relative);
    }
    let current = repo, stat;
    for (const part of parts) {
        current = path.join(current, part);
        stat = inspected(current);
        if (cache === '.ninja' && stat.isDirectory() &&
            ['build.ninja', 'CMakeCache.txt'].some(name => fs.existsSync(path.join(current, name)))) {
            throw new Error('Configured Ninja cache refused: ' + relative);
        }
    }
    return { current, stat };
}

function inspectTree(file, key, visit, stat = fs.lstatSync(file, { bigint: true }), deferLeaves = false) {
    const name = path.basename(file).toLowerCase();
    if (['.git', '.hg', '.svn'].includes(name) || path.extname(name) === '.git') {
        throw new Error('Version-control data refused: ' + file);
    }
    // Standalone generated leaves are only counted here. Check canonical
    // paths before reading content or deleting, including deferred leaves.
    if (deferLeaves && stat.isFile()) checkEntry(file, stat);
    else inspected(file, stat);
    const children = stat.isDirectory() ? fs.readdirSync(file) : undefined;
    visit(file, stat, key, name, children);
    if (children) for (const child of children)
        inspectTree(path.join(file, child), key + '/' + child, visit, undefined, deferLeaves);
}

function loadManifest(repo, manifest) {
    if (typeof manifest !== 'string') return manifest;
    const file = path.resolve(repo, manifest);
    const relative = path.relative(repo, fs.realpathSync(file));
    if (!relative || relative === '..' || relative.startsWith('..' + path.sep) || path.isAbsolute(relative)) {
        throw new Error('Ownership manifest must be repository-local');
    }
    return JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
}

export function clearBuildOutput(options) {
    return prepareBuildCleanup(options)();
}

export function prepareBuildCleanup({ target = [], ownershipManifest, inventory = false, checkResidual = false,
    tasksExited = false, apply = false, standalone = false } = {}) {
    const repo = target.length && target.every(t => t.startsWith('build/.ninja/')) ? repository : workspace;
    const build = repo === repository ? path.join(repo, 'build') : workspace;
    if (!fs.existsSync(build) && !target.length) return () => [];
    inspected(build);
    if (!target.length) {
        const rows = [];
        for (const name of fs.readdirSync(build)) {
            const dir = path.join(build, name);
            inspected(dir);
            const entries = tierRoots.has(name.toLowerCase()) ? fs.readdirSync(dir).map(file => name + '/' + file) : [name];
            for (const entry of entries) rows.push({ Path: entry, Persistent: persistent.has(entry.toLowerCase()) });
        }
        const residue = rows.filter(row => !row.Persistent);
        if (checkResidual && residue.length) throw new Error('Non-cache build residue: ' + residue.map(row => row.Path).join(', '));
        return () => rows;
    }
    if (checkResidual) throw new Error('Residual inspection does not accept deletion targets');
    if (inventory && apply) throw new Error('Inventory cannot delete');
    if (apply && !tasksExited) throw new Error('Inspect and join target owners first, then explicitly attest --tasks-exited');
    if (!ownershipManifest && !inventory) throw new Error('A reviewed exact-target ownership manifest is required');
    const plans = new Map();
    const snapshots = [];
    const reviewRequired = [];
    for (const relative of target) {
        // exactTarget checks every ancestor and the root of this traversal.
        const { current: absolute, stat: rootStat } = exactTarget(repo, relative);
        const canonical = keyFor(repo, absolute);
        const lower = canonical.toLowerCase();
        for (const key of plans.keys())
            if (key === lower || key.startsWith(lower + '/') || lower.startsWith(key + '/'))
                throw new Error('Duplicate/overlapping targets refused');
        let bytes = 0;
        let count = 0;
        const members = [];
        inspectTree(absolute, canonical, (file, stat, key, name, children) => {
            const directory = stat.isDirectory();
            const ticks = windowsTicks(stat);
            const item = { file, directory, children, size: stat.size, ticks, ino: stat.ino, dev: stat.dev };
            if (apply) snapshots.push(item);
            members.push(directory ? 'D' + key : 'F' + key + '\t' + stat.size + '\t' + ticks);
            if (directory) return;
            if (!generated.has(path.extname(name).slice(1)) ||
                /^(command|krnl386|krnl286|win386|user|gdi|winmine|sol|write|ntdos|ntio)\./i.test(name)) {
                // Empty files need no first-pass read. All leaves still require canonical recheck.
                if (standalone && stat.size) inspected(file, stat);
                const digest = fileDigest(file, stat);
                item.digest = digest;
                reviewRequired.push({ Path: key, Kind: 'ReviewRequired', Bytes: Number(stat.size), Sha256: digest });
            }
            bytes += Number(stat.size);
            ++count;
        }, rootStat, standalone && apply);
        const inventoryHash = sha256(members.sort().join('\n'));
        plans.set(lower, { Path: canonical, Owner: 'unverified', Files: count, Bytes: bytes,
            InventorySha256: inventoryHash, Applied: apply });
    }
    const rows = [...reviewRequired, ...plans.values()];
    if (inventory) return () => rows;
    const manifest = typeof ownershipManifest === 'function'
        ? ownershipManifest(rows.map(row => ({ ...row }))) : loadManifest(repo, ownershipManifest);
    for (const [key, plan] of plans) {
        const owners = manifest.targets.filter(entry => entry.path.toLowerCase() === key);
        if (owners.length !== 1 || !owners[0].owner || !owners[0].reason) throw new Error('Unknown ownership: ' + plan.Path);
        plan.Owner = owners[0].owner;
        if (apply && owners[0].inventorySha256?.toUpperCase() !== plan.InventorySha256)
            throw new Error('Unreviewed tree membership or metadata changed: ' + plan.Path);
    }
    const reviews = new Map();
    for (const entry of manifest?.reviewedFiles ?? []) {
        const key = entry.path.toLowerCase();
        if (reviews.has(key)) throw new Error('Duplicate file review: ' + entry.path);
        reviews.set(key, entry);
    }
    for (const row of reviewRequired) {
        const review = reviews.get(row.Path.toLowerCase());
        if (!review?.reason || row.Sha256 !== review.sha256?.toUpperCase())
            throw new Error('Configuration/media/unknown content needs exact hash review: ' + row.Path);
    }
    function recheck({ file, directory, size, ticks, ino, dev, digest, children }, stat, currentDigest) {
        if (ino !== stat.ino || dev !== stat.dev || directory !== stat.isDirectory() ||
            (!directory && size !== stat.size) || windowsTicks(stat) !== ticks ||
            (children && JSON.stringify(fs.readdirSync(file)) !== JSON.stringify(children)) ||
            (digest && (currentDigest ?? fileDigest(file, stat)) !== digest)) {
            throw new Error('Target changed during preflight: ' + file);
        }
    }
    function remove() {
        for (const { file, directory } of snapshots.reverse()) {
            if (directory) fs.rmdirSync(file);
            else fs.unlinkSync(file);
        }
        return [...plans.values()];
    }
    async function eachFile(width, action) {
        const files = snapshots.filter(row => !row.directory).values();
        async function worker() {
            for (const row of files) await action(row);
        }
        const results = await Promise.allSettled(Array.from({length: width}, worker));
        for (const result of results) if (result.status === 'rejected') throw result.reason;
    }
    async function cleanupFiles(permit) {
        if (permit) await permit();
        await eachFile(4, async row => {
            const stat = await fs.promises.lstat(row.file, { bigint: true });
            inspected(row.file, stat, await fs.promises.realpath(row.file));
            recheck(row, stat, row.digest && (stat.size === 0n ? emptyDigest : sha256(await fs.promises.readFile(row.file))));
        });
        await eachFile(4, row => fs.promises.unlink(row.file));
        for (const row of snapshots.reverse()) if (row.directory) fs.rmdirSync(row.file);
        return [...plans.values()];
    }
    return (parallel = false, permit) => {
        // Recheck the whole set before the first removal. The caller owns
        // quiescence. Remove only inventoried entries, with children first.
        if (apply) for (const relative of target) exactTarget(repo, relative);
        if (parallel) {
            // Validate all parents before opening any leaf concurrently.
            for (const row of snapshots) if (row.directory) recheck(row, inspected(row.file));
            return cleanupFiles(permit);
        }
        for (const row of snapshots) recheck(row, inspected(row.file));
        return remove();
    };
}

function parseArguments(args) {
    const options = { target: [] };
    const flags = { inventory: 'inventory', apply: 'apply', checkresidual: 'checkResidual', tasksexited: 'tasksExited' };
    let i = 0;
    const value = () => args[i] && !args[i].startsWith('-');
    while (i < args.length) {
        const arg = args[i++];
        const option = arg.startsWith('-') ? arg.replaceAll('-', '').toLowerCase() : '';
        if (Object.hasOwn(flags, option)) options[flags[option]] = true;
        else if (option === 'ownershipmanifest' && value()) options.ownershipManifest = args[i++];
        else if (option === 'target' && value()) {
            while (value()) options.target.push(args[i++]);
        } else throw new Error('Invalid cleanup option: ' + arg);
    }
    return options;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    try {
        console.log(JSON.stringify(clearBuildOutput(parseArguments(process.argv.slice(2))), null, 2));
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
