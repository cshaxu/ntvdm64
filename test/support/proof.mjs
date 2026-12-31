import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { toolIdentity } from '../../tools/build/tool-identity.mjs';
export { toolIdentity };
import { cmake, ctest } from './cmake.mjs';
import { checkedPath } from './output-path.mjs';

// Only deterministic checks with a declared input closure may opt in.
// Hash content and membership. Timestamps alone cannot qualify a hit.
const repo = path.resolve(import.meta.dirname, '../..');
const digest = bytes => createHash('sha256').update(bytes).digest('hex');
const files = new Map();
export const ninja = [process.cwd(), ...(process.env.PATH ?? process.env.Path).split(path.delimiter)]
    .map(dir => path.resolve(dir, 'ninja.exe')).find(file => fs.existsSync(file));

// A view lives only for synchronous discovery and its corresponding key.
// Callers take fresh views after executing any task.
export function sourceInput(file, view) {
    if (view.get(file)?.source === undefined) {
        const bytes = fs.readFileSync(file);
        view.set(file, {source:bytes.toString('utf8'), digest:digest(bytes)});
    }
    return view.get(file).source;
}

// Follow static ESM references without executing the test. Callers list
// conditional imports, non-JS assets and launched programs separately.
export function moduleInputs(...entries) {
    return moduleClosure(entries);
}

export function moduleClosure(entries, excluded, view) {
    const files = new Set(entries.map(file => path.resolve(repo, file)));
    for (const file of files) {
        const source = view ? sourceInput(file, view) : fs.readFileSync(file, 'utf8');
        if (excluded) {
            // Follow literal conditional imports too. A computed dependency
            // cannot certify a hit. The caller knows branches it never runs.
            for (const [token, name] of source.matchAll(/\b(?:import|require)\s*\(\s*(?:['"]([^'"]+)['"]\s*\))?/g)) {
                if (name?.startsWith('node:')) continue;
                if (!name?.startsWith('.')) throw Error('Unresolved dependency in ' + file + ': ' + token);
                const target = path.resolve(path.dirname(file), name);
                if (!excluded.includes(target)) files.add(target);
            }
        }
        for (const [, name] of source.matchAll(/(?:\bfrom\s*|\bimport\s*)['"](\.[^'"]+)['"]/g))
            files.add(path.resolve(path.dirname(file), name));
    }
    return [...files];
}

// A batch admits its input names before any lease can add writable peers.
// Recheck every admitted object, without opening files owned by other leases.
export function treeDigest(root, names = fs.readdirSync(root, {recursive:true}).sort(), view) {
    const hash = createHash('sha256');
    if (!fs.lstatSync(root).isDirectory()) throw Error('Invalid tree root ' + root);
    for (const name of names) {
        const file = path.join(root, name);
        const stat = fs.lstatSync(file);
        if (!stat.isFile() && !stat.isDirectory()) throw Error('Unexpected tree entry ' + file);
        hash.update(JSON.stringify(name));
        if (stat.isDirectory()) hash.update('D');
        else {
            // Admission uses the native spelling, enumeration may retain a different root case.
            const input = view?.get(file) ?? view?.get(fs.realpathSync.native(file));
            hash.update('F' + (input?.digest ?? digest(fs.readFileSync(file))));
        }
    }
    return hash.digest('hex');
}

export function fingerprint(roots, directories = [], view) {
    const hash = createHash('sha256');
    function visit(file, contents, stat = fs.lstatSync(file)) {
        if (stat.isSymbolicLink()) throw Error('Linked input');
        hash.update(JSON.stringify(file));
        if (stat.isDirectory()) {
            hash.update('D');
            const entries = fs.readdirSync(file, {withFileTypes:true});
            entries.sort((a,b) => a.name < b.name ? -1 : a.name > b.name ? 1 : 0);
            for (const entry of entries) visit(path.join(file, entry.name), contents, entry);
        } else {
            if (!stat.isFile()) throw Error('Unsupported input');
            if (!contents) return hash.update('F');
            const cached = view?.get(file);
            const value = cached?.digest ?? digest(fs.readFileSync(file));
            if (view && !cached) view.set(file, {digest:value});
            hash.update('F' + value);
        }
    }
    for (const group of [roots, directories]) for (const root of group) {
        const absolute = path.resolve(repo, root);
        if (fs.realpathSync.native(absolute).toLowerCase() !== absolute.toLowerCase()) throw Error('Redirected input');
        visit(absolute, group === roots);
    }
    return hash.digest('hex');
}

