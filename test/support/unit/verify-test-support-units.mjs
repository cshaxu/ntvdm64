import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { run } from 'node:test';
import { createHash } from 'node:crypto';
import { loadProof, proofKey, saveProof } from './proof.mjs';
import { checkedPath, current } from '../output-path.mjs';
import { fixtureOptions, repo, writeJson } from '../fixture-process.mjs';

const start = performance.now();
const byCatalog = process.env.NTVDM_TRACE_ENTRY ? {} : undefined;
let previous = start;
function phase(name) {
    if (!byCatalog) return;
    const now = performance.now();
    byCatalog[name] = Math.round(now - previous);
    previous = now;
}
const { OutputRoot, Group } = fixtureOptions(['OutputRoot', 'Group']);
const out = checkedPath(OutputRoot, {buildOnly:true});
const pipe = process.env.NTVDM_UNIT_REPORT === 'stdout';
assert(!fs.existsSync(out), 'Expected fresh unit output: ' + out);
if (!pipe) fs.mkdirSync(out);
assert(Group === 'support' || Group === 'tools');
const dir = path.join(repo, 'test', Group);
const suffix = Group === 'support' ? '.test.mjs' : '.mjs';
const files = fs.readdirSync(dir, {recursive: true}).filter(name => name.endsWith(suffix))
    .sort().map(name => path.join(dir, name));
