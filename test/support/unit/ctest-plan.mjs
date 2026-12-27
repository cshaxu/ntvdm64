import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from '../output-path.mjs';
import { repo } from '../fixture-process.mjs';

// Run CTest from the owned tree. Keep executables, input paths and
// backtraces in place. Follow only directories registered by CMake.
export function stageCTest(cache, destination) {
    const slash = value => value.replaceAll(path.sep, '/');
    const prefix = slash(cache) + '/';
    const prepared = new Set();
    function stage(folder) {
        const name = path.join(folder, 'CTestTestfile.cmake');
        const file = path.join(cache, name);
        if (folder && !fs.existsSync(file)) return;
        fs.mkdirSync(path.join(destination, folder), {recursive: true});
        const text = fs.readFileSync(file, 'utf8').replace(
            /(WORKING_DIRECTORY\s+"|-D(?:TEST_WORK_DIR|KVM_NAMING_ROOT)=)([^"]+)/g,
            (entry, key, value) => {
                if (!value.startsWith(prefix)) {
                    assert(key === '-DKVM_NAMING_ROOT=' && path.resolve(value) === repo, 'Unexpected CTest workspace: ' + value);
                    return entry;
                }
                const relative = value.slice(prefix.length);
                assert(!relative.split('/').includes('..'), 'Invalid CTest output');
                const dir = path.join(destination, relative);
                if (!prepared.has(dir)) {
                    fs.mkdirSync(dir, {recursive: true});
                    prepared.add(dir);
                }
                return key + slash(dir);
            }).replace(/"<TEST_WORK_DIR:([\w-]+)>"( "<TEST_HOST_FILE>")?/g, (_, id, witness) => {
                const dir = path.join(destination, folder, id);
                fs.mkdirSync(dir);
                const args = [dir];
                if (witness) {
                    const file = path.join(dir, 'host-file.txt');
                    fs.writeFileSync(file, 'Native file outside the mapped drive root\n', {flag: 'wx'});
                    args.push(file);
                }
                return args.map(value => JSON.stringify(value)).join(' ');
            });
        fs.writeFileSync(path.join(destination, name), text, {flag: 'wx'});
        for (const [, child] of text.matchAll(/^subdirs\("([^"]+)"\)/gm)) {
            assert(child.split('/').every(part => /^[\w.-]+$/.test(part) && part !== '..'), 'Invalid CTest subdirectory');
            stage(path.join(folder, child));
        }
    }
    stage('');
}

export function ctestPlan({ tests, backtraceGraph: { files, nodes } }, includesOwner) {
    const seen = new Set(), commands = new Map(), owners = new Map(), registrations = new Map();
    const selected = [];
    for (const test of tests) {
        const { name, backtrace } = test;
        assert(typeof name === 'string' && name && !/[\r\n]/.test(name) && !seen.has(name),
            'Invalid or duplicate CTest registration: ' + name);
        seen.add(name);
        // Both upstream corpora register via test/lib/support/register.cmake.
        // Recover the owning CMakeLists instead of charging KVM cases to Lib.
        let node = nodes[backtrace];
        while (node.parent !== undefined && /[\\/]test[\\/]lib[\\/]support[\\/]register\.cmake$/.test(files[node.file]))
            node = nodes[node.parent];
        const source = files[node.file];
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
    // Separate CTest processes cannot coordinate resource locks or share a
    // fixture graph. Keep a registration set with such links intact.
    const linked = selected.some(test => test.properties?.some(({name}) =>
        /^(DEPENDS|FIXTURES_.*|RESOURCE_LOCK|RESOURCE_GROUPS)$/.test(name)));
    const parallel = new Map(), serial = new Map();
    for (const test of selected) {
        const alone = linked || test.properties?.some(({name, value}) => name === 'RUN_SERIAL' && value);
        (alone ? serial : parallel).set(test.name, registrations.get(test.name));
    }
    return { tests: selected, registrations, parallel, serial };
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

// Match the JUnit dialect written by the pinned CTest. Case order varies with -j.
export function reconcileCTest(xml, architecture, registrations) {
    const suite = /^\s*(?:<\?xml[^>]*>\s*)?<testsuite\s[^>]*\btests="(\d+)"[^>]*>([\s\S]*)<\/testsuite>\s*$/.exec(xml);
    assert(suite && Number(suite[1]) === registrations.size, 'Invalid CTest suite or count');
    const pending = new Map(registrations);
    const cases = [];
    const pattern = /\s*<testcase name="([^"]+)"[^>]* time="(\d+(?:\.\d+)?(?:e[+-]?\d+)?)" status="([^"]+)">([\s\S]*?)<\/testcase>/gy;
    let offset = 0;
    for (const match of suite[2].matchAll(pattern)) {
        const [, name, seconds, status, body] = match;
        const component = pending.get(name);
        assert(component, 'Unexpected or duplicate CTest case: ' + name);
        assert(!/<testcase\b/.test(body), 'Malformed CTest case: ' + name);
        pending.delete(name);
        offset = match.index + match[0].length;
        const elapsedMs = Math.round(Number(seconds) * 1000);
        assert(Number.isSafeInteger(elapsedMs), 'Invalid CTest time: ' + name);
        cases.push({ architecture, component, name, elapsedMs,
            passed: status === 'run' && !/<(?:failure|error|skipped)\b/.test(body) });
    }
    assert(!pending.size && !suite[2].slice(offset).trim(), 'Incomplete or malformed CTest timing receipt');
    if (cases.every(row => row.passed)) {
        const header = xml.slice(xml.indexOf('<testsuite'), xml.indexOf('>', xml.indexOf('<testsuite')));
        assert(!/\b(?:failures|errors|disabled|skipped)="(?!0")/.test(header), 'Contradictory CTest counts');
    }
    return cases;
}