// The build validates physical contracts. A unit run can only consume an
// intact result for these inputs. Do not key on the process's delivery slot.
export function buildProofKey(domain, details, roots, tools = [cmake, ctest, ninja]) {
    if (!domain || !details || !roots.length) throw Error('Missing build proof inputs');
    return inputProofKey(domain, [details, tools.map(toolIdentity)], [import.meta.filename, 'tools/build/tool-identity.mjs',
            'test.ini', 'tools/build/test-inputs.mjs', 'test/support/fixture-process.mjs',
            'test/support/unit/layers.mjs', ...roots]);
}

const proofPath = domain => path.join(repo, 'build/.ninja/unit-proofs', digest(domain) + '.json');

export function invalidateProof(domain) {
    const file = checkedPath(proofPath(domain), {cache:true});
    if (fs.existsSync(file)) fs.unlinkSync(file);
}

export function inputProofKey(domain, details, roots, view) {
    const key = digest(JSON.stringify([domain, details, process.execPath, process.arch, process.versions.node, fingerprint(roots, [], view)]));
    files.set(key, proofPath(domain));
    if (process.env.NTVDM_BUILD_TEST_INPUTS === '1')
        console.log('unit-key ' + JSON.stringify([domain, key]));
    return key;
}

export function loadProof(key) {
    if (!files.has(key)) return;
    try {
        const proof = JSON.parse(fs.readFileSync(checkedPath(files.get(key), {cache:true}), 'utf8'));
        if (proof.key === key && proof.hash === digest(JSON.stringify([key, proof.data]))) return proof.data;
    } catch {
        // Missing, partial or invalid evidence forces normal execution.
    }
}

export function saveProof(key, data) {
    if (!files.has(key)) return;
    const file = checkedPath(files.get(key), {cache:true});
    checkedPath(path.dirname(file), {cache:true, mkdir:true});
    const hash = digest(JSON.stringify([key, data]));
    // Suite lock and distinct domains give each file a single writer.
    fs.writeFileSync(file, JSON.stringify({key, hash, data}));
}


// Only the build knows the source closure. Publish its selected records
// together after all producers, including platform qualification, succeed.
const index = 'unit-publication';
const indexKey = digest(JSON.stringify([index, repo, process.execPath, process.version, process.arch]));
// The coordinator owns the validated index. Workers receive its selected
// keys with the existing lane plan and open only their own records.
let publication = process.env.NTVDM_UNIT_REPORT === 'stdout' && process.env.NTVDM_UNIT_KEYS && {keys:JSON.parse(process.env.NTVDM_UNIT_KEYS)};
delete process.env.NTVDM_UNIT_KEYS;

export function beginPublication() {
    invalidateProof(index);
    publication = undefined;
    return {keys:{}, scope:process.env.NTVDM_LAYER_SCOPE || 'all'};
}

export function publishUnits(data) {
    files.set(indexKey, proofPath(index));
    saveProof(indexKey, data);
}

export function unitPublication() {
    if (publication) return publication;
    files.set(indexKey, proofPath(index));
    const data = loadProof(indexKey);
    if (!data || (data.scope !== 'all' && data.scope !== (process.env.NTVDM_LAYER_SCOPE || 'all')))
        throw Error('Missing or incompatible unit publication. Build test inputs before L0.');
    return publication = data;
}

export function publishedProof(domain) {
    const key = unitPublication().keys[domain];
    if (key) {
        files.set(key, proofPath(domain));
        const data = loadProof(key);
        if (data !== undefined) return data;
    }
    throw Error('Missing or damaged unit proof: ' + domain + '. Rebuild test inputs.');
}
