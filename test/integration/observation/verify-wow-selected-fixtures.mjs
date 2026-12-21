import assert from 'node:assert/strict';
import { randomUUID } from 'node:crypto';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const groups = {
    alias: ['standard-class', 'class-query'],
    subclass: ['window-procedure', 'class-procedure'],
    create: ['native-creation', 'creation-unwind'],
    bitmap: ['bitmap'],
    lock: ['retirement-lock', 'callback-graph'],
    input: ['input-lifetime'],
    class: ['class-client', 'class-lifetime'],
    cleanup: ['process-retirement', 'window-reclaim']
};
const overrides = {
    'creation-unwind': ['--case', 'native-creation', '--creation-unwind', '1'],
    'retirement-lock': ['--retirement-lock-probe', '1'],
    'callback-graph': ['--case', 'window-borrow', '--callback-graph-overlap', '1']
};
const contracts = {
    bitmap: ['--suite', 'wow-bitmap'],
    'input-lifetime': ['--suite', 'native-input-contracts', '--only', 'membership-original,membership,rollback']
};

export async function runSelectedFixtures(group = 'All', buildRoot = path.join(repo, 'build/wow-fixtures-' + randomUUID())) {
    const requested = group.toLowerCase();
    assert(requested === 'all' || Object.hasOwn(groups, requested), 'Invalid WOW fixture group: ' + group);
    const cases = requested === 'all' ? Object.values(groups).flat() : groups[requested];
    const root = freshEvidence('BuildRoot', ['--build-root', buildRoot]);
    const outcomes = [];
    for (const name of cases) {
        const output = path.join(root, name);
        const native = Object.hasOwn(contracts, name);
        const entry = native ? 'test/support/unit/verify-native-contracts.mjs'
            : 'test/integration/observation/verify-wow-task-lifecycle.mjs';
        const args = native ? [...contracts[name], '--output-root', output]
            : [...(overrides[name] ?? ['--case', name]), '--build-root', output];
        try {
            const result = await runOwned(process.execPath, [path.join(repo, entry), ...args], {
                stdout: output + '.stdout.txt', stderr: output + '.stderr.txt', timeout: 420000
            });
            assert.equal(result.exit, 0, 'Nonzero fixture exit: ' + name);
            outcomes.push({ name, exit: result.exit });
            console.log('PASS ' + name);
        } catch (error) {
            outcomes.push({ name, error: error.message });
            console.error('FAIL ' + name + ': ' + error.message);
        } finally {
            writeJson(path.join(root, 'results.json'), outcomes);
        }
    }
    const failed = outcomes.filter(row => row.exit !== 0);
    assert.equal(failed.length, 0, 'Failed: ' + failed.map(row => row.name).join(', ') + '. Logs: ' + root);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const { Group, BuildRoot, RepositoryRoot } = fixtureOptions([], ['Group', 'BuildRoot', 'RepositoryRoot']);
    assert(!RepositoryRoot || path.resolve(RepositoryRoot) === repo, 'Fixture sources and outputs must belong to this repository');
    await runSelectedFixtures(Group, BuildRoot);
}
