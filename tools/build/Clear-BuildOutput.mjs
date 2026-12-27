import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repository = path.resolve(fileURLToPath(new URL('../../', import.meta.url)));
const persistent = new Set(['.tools', 'fixtures', 'locks']);
const config = fs.readFileSync(path.join(repository,'temp.ini'),'utf8').replaceAll('\\','/');
const match = /^\[temp\]\r?\nPath=(Z:\/ntvdm64)\r?\nMaxMB=[1-9]\d*\r?\n?$/.exec(config);
if (!match) throw Error('Invalid temp.ini');
const root = path.resolve(match[1]);
export const workspace = repository.toLowerCase().startsWith(root.toLowerCase()+path.sep) ?
    path.join(repository,'scratch') : root;
const generated = new Set('obj o lib a pdb map res ilk exp tlog log txt json jsonl csv tsv xml html png jpg bmp etl dmp ninja cmd bat ps1 mjs js py c h cpp def rsp exe dll manifest err out'.split(' '));
const sha256 = input => createHash('sha256').update(input).digest('hex').toUpperCase();
const windowsTicks = stat => stat.mtimeNs / 100n + 621355968000000000n;
const keyFor = (root, file) => path.relative(root, file).replaceAll(path.sep, '/');

function inspected(file) {
    const stat = fs.lstatSync(file, { bigint: true });
    if (stat.isSymbolicLink() || fs.realpathSync.native(file).toLowerCase() !== file.toLowerCase()) {
        throw new Error('Link/junction refused: ' + file);
    }
    if (stat.isFile() && stat.nlink !== 1n) throw new Error('Hard link refused: ' + file);
    if (!stat.isFile() && !stat.isDirectory()) throw new Error('Unsupported filesystem entry: ' + file);
    return stat;
}

function exactTarget(repo, relative) {
    const parts = relative.split(/[\\/]/);
    if ((repo === repository ? !relative.startsWith('build/.ninja/') : parts[0]?.toLowerCase() !== 'current') || parts.length < 2 ||
        parts.some(part => !part || /[:*?\[\]\x00-\x1f]/.test(part) || /[ .]$/.test(part))) {
        throw new Error('Exact repository-relative build target required: ' + relative);
    }
    const cache = parts[1].toLowerCase();
    if (persistent.has(cache) || (cache === '.ninja' && parts.length === 2)) {
        throw new Error('Persistent cache refused: ' + relative);
    }
    let current = repo;
    for (const part of parts) {
        current = path.join(current, part);
        const stat = inspected(current);
        if (cache === '.ninja' && stat.isDirectory() &&
            ['build.ninja', 'CMakeCache.txt'].some(name => fs.existsSync(path.join(current, name)))) {
            throw new Error('Configured Ninja cache refused: ' + relative);
        }
    }
    return current;
}