assert(files.length, 'Empty test group: ' + Group);
const pending = new Set(files);
const cases = [];
const sourceOf = file => path.relative(repo, file).replaceAll('\\', '/');
const inputs = {
    'batch-journal': 'ordered batch journal rows and invalid row variants',
    'build-environments': 'owned child, failed setup and inherited x86/x64 environment deltas',
    'cvid-local-storage': '34 rendered C-VID bodies and mutated frame definitions',
    'cvid-templates': 'original and new C-VID projections, XP blobs and SAS callback registrations',
    'delivery-cleanup': 'real standalone and nested delivery trees, owner locks and retry receipts',
    'delivery-fixtures': 'fixture catalog, output identities and observer locations',
    'delivery-retry': 'prior gate receipts and package, layer or selection changes',
    'delivery-timing': 'synthetic gate intervals, retry chains and incomplete receipts',
    'layer-scope': 'CMake changed-owner selection and invalid narrowing',
    'output-path': 'test.ini, private runtime directories, alias and killed-owner probes',
    'safe-power-off': 'LOGOS.SYS and NTCON surface pixels',
    'sas-projection': 'isolated Ninja graph, source edits, invalid anchor and deleted output',
    'test-plan': 'gate plans, admission and cleanup traces, guest witnesses and CTest receipts',
    'typeahead-witness': 'ordered MEM screen pages and mutated snapshots',
    'unit-component-coverage': 'staged providers, production owners and guest exclusions',
    'unit-targets': 'compiler objects, CPU manifests and CMake graph metadata',
    'win9x-cpu': 'Win9x version, VMM32 format and CPU profile matrix',
    'wow-callback-correlation': 'nested callback trace and mismatched events',
    'xp-declaration-lines': 'XP declaration bytes, PIF packing and register setters',
    'console_text_snapshots_test': 'scrolling, repeated text and extending prompts',
    'verify-component-symmetry': 'current component inventory, bindings and mutated registration snapshots',
    'verify-package-stage': 'staged ownership, layout, recovered leases and simulated process occupancy',
    'verify-publication': 'manifest and image validation, independent publication transactions and rollback',
    'verify-host-mirror-diffs': 'synthetic XP reference, exclusion witnesses and edit coordinates',
    'verify-library-build-boundary': 'actual source membership and simulated Ninja input and link maps',
    'verify-headless-run': 'real supervisor, standard streams and descendant process lifetimes'
};
const proofs = [];
function certify(domain, sources, dependencies, details = {}) {
    const selected = files.filter(file => sources.includes(sourceOf(file)));
    if (selected.length !== sources.length) return;
    const key = proofKey(domain, details, [import.meta.filename, ...selected, ...dependencies]);
    if (!key) return;
    const rows = loadProof(key);
    if (Array.isArray(rows) && sources.every(source => rows.some(row => row.source === source)) &&
        rows.every(row => row.passed && row.proofKey === key && sources.includes(row.source))) {
        for (const file of selected) pending.delete(file);
        for (const row of rows) cases.push({...row, elapsedMs: 0, reused: true});
    } else proofs.push({key, sources});
}
phase('discovery');
if (Group === 'support') {
    const sas = 'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c';
    const helpers = ['test/support/cmake.mjs', 'test/support/output-path.mjs', 'tools/build/TempPolicy.mjs',
        'test/support/integration-process.mjs', 'test/support/integration-desktop.mjs', 'test/support/gate-budget.mjs'];
    certify('support-sas', ['test/support/sas-projection.test.mjs'],
        [...helpers, sas, 'tools/build/SourceProjection.cmake', 'tools/build/SasProjection.cmake'],
        { device: fs.statSync(current).dev });
    phase('sasProof');
    certify('support-cvid', ['test/support/cvid-local-storage.test.mjs', 'test/support/cvid-templates.test.mjs'],
        [...helpers, sas, 'test/support/cvid-render.mjs', 'tools/mvdm-templates/render.cmake',
            'src/mvdm-templates/original/cvidc', 'src/mvdm-templates/new/cvidc', 'docs/etc/evidence/t495-s14-p5-result.json']);
    phase('cvidProof');
} else {
    // Synthetic faults use copies. Live slot ownership and real release validation always run.
    certify('tools-publication', ['test/tools/build/verify-publication.mjs'], [
        'assets/release', 'test/tools/build/verify-delivery-package.cmake',
        'tools/build/native', 'tools/build/BuildFixtureGraph.cmake', 'tools/build/DeliveryPackage.cmake',
        'tools/build/OutputPath.cmake', 'tools/build/TempPolicy.cmake', 'tools/build/TempPolicy.mjs',
        'build/.ninja/build-tools/ntvdm-stage.exe', 'test/support/package-manifest.mjs',
        'test/support/output-path.mjs', 'test/support/cmake.mjs', 'test/support/integration-process.mjs',
        'test/support/integration-desktop.mjs', 'test/support/gate-budget.mjs'
    ]);
    phase('publicationProof');
    // Re-read the actual inventory and validate the binding ledgers on every run.
    // The negative fixtures mutate only this in-memory source map.
    const { snapshot } = await import('./component-snapshot.mjs');
    phase('componentSnapshot');
    const digest = createHash('sha256');
    for (const [name, content] of snapshot) {
        // Length prefixes keep adjacent entries distinct without escaping the entire corpus.
        digest.update(name.length + ':').update(name).update(content.length + ':').update(content);
    }
    phase('componentDigest');
    certify('tools-symmetry', ['test/tools/audit/verify-component-symmetry.mjs'],
        ['test/support/unit/component-snapshot.mjs', 'tools/audit/verify-component-symmetry.mjs', ...fs.readdirSync(path.join(repo, 'tools/audit'))
            .filter(name => name.endsWith('.csv')).map(name => 'tools/audit/' + name)],
        { inventory: digest.digest('hex') });
    phase('symmetryProof');
}
const prepare = performance.now();
const selected = new Set(pending);
for await (const { type, data } of run({ files: [...selected], isolation: 'none' })) {
    if (type !== 'test:pass' && type !== 'test:fail') continue;
    const file = data.file && path.resolve(data.file);
    assert(selected.has(file), 'Unexpected unit file: ' + file);
    pending.delete(file);
    const source = sourceOf(file);
    const proof = proofs.find(item => item.sources.includes(source));
    const elapsedMs = Math.round(data.details?.duration_ms ?? 0);
    if (byCatalog) byCatalog[source] = (byCatalog[source] ?? 0) + elapsedMs;
    cases.push({
        component: Group === 'support' ? 'test-support' : 'tools',
        architecture: 'host', name: data.name,
        source, fault: data.name, input: inputs[path.basename(file).replace(/(?:\.test)?\.mjs$/, '')] ?? source,
        proofKey: proof?.key,
        elapsedMs,
        passed: type === 'test:pass' && !data.skip && !data.todo
    });
    if (type === 'test:fail') console.error(data.details?.error ?? data.name);
}
const executionMs = Math.round(performance.now() - prepare);
const order = new Map(files.map((file, index) => [sourceOf(file), index]));
cases.sort((a, b) => order.get(a.source) - order.get(b.source));
const report = { cases, byCatalog, preparationMs: Math.round(prepare - start), buildMs: 0, executionMs };
const passed = !pending.size && cases.every(item => item.passed && item.component);
if (!pipe || !passed) {
    if (pipe) checkedPath(out, {buildOnly:true, mkdir:true});
    writeJson(path.join(out, 'result.json'), report);
}
assert(!pending.size, 'Unit files without receipts: ' + [...pending].join(', '));
assert(passed, 'Test-support unit failed, skipped, or ran outside the selected files');
for (const { key, sources } of proofs) saveProof(key, cases.filter(row => sources.includes(row.source)));
if (pipe) console.log(JSON.stringify(report));
