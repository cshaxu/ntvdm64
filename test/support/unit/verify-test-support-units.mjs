import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { run } from 'node:test';
import { fixtureOptions, freshEvidence, repo, writeJson } from '../fixture-process.mjs';

const start = performance.now();
const { OutputRoot, Group } = fixtureOptions(['OutputRoot', 'Group']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
assert(Group === 'support' || Group === 'tools');
const dir = path.join(repo, 'test', Group);
const suffix = Group === 'support' ? '.test.mjs' : '.mjs';
const files = fs.readdirSync(dir, {recursive: true}).filter(name => name.endsWith(suffix))
    .sort().map(name => path.join(dir, name));
assert(files.length, 'Empty test group: ' + Group);
const known = new Set(files);
const pending = new Set(known);
const prepare = performance.now();
const cases = [];
for await (const { type, data } of run({ files, isolation: 'none' })) {
    if (type !== 'test:pass' && type !== 'test:fail') continue;
    const file = data.file && path.resolve(data.file);
    assert(known.has(file), 'Unexpected unit file: ' + file);
    pending.delete(file);
    cases.push({
        component: Group === 'support' ? 'test-support' : 'tools',
        architecture: 'host', name: data.name,
        source: file ? path.relative(repo, file).replaceAll('\\', '/') : null,
        elapsedMs: Math.round(data.details?.duration_ms ?? 0),
        passed: type === 'test:pass' && !data.skip && !data.todo
    });
    if (type === 'test:fail') console.error(data.details?.error ?? data.name);
}
const executionMs = Math.round(performance.now() - prepare);
writeJson(path.join(out, 'result.json'), {
    cases, preparationMs: Math.round(prepare - start), buildMs: 0, executionMs
});
assert(!pending.size, 'Unit files without receipts: ' + [...pending].join(', '));
assert(cases.every(item => item.passed && item.component),
    'Test-support unit failed, skipped, or ran outside the selected files');
