import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { run } from 'node:test';
import { toolCatalog } from '../tool-catalog.mjs';
import { checkedPath } from '../output-path.mjs';
import { fixtureOptions, repo, runnerTrace, writeJson } from '../fixture-process.mjs';

const start = performance.now();
const byCatalog = process.env.NTVDM_TRACE_ENTRY ? {} : undefined;
const { OutputRoot, Group } = fixtureOptions(['Group'], ['OutputRoot']);
const out = checkedPath(OutputRoot, {buildOnly:true});
assert.equal(process.env.NTVDM_UNIT_REPORT, 'stdout');
if (out) assert(!fs.existsSync(out), 'Expected fresh unit output: ' + out);
assert(Group === 'support' || Group === 'tools');
const sourceOf = file => path.relative(repo, file).replaceAll('\\', '/');
const {units:files} = toolCatalog(repo, Group);
assert(files.length, 'Empty unit group: ' + Group);
const pending = new Set(files);
const cases = [];
const inputs = {
    'batch-journal': 'ordered batch journal rows and invalid row variants',
    'cvid-local-storage': '34 rendered C-VID bodies and mutated frame definitions',
    'cvid-templates': 'original and new C-VID projections, XP blobs and SAS callback registrations',
    'delivery-fixtures': 'fixture catalog, output identities and observer locations',
    'delivery-retry': 'prior gate receipts and package, layer or selection changes',
    'delivery-timing': 'synthetic gate intervals, retry chains and incomplete receipts',
    'layer-scope': 'CMake changed-owner selection and invalid narrowing',
    'safe-power-off': 'LOGOS.SYS and NTCON surface pixels',
    'test-plan': 'gate plans, admission and cleanup traces, guest witnesses and CTest receipts',
    'unit-component-coverage': 'staged providers, production owners and guest exclusions',
    'win9x-cpu': 'Win9x version, VMM32 format and CPU profile matrix',
    'xp-declaration-lines': 'XP declaration bytes, PIF packing and register setters',
    'verify-integration-isolation': 'isolated launches, layer boundaries and in-memory observations across integration sources',
    'verify-component-symmetry': 'current component inventory, bindings and mutated registration snapshots',
    'verify-host-mirror-diffs': 'synthetic XP reference, exclusion witnesses and edit coordinates',
    'verify-library-build-boundary': 'actual source membership and simulated Ninja input and link maps'
};
const prepare = performance.now();
for await (const { type, data } of run({ files, isolation: 'none' })) {
    if (type !== 'test:pass' && type !== 'test:fail') continue;
    const file = data.file && path.resolve(data.file);
    assert(files.includes(file), 'Unexpected unit file: ' + file);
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
const report = { trace: byCatalog && runnerTrace(), cases, byCatalog, preparationMs: Math.round(prepare - start), buildMs: 0, executionMs };
const passed = !pending.size && cases.every(item => item.passed && item.component);
if (out && !passed) {
    checkedPath(out, {buildOnly:true, mkdir:true});
    writeJson(path.join(out, 'result.json'), report);
}
assert(!pending.size, 'Unit files without receipts: ' + [...pending].join(', '));
assert(passed, 'Test-support unit failed, skipped, or ran outside the selected files');
console.log(JSON.stringify(report));
