import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { run } from 'node:test';
import { fixtureOptions, freshEvidence, repo, writeJson } from '../fixture-process.mjs';

const start = performance.now();
const { OutputRoot } = fixtureOptions(['OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const directory = path.join(repo, 'test/support');
const files = fs.readdirSync(directory, { recursive: true })
    .filter(name => name.endsWith('.test.mjs')).sort().map(name => path.join(directory, name));
assert(files.length, 'No test-support units discovered');
const audit = path.join(repo, 'test/tools/audit');
files.push(path.join(audit, 'verify-component-symmetry.mjs'),
    path.join(audit, 'verify-host-mirror-diffs.mjs'), path.join(audit, 'verify-library-build-boundary.mjs'));
const prepare = performance.now();
const cases = [];
for await (const { type, data } of run({ files, isolation: 'none' })) {
    if (type !== 'test:pass' && type !== 'test:fail') continue;
    cases.push({
        component: data.file && path.dirname(path.resolve(data.file)) === audit ? 'tools' : 'test-support',
        architecture: 'host', name: data.name,
        source: data.file ? path.relative(repo, data.file).replaceAll('\\', '/') : null,
        elapsedMs: Math.round(data.details?.duration_ms ?? 0),
        passed: type === 'test:pass' && !data.skip && !data.todo
    });
    if (type === 'test:fail') console.error(data.details?.error ?? data.name);
}
const executionMs = Math.round(performance.now() - prepare);
writeJson(path.join(out, 'result.json'), {
    cases, preparationMs: Math.round(prepare - start), buildMs: 0, executionMs
});
assert(cases.length && cases.every(item => item.passed && item.source),
    'Test-support unit failed, skipped, or produced no receipt');
