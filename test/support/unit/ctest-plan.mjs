import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from '../output-path.mjs';
import { repo } from '../fixture-process.mjs';

export function prepareCTestDirectories(tree, {properties, folders = []}) {
    const cwd = properties.find(p => p.name === 'WORKING_DIRECTORY')?.value;
    if (!cwd) return;
    const directories = new Set([cwd, ...folders].map(dir => path.resolve(dir)));
    for (const directory of directories) {
        assert(directory === tree || directory.startsWith(tree + path.sep), 'Unexpected CTest workspace: ' + directory);
        fs.mkdirSync(directory, {recursive: true});
    }
}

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
        if (/^compat\.guest-fs\.(?:search_|contract_|path_concurrency)/.test(name)) {
            assert(/^compat-guest-fs-(?:search-[a-z0-9_-]+|path-(?:contracts|concurrency))\.exe$/i.test(
                path.basename(test.command[0])), 'Unexpected guest filesystem test executable');
            checkedPath(test.command[0], { buildOnly: true, cache: true });
            checkedPath(test.command[1]);
        }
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
    assert(original && Array.isArray(proof.names) && new Set(proof.names).size === proof.names.length);
    const prefix = original.replaceAll('\\','/') + '/';
    const target = tree.replaceAll('\\','/') + '/';
    const plan = ctestPlan({tests:tests.map(test => ({...test,
        command:test.command.map(arg => arg.startsWith(original + path.sep)
            ? tree + arg.slice(original.length) : arg.replaceAll(prefix, () => target))}))}, includesOwner);
    const reused = [];
    for (const name of proof.names) {
        if (!includesOwner(name.split('.')[0])) continue;
        assert(proof.proofKey && (sourceChecks.has(name) || dagInputs.has(name)) &&
            plan.parallel.has(name), 'Invalid proof for CTest case: ' + name);
        plan.parallel.delete(name);
        if (architecture === 'x86') reused.push(sourceReceipt(name, architecture, plan.registrations.get(name), proof.proofKey));
        plan.registrations.delete(name);
    }
    return {architecture, cache, tree, reused, ...plan};
}

// Audited source checks only. Do not normalize any product or compiler path.
const sourceChecks = new Set([
    'lib.test-boundaries', 'lib.test-boundaries-selftest', 'lib.test-registration',
    'lib.types-layout', 'lib.test-manifest', 'lib.manifest', 'lib.linux-build-contract',
    'lib.component-dag', 'lib.types-layout-selftest', 'lib.test-types-boundary',
    'lib.test-types-boundary-selftest', 'kvm.test-boundaries', 'kvm.test-types-boundary',
    'kvm.test-manifest', 'kvm.corpus', 'kvm.manifest', 'kvm.corpus-selftest',
    'kvm.naming', 'kvm.naming-forbidden', 'kvm.test-boundaries-selftest'
]);

// Each generated DAG rejection has one .c input and no architecture-specific binaries.
const dagInputs = new Map([
    ['lib.component-dag-forbidden-include', 'dag/console-broker/forbidden_include.c'],
    ['lib.component-dag-relative-include', 'relative/console-broker/forbidden_relative_include.c'],
    ['lib.component-dag-unknown-include', 'unknown/base/probe.c']
]);

function sourceKey({tree, cache, registrations}, {name, command, properties}) {
    if (dagInputs.has(name)) {
        const [folder, owner, leaf] = dagInputs.get(name).split('/');
        let dir = path.join(cache, 'lib-tests', 'fixtures', folder);
        if (command.length !== 6 || command[1] !== '-DLIBRARY_ROOT:PATH=' + dir.replaceAll('\\', '/')) return;
        try {
            if (fs.realpathSync.native(dir).toLowerCase() !== dir.toLowerCase()) return;
            for (const entry of [owner, leaf]) {
                const members = fs.readdirSync(dir, {withFileTypes: true});
                if (members.length !== 1 || members[0].name !== entry ||
                    !(entry === owner ? members[0].isDirectory() : members[0].isFile())) return;
                dir = path.join(dir, entry);
            }
            command = [...command];
            command[1] = fs.readFileSync(dir, 'base64');
        } catch {
            return; // Unreadable fixtures must go through both original CTest commands.
        }
    }
    const prefix = tree.replaceAll('\\', '/') + '/';
    const scratch = value => value.startsWith(prefix) ? '@scratch/' + value.slice(prefix.length) : value;
    return JSON.stringify([registrations.get(name), command.map(arg =>
        arg.replace(/^(-D(?:TEST_WORK_DIR|KVM_NAMING_ROOT)=)(.*)$/, (_, key, dir) => key + scratch(dir))),
        properties.map(p => p.name === 'WORKING_DIRECTORY' ? {...p, value: scratch(p.value)} : p)]);
}

