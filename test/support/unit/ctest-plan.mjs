import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../fixture-process.mjs';

export function ctestPlan({ tests }, includesOwner) {
    const seen = new Set(), commands = new Map(), owners = new Map(), registrations = new Map();
    const selected = [];
    for (const test of tests) {
        const { name, source } = test;
        assert(typeof name === 'string' && name && !/[\r\n]/.test(name) && !seen.has(name),
            'Invalid or duplicate CTest registration: ' + name);
        seen.add(name);
        if (!owners.has(source)) {
            const [root, owner] = path.relative(repo, source).split(path.sep);
            assert(root === 'test' && owner && fs.existsSync(path.join(repo, 'src', owner)),
                'CTest case without a production component: ' + name);
            owners.set(source, includesOwner(owner) ? owner : null);
        }
        const owner = owners.get(source);
        if (!owner) continue;
        assert(name.startsWith(owner + '.'), 'CTest name does not match owner ' + owner + ': ' + name);
        assert(test.command?.length, 'Missing CTest command: ' + name);
        const labels = test.properties?.find(p => p.name === 'LABELS')?.value ?? [];
        assert(labels.includes('unit') && labels.includes(owner) && !labels.includes('integration'),
            'CTest labels do not match unit owner: ' + name);
        const context = test.properties.filter(p =>
            ['WORKING_DIRECTORY', 'ENVIRONMENT', 'ENVIRONMENT_MODIFICATION'].includes(p.name));
        for (const p of context) if (p.name.startsWith('ENVIRONMENT'))
            assert(!p.value.some(entry => /^(TMP|TEMP|TMPDIR)=/i.test(entry)), 'CTest overrides owned temp: ' + name);
        const key = JSON.stringify([test.command, context]);
        assert(!commands.has(key), 'Duplicate CTest command: ' + commands.get(key) + ' and ' + name);
        commands.set(key, name);
        registrations.set(name, owner);
        selected.push(test);
    }
    assert(selected.length, 'No CTest registrations selected');
    const parallel = new Map(), serial = new Map();
    for (const test of selected) {
        for (const p of test.properties)
            assert(['TIMEOUT', 'COST', 'PROCESSORS', 'RUN_SERIAL', 'WORKING_DIRECTORY', 'LABELS',
                'SHARED_TEST_TARGET', 'ENVIRONMENT'].includes(p.name), 'Unsupported CTest property: ' + p.name);
        const alone = test.properties?.some(({name, value}) => name === 'RUN_SERIAL' && value);
        (alone ? serial : parallel).set(test.name, registrations.get(test.name));
    }
    return { tests: selected, registrations, parallel, serial };
}

// Runtime consumes only the registered commands. Rebase mock paths into
// this invocation, never into the input builder's retired workspace.
export function publishedCTestPlan(proof, architecture, cache, tree, includesOwner) {
    const entries = proof.plans.filter(entry => entry.architecture === architecture);
    assert(entries.length === 1 && entries[0].cache === cache, 'Unexpected CTest product: ' + architecture);
    const {tests, tree:original} = entries[0];
    const prefix = original.replaceAll('\\','/') + '/';
    const target = tree.replaceAll('\\','/') + '/';
    const plan = ctestPlan({tests:tests.map(test => ({...test,
        command:test.command.map(arg => arg.startsWith(original + path.sep)
            ? tree + arg.slice(original.length) : arg.replaceAll(prefix, () => target))}))}, includesOwner);
    return {architecture, cache, tree, ...plan};
}

// Audited source checks only. Do not normalize any product or compiler path.
const sourceChecks = new Set([
    'lib.test-boundaries', 'lib.types-layout', 'lib.test-manifest', 'lib.manifest', 'lib.linux-build-contract',
    'kvm.test-boundaries', 'kvm.test-manifest', 'kvm.corpus', 'kvm.manifest'
]);

function sourceKey({tree, registrations}, {name, command, properties}) {
    const prefix = tree.replaceAll('\\', '/') + '/';
    const scratch = value => value.startsWith(prefix) ? '@scratch/' + value.slice(prefix.length) : value;
    return JSON.stringify([registrations.get(name), command.map(arg =>
        arg.replace(/^(-DTEST_WORK_DIR=)(.*)$/, (_, key, dir) => key + scratch(dir))),
        properties.map(p => p.name === 'WORKING_DIRECTORY' ? {...p, value: scratch(p.value)} : p)]);
}

export function shareSourceChecks(first, second) {
    const originals = new Map(first.tests.map(test => [test.name, test]));
    const shared = [];
    for (const test of second.tests) {
        const {name, command} = test;
        if (!sourceChecks.has(name) || !first.parallel.has(name) || !second.parallel.has(name) ||
            command.at(-2) !== '-P' || !/(^|[\\/])cmake\.exe$/i.test(command[0])) continue;
        const key = sourceKey(first, originals.get(name));
        if (!key || key !== sourceKey(second, test)) continue;
        second.parallel.delete(name);
        second.registrations.delete(name);
        shared.push(name);
    }
    return shared;
}

// Receipt identities must match the selected architecture exactly, in any completion order.
export function reconcileCTest(receipts, architecture, registrations) {
    const pending = new Map(registrations);
    for (const row of receipts) {
        assert(row.architecture === architecture && pending.has(row.name) &&
            pending.get(row.name) === row.component && typeof row.passed === 'boolean' &&
            Number.isSafeInteger(row.elapsedMs) && row.elapsedMs >= 0, 'Unexpected CTest receipt: ' + row.name);
        pending.delete(row.name);
    }
    assert(!pending.size, 'Incomplete CTest receipts');
    return receipts;
}
