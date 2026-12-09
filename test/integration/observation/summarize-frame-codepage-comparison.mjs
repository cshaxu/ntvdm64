import assert from 'node:assert/strict';
import path from 'node:path';
import { fixtureOptions, writeJson } from '../../support/fixture-process.mjs';
import { evidenceRoot, readObservation } from './performance-evidence.mjs';

const { ReportRoot } = fixtureOptions(['ReportRoot']);
const root = evidenceRoot(ReportRoot);
const order = ['baseline', 'candidate', 'candidate', 'baseline', 'baseline', 'candidate'];
const phases = ['frontend-codepage-total', 'frontend-video-commit', 'video-transfer'];
const identities = {};
const rows = [];
for (const [index, variant] of order.entries()) {
    const file = path.join(root, 'sample-' + index + '-' + variant, 'measurements.json');
    const record = JSON.parse(readObservation(file));
    for (const key of ['Worker', 'Observer', 'Hook', 'Guest', 'Workload', 'Profile']) {
        assert(Object.hasOwn(record, key), 'Missing comparison identity: ' + key);
        if (index === 0) identities[key] = record[key];
        else assert.deepEqual(record[key], identities[key], 'Comparison identity changed: ' + key);
    }
    const cases = record.Cases.filter(row => row.Enabled && !row.Warmup);
    assert.equal(cases.length, 1, 'Exactly one measured case per fixed sample required');
    const measured = cases[0];
    const text = measured.Metrics.map(name => readObservation(name)).join('\n');
    for (const phase of phases) {
        const pattern = new RegExp('^phase=' + phase + ' elapsed-us=\\d+ duration-us=(\\d+) count=(\\d+) error=0\\r?$', 'gm');
        let samples = [...text.matchAll(pattern)].map(match => ({ duration: Number(match[1]), count: Number(match[2]) }));
        const codepage = phase === 'frontend-codepage-total';
        if (codepage) {
            samples = samples.filter(row => row.count > 0);
            assert(samples.every(row => variant === 'candidate' ? row.count === 1 : row.count >= 2000),
                'Unexpected codepage query count for ' + variant);
        }
        assert(samples.length, 'Missing successful phase: ' + phase);
        const sorted = samples.map(row => row.duration).sort((a, b) => a - b);
        rows.push({ Sample: index, Variant: variant, Phase: phase, Samples: sorted.length,
            MedianUs: sorted[Math.floor((sorted.length - 1) / 2)], P95Us: sorted[Math.ceil(sorted.length * 0.95) - 1],
            MaximumUs: sorted.at(-1), TotalCount: samples.reduce((sum, row) => sum + row.count, 0),
            CountUnit: codepage ? 'queries' : 'frame-bytes', CaseElapsedMs: measured.ElapsedMs });
    }
}
writeJson(path.join(root, 'comparison.json'), { FixedOrder: order, Identities: identities, Samples: rows,
    Limits: 'Test-only wrappers and 200 injected EDIT events. No physical or RDP latency result.' });
console.table(rows);