export function shareSourceChecks(first, second) {
    const originals = new Map(first.tests.map(test => [test.name, test]));
    const shared = [];
    for (const test of second.tests) {
        const {name, command} = test;
        if (!(sourceChecks.has(name) || dagInputs.has(name)) || !first.parallel.has(name) || !second.parallel.has(name) ||
            command.at(-2) !== '-P' || !/(^|[\\/])cmake\.exe$/i.test(command[0])) continue;
        const key = sourceKey(first, originals.get(name));
        if (!key || key !== sourceKey(second, test)) continue;
        second.parallel.delete(name);
        second.registrations.delete(name);
        shared.push(name);
    }
    return shared;
}

// Only the audited CMake source checks shared by both architectures are
// eligible. Lifetime scripts also use -P but execute a native program.
export const sourceTrees = ['src/lib', 'test/lib', 'src/kvm', 'test/kvm'];
export function sourceProofInputs(plan, shared, cmake) {
    if (!shared.length) return;
    const insideSource = file => path.isAbsolute(file) && sourceTrees.some(root =>
        path.resolve(file) === path.join(repo, root) || path.resolve(file).startsWith(path.join(repo, root) + path.sep));
    const inputs = [];
    for (const test of plan.tests) {
        const {name, command, properties} = test;
        if (!shared.includes(name)) continue;
        if (!(sourceChecks.has(name) || dagInputs.has(name)) || !plan.parallel.has(name) ||
            path.resolve(command[0]).toLowerCase() !== path.resolve(cmake).toLowerCase() ||
            command.at(-2) !== '-P' || !insideSource(command.at(-1)) ||
            properties.some(p => p.name.startsWith('ENVIRONMENT'))) return;
        for (const arg of command.slice(1, -2)) {
            if (dagInputs.has(name) && arg === command[1]) continue; // sourceKey checks and reads this fixture
            if (/^-D(TEST_LAYER=(lib|kvm)|LIBRARY_EXPECTED_ERROR:STRING=.*)$/.test(arg)) continue;
            if (name === 'lib.types-layout-selftest') {
                if (/^-Dtypes_groups_(linux|win32)=[a-z0-9_]+(;[a-z0-9_]+)*$/.test(arg)) continue;
                const providers = /^-Dproviders_(linux|win32)=(.+)$/.exec(arg);
                if (providers && providers[2].split(';').every(file =>
                    /^base\/(?:(?:linux|win32)\/)?[a-z0-9_]+\.c$/.test(file))) continue;
            }
            const pathArg = /^-D([A-Z_]+)(?::PATH|:FILEPATH)?=(.+)$/.exec(arg);
            if (!pathArg) return;
            const [, field, value] = pathArg;
            if (field === 'KVM_NAMING_ROOT' && path.resolve(value) === repo) continue;
            if (field === 'TEST_WORK_DIR' || field === 'KVM_NAMING_ROOT') {
                if (!path.resolve(value).startsWith(plan.tree + path.sep)) return;
            } else if (!insideSource(value)) return;
        }
        const key = sourceKey(plan, test);
        if (!key) return;
        inputs.push([name, key]);
    }
    if (inputs.length === shared.length) return inputs;
}

function sourceReceipt(name, architecture, component, proofKey) {
    return {architecture, component, name, elapsedMs: 0, passed: true, proofKey, reused: true};
}

export function reuseSourceProof(plan, names, digest, proof) {
    if (!digest || !names.length || proof?.proofKey !== digest || !Array.isArray(proof.names) ||
        proof.names.length !== names.length || !names.every((name, i) => proof.names[i] === name &&
            plan.parallel.has(name) && plan.registrations.has(name))) return [];
    return names.map(name => {
        const component = plan.registrations.get(name);
        plan.parallel.delete(name);
        plan.registrations.delete(name);
        return sourceReceipt(name, plan.architecture, component, digest);
    });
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
