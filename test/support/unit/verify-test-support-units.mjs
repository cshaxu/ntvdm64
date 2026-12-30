import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { run } from 'node:test';
import { createHash } from 'node:crypto';
import { buildProofKey, loadProof, saveProof } from './proof.mjs';
import { execFileSync } from 'node:child_process';
import { cmake } from '../cmake.mjs';
import { checkedPath } from '../output-path.mjs';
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
const { OutputRoot, Group, Contracts } = fixtureOptions(['Group'], ['OutputRoot', 'Contracts']);
const physicalRun = Contracts === 'L1';
assert(!Contracts || physicalRun && process.env.NTVDM_SUITE_DESKTOP);
const out = !physicalRun && checkedPath(OutputRoot, {buildOnly:true});
if (!physicalRun) assert.equal(process.env.NTVDM_UNIT_REPORT, 'stdout');
if (out) assert(!fs.existsSync(out), 'Expected fresh unit output: ' + out);
assert(Group === 'support' || Group === 'tools');
const dir = path.join(repo, 'test', Group);
const suffix = Group === 'support' ? '.test.mjs' : '.mjs';
const catalog = fs.readdirSync(dir, {recursive: true}).filter(name => name.endsWith(suffix))
    .sort().map(name => path.join(dir, name));
const physical = catalog.filter(file => Group === 'tools'
    ? path.dirname(file) === path.join(dir, 'build')
    : fs.readFileSync(file, 'utf8').startsWith('// @tool-integration'));
const files = physicalRun ? physical : catalog.filter(file => !physical.includes(file));
assert(files.length && physical.length, 'Empty test group: ' + Group);
// Only these deterministic source transforms can be proven by the input
// build. Native binaries, clock, process and lifetime checks always execute.
async function sourceProof(group) {
    const symmetry = group === 'tools';
    const sources = symmetry ? ['test/tools/audit/verify-component-symmetry.mjs']
        : ['test/support/cvid-local-storage.test.mjs','test/support/cvid-templates.test.mjs',
           'test/support/layer-scope.test.mjs'];
    const inputs = symmetry ? ['test/support/unit/component-snapshot.mjs', 'tools/audit/verify-component-symmetry.mjs']
        : ['test/support/cvid-render.mjs','tools/mvdm-templates/render.cmake',
           'test/tools/build/layer-scope.cmake','tools/build/LayerScope.cmake',
           'src/mvdm-templates/original/cvidc','src/mvdm-templates/new/cvidc',
           'docs/etc/evidence/t495-s14-p5-result.json','src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c'];
    const settings = {sources, cwd: process.cwd(), node: process.env.NODE_OPTIONS, platform: process.platform};
    if (symmetry) {
        // Loading the checker also validates the binding ledgers and external consumers.
        const {snapshot} = await import('./component-snapshot.mjs');
        const hash = createHash('sha256');
        for (const [file, body] of snapshot) hash.update(JSON.stringify([file,body.length])).update(body, 'utf16le');
        settings.snapshot = hash.digest('hex');
    }
    const key = buildProofKey('unit-source-' + group, settings,
        [import.meta.filename, 'test/support/cmake.mjs', ...sources, ...inputs], symmetry ? [] : [cmake]);
    const proof = loadProof(key);
    const valid = Array.isArray(proof) && proof.length && sources.every(source =>
        proof.some(row => row.source === source)) && proof.every(row =>
        sources.includes(row.source) && row.passed && row.input && row.fault && row.name);
    return {key,sources,rows:valid ? proof : []};
}

const building = process.env.NTVDM_BUILD_TEST_INPUTS === '1';
const proof = physicalRun ? undefined : await sourceProof(Group);
const sourceOf = file => path.relative(repo, file).replaceAll('\\', '/');
const pending = new Set(files.filter(file => !proof ||
    (building ? proof.sources.includes(sourceOf(file)) && !proof.rows.length :
        !proof.rows.length || !proof.sources.includes(sourceOf(file)))));
const cases = (proof?.rows ?? []).map(row => ({...row,elapsedMs:0,reused:true,proofKey:proof.key}));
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
if (physicalRun && Group === 'support') {
    execFileSync(path.join(repo, 'build/.ninja/fixtures-x64/suite-desktop.exe'),
        ['--check-files'], {windowsHide:true});
}
const prepare = performance.now();
const selected = new Set(pending);
if (selected.size) for await (const { type, data } of run({ files: [...selected], isolation: 'none' })) {
    if (type !== 'test:pass' && type !== 'test:fail') continue;
    const file = data.file && path.resolve(data.file);
    assert(selected.has(file), 'Unexpected unit file: ' + file);
    pending.delete(file);
    const source = sourceOf(file);
    const elapsedMs = Math.round(data.details?.duration_ms ?? 0);
    if (byCatalog) byCatalog[source] = (byCatalog[source] ?? 0) + elapsedMs;
    cases.push({
        component: Group === 'support' ? 'test-support' : 'tools',
        architecture: 'host', name: data.name,
        source, fault: data.name, input: inputs[path.basename(file).replace(/(?:\.test)?\.mjs$/, '')] ?? source,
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
if (out && !passed) {
    checkedPath(out, {buildOnly:true, mkdir:true});
    writeJson(path.join(out, 'result.json'), report);
}
assert(!pending.size, 'Unit files without receipts: ' + [...pending].join(', '));
assert(passed, 'Test-support unit failed, skipped, or ran outside the selected files');
if (building && selected.size) saveProof(proof.key, cases);
if (physicalRun) {
    console.log(JSON.stringify({toolIntegration: Group, checks: cases.length, executionMs}));
} else console.log(JSON.stringify(report));