function inspectTree(file, visit) {
    const stat = inspected(file);
    const name = path.basename(file).toLowerCase();
    if (['.git', '.hg', '.svn'].includes(name) || path.extname(name) === '.git') {
        throw new Error('Version-control data refused: ' + file);
    }
    visit(file, stat);
    if (stat.isDirectory()) for (const child of fs.readdirSync(file)) inspectTree(path.join(file, child), visit);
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

export function clearBuildOutput({ target = [], ownershipManifest, inventory = false, checkResidual = false,
    tasksExited = false, apply = false } = {}) {
    const repo = target.length && target.every(t => t.startsWith('build/.ninja/')) ? repository : workspace;
    const build = path.join(repo, repo === repository ? 'build' : 'current');
    if (!fs.existsSync(build) && !target.length) return [];
    inspected(build);
    if (!target.length) {
        const rows = fs.readdirSync(build).map(name => {
            inspected(path.join(build, name));
            return { Path: 'current/' + name, Persistent: persistent.has(name.toLowerCase()) };
        });
        const residue = rows.filter(row => !row.Persistent);
        if (checkResidual && residue.length) throw new Error('Non-cache build residue: ' + residue.map(row => row.Path).join(', '));
        return rows;
    }
    if (checkResidual) throw new Error('Residual inspection does not accept deletion targets');
    if (inventory && apply) throw new Error('Inventory cannot delete');
    if (apply && !tasksExited) throw new Error('Inspect and join target owners first, then explicitly attest --tasks-exited');
    if (!ownershipManifest && !inventory) throw new Error('A reviewed exact-target ownership manifest is required');
    const manifest = inventory ? undefined : loadManifest(repo, ownershipManifest);
    const reviews = new Map();
    for (const entry of manifest?.reviewedFiles ?? []) {
        const key = entry.path.toLowerCase();
        if (reviews.has(key)) throw new Error('Duplicate file review: ' + entry.path);
        reviews.set(key, entry);
    }
    const plans = new Map();
    const snapshots = [];
    const reviewRequired = [];
    for (const relative of target) {
        const absolute = exactTarget(repo, relative);
        const canonical = keyFor(repo, absolute);
        const lower = canonical.toLowerCase();
        for (const key of plans.keys())
            if (key === lower || key.startsWith(lower + '/') || lower.startsWith(key + '/'))
                throw new Error('Duplicate/overlapping targets refused');
        const owners = inventory ? [{ owner: 'unverified', reason: 'read-only inventory' }]
            : manifest.targets.filter(entry => entry.path.toLowerCase() === lower);
        if (owners.length !== 1 || !owners[0].owner || !owners[0].reason) throw new Error('Unknown ownership: ' + canonical);
        const [owner] = owners;
        let bytes = 0;
        let count = 0;
        const members = [];
        inspectTree(absolute, (file, stat) => {
            const key = keyFor(repo, file);
            const directory = stat.isDirectory();
            const ticks = windowsTicks(stat);
            if (apply) snapshots.push({ file, directory, size: stat.size, ticks });
            members.push(directory ? 'D' + key : 'F' + key + '\t' + stat.size + '\t' + ticks);
            if (directory) return;
            const name = path.basename(file);
            if (!generated.has(path.extname(name).slice(1).toLowerCase()) ||
                /^(command|krnl386|krnl286|win386|user|gdi|winmine|sol|write|ntdos|ntio)\./i.test(name)) {
                const digest = sha256(fs.readFileSync(file));
                if (inventory) reviewRequired.push({ Path: key, Kind: 'ReviewRequired', Bytes: Number(stat.size), Sha256: digest });
                else {
                    const review = reviews.get(key.toLowerCase());
                    if (!review?.reason || digest !== review.sha256?.toUpperCase())
                        throw new Error('Configuration/media/unknown content needs exact hash review: ' + key);
                }
            }
            bytes += Number(stat.size);
            ++count;
        });
        const inventoryHash = sha256(members.sort().join('\n'));
        if (apply && owner.inventorySha256?.toUpperCase() !== inventoryHash) {
            throw new Error('Unreviewed tree membership or metadata changed: ' + canonical);
        }
        plans.set(lower, { Path: canonical, Owner: owner.owner, Files: count, Bytes: bytes,
            InventorySha256: inventoryHash, Applied: apply });
    }
    if (apply) {
        // Recheck the whole set before the first removal. The caller owns
        // quiescence. Remove only inventoried entries, with children first.
        for (const { file, directory, size, ticks } of snapshots) {
            const stat = inspected(file);
            if (directory !== stat.isDirectory() || (!directory && size !== stat.size) || windowsTicks(stat) !== ticks) {
                throw new Error('Target changed during preflight: ' + file);
            }
        }
        for (const { file, directory } of snapshots.reverse()) {
            if (directory) fs.rmdirSync(file);
            else fs.unlinkSync(file);
        }
    }
    return [...reviewRequired, ...plans.values()];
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
