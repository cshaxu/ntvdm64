import { createHash } from 'node:crypto';
import { parentPort, workerData, Worker } from 'node:worker_threads';
import fs from 'node:fs';
import path from 'node:path';
import { cmake, ctest } from '../cmake.mjs';
import { checkedPath, current } from '../output-path.mjs';

// Only deterministic checks with a declared input closure may opt in.
// Hash content and membership. Timestamps alone cannot qualify a hit.
const repo = path.resolve(import.meta.dirname, '../../..');
const digest = bytes => createHash('sha256').update(bytes).digest('hex');
const files = new Map();
const store = path.join(current, 'unit-proofs');
export const ninja = [process.cwd(), ...(process.env.PATH ?? process.env.Path).split(path.delimiter)]
    .map(dir => path.resolve(dir, 'ninja.exe')).find(file => fs.existsSync(file));
let tools;

export function fingerprint(roots, directories = []) {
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
            hash.update(contents ? 'F' + digest(fs.readFileSync(file)) : 'F');
        }
    }
    for (const group of [roots, directories]) for (const root of group) {
        const absolute = path.resolve(repo, root);
        if (fs.realpathSync.native(absolute).toLowerCase() !== absolute.toLowerCase()) throw Error('Redirected input');
        visit(absolute, group === roots);
    }
    return hash.digest('hex');
}

// The calling test retains its existing slot through worker exit. Hashing
// thousands of SDK inputs must not block process receipts or slot grants.
if (workerData?.unitFingerprint) parentPort.postMessage(fingerprint(...workerData.unitFingerprint));

export function backgroundFingerprint(roots, directories) {
    return new Promise((resolve, reject) => {
        const worker = new Worker(new URL(import.meta.url), {workerData:{unitFingerprint:[roots, directories]}, execArgv:[]});
        let result;
        worker.once('message', value => { result = value; });
        worker.once('error', reject);
        worker.once('exit', code => {
            if (code || !result) reject(new Error('Incomplete unit input fingerprint'));
            else resolve(result);
        });
    });
}

export function proofKey(domain, details, roots) {
    try {
        if (!roots.length || !domain || !details) return;
        if (!tools) {
            tools = fingerprint([process.execPath, cmake, ctest, ninja, import.meta.filename,
                'test.ini', 'test/support/fixture-process.mjs', 'test/support/unit/layers.mjs']);
        }
        // The delivery slot belongs to the CMake caller. Its cleanup contract
        // runs unconditionally. Launch IDs and optional timing output do not
        // affect these deterministic checks. Hash all other environment inputs.
        const env = Object.keys(process.env).sort().filter(name =>
            !['NTVDM_DELIVERY_TEST_ROOT', 'NTVDM_TRACE_ENTRY', 'NTVDM_SUITE_DESKTOP',
                'CODEX_TOOL_CALL_ID', 'BROWSER_USE_ACCESS_EXECUTOR_ID'].includes(name.toUpperCase()))
            .map(name => [name, process.env[name]]);
        const key = digest(JSON.stringify([domain, tools, process.arch, process.execArgv,
            process.cwd(), env, details, fingerprint(roots)]));
        files.set(key, path.join(store, digest(domain) + '.json'));
        return key;
    } catch {
        return undefined;
    }
}

// The build validates physical contracts. A unit run can only consume an
// intact result for these inputs. Do not key on the process's delivery slot.
export function buildProofKey(domain, details, roots) {
    if (!domain || !details || !roots.length) throw Error('Missing build proof inputs');
    const key = digest(JSON.stringify([domain, details, process.arch, process.versions.node,
        fingerprint([process.execPath, cmake, ctest, ninja, import.meta.filename,
            'test.ini', 'tools/build/test-inputs.mjs', 'test/support/fixture-process.mjs',
            'test/support/unit/layers.mjs', ...roots])]));
    files.set(key, path.join(repo, 'build/.ninja/unit-proofs', digest(domain) + '.json'));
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
