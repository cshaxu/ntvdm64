import { beginPublication, publishUnits, publishedProof, toolIdentity, moduleClosure, moduleInputs, treeDigest, fingerprint, inputProofKey, invalidateProof, loadProof, saveProof } from './proof.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';
import path from 'node:path';
import { current } from './output-path.mjs';
import { prepareCTestDirectories, shareSourceChecks } from './unit/ctest-plan.mjs';
import { moduleBatchArgs, moduleBatchReceipts, moduleWatchdog } from './unit/module-batch.mjs';
import { readCTest, verifyCTestCommand } from './unit/ctest-registration.mjs';

// Exercise the real plan, membership digest and proof paths against the
// same in-memory tree. The toolchain remains a read-only build input.
function fixtureTree(t) {
    const root = path.join(current, 'virtual-registration');
    const proofs = path.resolve('build/.ninja/unit-proofs');
    const nodes = new Map([[root, null], [proofs, null]]);
    const virtual = file => [root, proofs].some(base => file === base || file.startsWith(base + path.sep));
    function intercept(object, name, handler, mutates = false) {
        const native = object[name];
        t.mock.method(object, name, (arg, ...args) => {
            const file = path.resolve(arg);
            if (virtual(file)) return handler(file, ...args);
            assert(!mutates, 'unexpected write: ' + file);
            return native(arg, ...args);
        });
    }
    const stat = (file, options) => {
        if (!nodes.has(file)) {
            if (options?.throwIfNoEntry === false) return;
            throw Object.assign(new Error(file), {code:'ENOENT'});
        }
        const dir = nodes.get(file) === null;
        return {name:path.basename(file), nlink:1, isDirectory:() => dir,
            isFile:() => !dir, isSymbolicLink:() => false, mtime:new Date(0)};
    };
    function mkdir(file) {
        if (nodes.has(file)) return;
        mkdir(path.dirname(file));
        nodes.set(file, null);
    }
    intercept(fs, 'mkdirSync', mkdir, true);
    intercept(fs, 'writeFileSync', (file, bytes) => {
        assert.equal(nodes.get(path.dirname(file)), null);
        nodes.set(file, Buffer.from(bytes));
    }, true);
    intercept(fs, 'unlinkSync', file => assert(nodes.delete(file)), true);
    intercept(fs, 'existsSync', file => nodes.has(file));
    intercept(fs, 'statSync', stat);
    intercept(fs, 'lstatSync', stat);
    intercept(fs.realpathSync, 'native', file => { stat(file); return file; });
    intercept(fs, 'readFileSync', (file, encoding) => {
        stat(file);
        return encoding ? nodes.get(file).toString(encoding) : nodes.get(file);
    });
    intercept(fs, 'readdirSync', (file, options) => [...nodes.keys()]
        .filter(child => path.dirname(child) === file)
        .map(child => options?.withFileTypes ? stat(child) : path.basename(child)));
    return root;
}

test('only completed builds supply unit checks without reopening their inputs', t => {
    const root = fixtureTree(t);
    const domain = 'qualification';
    const ticket = beginPublication();
    const file = path.join(root, 'build-only');
    fs.writeFileSync(file, 'abc');
    const key = inputProofKey(domain, [], [file]);
    saveProof(key, {passed:true});
    ticket.keys[domain] = key;
    assert.throws(() => publishedProof(domain), /incompatible unit publication/);
    publishUnits(ticket);
    fs.unlinkSync(file);
    assert.deepEqual(publishedProof(domain), {passed:true});
    assert.throws(() => publishedProof('unknown'), /Missing or damaged/);
    invalidateProof(domain);
    assert.throws(() => publishedProof(domain), /Missing or damaged/);
    beginPublication();
    assert.throws(() => publishedProof(domain), /incompatible unit publication/);
});

test('CTest registration materializes only selected build contracts', t => {
    const root = fixtureTree(t);
    const cache = path.join(root, 'cache'), work = path.join(root, 'run');
    const dir = path.join(cache, 'test').replaceAll(path.sep, '/');
    const staged = path.join(work, 'test').replaceAll(path.sep, '/');
    const listing = 'CTestTestfile.cmake';
    fs.mkdirSync(dir, {recursive: true});
    fs.mkdirSync(path.join(cache, 'empty'));
    fs.writeFileSync(path.join(cache, 'empty', listing), '# No tests registered\n');
    fs.writeFileSync(path.join(cache, listing), 'subdirs("empty")\nsubdirs("test")');
    const fields = name => '\nset_tests_properties("' + name +
        '" PROPERTIES  TIMEOUT "30" LABELS "unit;compat" _BACKTRACE_TRIPLES "test/compat/CMakeLists.txt;1;add_test;")';
    const entry = 'add_test("test" "' + dir + '/test.exe" "-DTEST_WORK_DIR=' + dir + '" [[C:\\WORK]])' +
        fields('test').replace('LABELS', 'WORKING_DIRECTORY "' + dir + '/ignored" LABELS');
    const owned = 'add_test("file" "app" "<TEST_WORK_DIR:sample>" "<TEST_HOST_FILE>")' + fields('file');
    const pure = 'add_test("lib.storage/storage_position" "app")' + fields('lib.storage/storage_position')
        .replace('LABELS', 'SHARED_TEST_TARGET "position" WORKING_DIRECTORY "' + dir + '/position" LABELS');
    const registration = [entry, owned, pure].join('\n');
    fs.writeFileSync(path.join(dir, listing), registration);
    // A restored timestamp cannot conceal a content change. Adding a
    // new member also invalidates the previous success.
    const key = (flag = 'A') => inputProofKey('registration-selftest', [flag], [cache]);
    const original = key();
    assert.match(original, /^[a-f0-9]{64}$/);
    saveProof(original, {passed: true});
    assert.deepEqual(loadProof(key()), {passed: true});
    const slot = process.env.NTVDM_DELIVERY_TEST_ROOT;
    try {
        process.env.NTVDM_DELIVERY_TEST_ROOT = work;
        assert.deepEqual(loadProof(key()), {passed: true});
    } finally {
        if (slot === undefined) delete process.env.NTVDM_DELIVERY_TEST_ROOT;
        else process.env.NTVDM_DELIVERY_TEST_ROOT = slot;
    }
    assert.equal(loadProof(key('B')), undefined);
    const extra = path.join(cache, 'added.txt');
    const search = () => fingerprint([], [cache]);
    const initial = search();
    fs.writeFileSync(extra, 'A');
    const expanded = search(), consumed = fingerprint([extra], [cache]);
    assert.notEqual(expanded, initial);
    const added = key();
    assert.notEqual(added, original);
    const {mtime} = fs.statSync(extra);
    fs.writeFileSync(extra, 'B');
    assert.deepEqual(fs.statSync(extra).mtime, mtime);
    assert.notEqual(key(), added);
    assert.equal(search(), expanded);
    assert.notEqual(fingerprint([extra], [cache]), consumed);
    fs.unlinkSync(extra);
    assert.throws(() => inputProofKey('registration-selftest', ['A'], [extra]), {code:'ENOENT'});
    assert.deepEqual(loadProof(key()), {passed: true});
    invalidateProof('registration-selftest');
    invalidateProof('registration-selftest');
    assert.equal(loadProof(key()), undefined);
    const {tests} = readCTest(cache, work);
    prepareCTestDirectories(work, tests[2]);
    assert(!fs.existsSync(work));
    assert.deepEqual(tests[0].command, [dir + '/test.exe', '-DTEST_WORK_DIR=' + staged, 'C:\\WORK']);
    const folder = path.join(staged, 'sample'), file = path.join(dir, listing);
    assert.deepEqual(tests[1].command, ['app', folder, file]);
    prepareCTestDirectories(work, tests[1]);
    assert.deepEqual(fs.readdirSync(folder), []);
    assert(fs.statSync(file).isFile());
    assert(!fs.existsSync(path.join(work, 'empty')));
    assert(!fs.existsSync(path.join(staged, listing)));
    assert(!fs.existsSync(path.join(staged, 'ignored')));
    assert.throws(() => prepareCTestDirectories(cache, tests[1]), /Unexpected CTest workspace/);
    assert.equal(fs.readFileSync(path.join(dir, listing), 'utf8'), registration);
    const batch = ['first','second'].map(name => ({name, module:'ctest-probe.dll', command:['probe.exe',name]}));
    assert.deepEqual(moduleBatchArgs(batch), ['ctest-probe.dll','1','probe.exe','first','ctest-probe.dll','1','probe.exe','second']);
    assert.throws(() => moduleBatchArgs([{...batch[0], module:'../ctest-probe.dll'}]), /first/);
    const first = 'CTEST_RESULT 0 0 2\r\n';
    const watch = moduleWatchdog([batch[0], {...batch[1], timeout:60000}], 10000);
    assert(!watch.progress('CTEST_RESULT 1 0 4\nCTEST_RESULT 0 1 3\nCTEST_RES'));
    assert.equal(watch.progress('ULT 0 0 2\r\n'), 60000);
    assert(!watch.progress(first));
    assert.equal(watch.completed, 1);
    assert(!watch.progress('ok\nCTEST_RESULT 1 0 4\n'));
    assert.equal(watch.completed, 2);
    assert.deepEqual(moduleBatchReceipts(first + 'ok\nCTEST_RESULT 1 0 4\n', batch), [2,4]);
    for (const next of ['', first, 'CTEST_RESULT 1 -1 3', 'CTEST_RESULT 2 0 1'])
        assert.throws(() => moduleBatchReceipts(first + next, batch), /second/);
    assert.throws(() => verifyCTestCommand([process.execPath], cache, 'cmake.exe'), /Unexpected CTest path/);
    for (const [input, reason] of [
        ['subdirs("../escape")', /Invalid CTest subdirectory/],
        ['include("other")', /Unsupported CTest statement/],
        [owned.replace('<TEST_WORK_DIR:sample>', '<TEST_HOST_FILE>'), /Unexpected host witness/],
        [entry.replace('TIMEOUT "30"', 'TIMEOUT "0"'), /Invalid CTest TIMEOUT/],
        [entry.replace('DIR=' + dir, 'DIR=' + staged), /Unexpected CTest path/],
        [entry.split('\n')[0], /Incomplete CTest registration/]
    ]) {
        fs.writeFileSync(path.join(cache, listing), input);
        assert.throws(() => readCTest(cache, work), reason);
    }
});

test('source checks share only identical DAG fixtures', t => {
    const sourcePlan = (tree, name = 'lib.types-layout') => ({
        tree, registrations: new Map([[name, 'lib']]), parallel: new Map([[name, 'lib']]),
        tests: [{name, command: ['cmake.exe', '-DTEST_WORK_DIR=' + tree + '/work', '-P', 'layout.cmake'],
            properties: [{name: 'WORKING_DIRECTORY', value: tree + '/tests'}]}]
    });
    const root = fixtureTree(t);
    const name = 'lib.component-dag-unknown-include';
    function fixture(arch) {
        const plan = sourcePlan(arch, name);
        plan.cache = path.join(root, arch);
        const dir = path.join(plan.cache, 'lib-tests', 'fixtures', 'unknown');
        const probe = path.join(dir, 'base', 'probe.c');
        fs.mkdirSync(path.dirname(probe), {recursive: true});
        fs.writeFileSync(probe, 'probe');
        plan.tests[0].command.splice(1, 1, '-DLIBRARY_ROOT:PATH=' + dir.replaceAll('\\', '/'), 'verifier', 'expected');
        return {plan, probe};
    }
    const a = fixture('x86'), b = fixture('x64');
    fs.writeFileSync(b.probe, 'other');
    assert.deepEqual(shareSourceChecks(a.plan, b.plan), []);
    fs.writeFileSync(b.probe, 'probe');
    fs.writeFileSync(b.probe + '.h', '');
    assert.deepEqual(shareSourceChecks(a.plan, b.plan), []);
    fs.unlinkSync(b.probe + '.h');
    assert.deepEqual(shareSourceChecks(a.plan, b.plan), [name]);
});

test('setup closes over guest imports and rechecks only the admitted runtime', t => {
    const root = fixtureTree(t);
    const file = name => path.join(root, name);
    const guest = file('guest.mjs'), receipt = file('console-receipt.mjs');
    fs.writeFileSync(guest, "import {runConsole} from './console-receipt.mjs';");
    fs.writeFileSync(receipt, "export {runConsole} from './runner.mjs';");
    fs.writeFileSync(file('runner.mjs'), 'export const runConsole = 1;');
    const key = () => {
        const view = new Map();
        return fingerprint(moduleClosure([guest], undefined, view), [], view);
    };
    const before = key();
    assert.equal(before, fingerprint(moduleInputs(guest)));
    const reads = fs.readFileSync.mock;
    const priorReads = reads.callCount();
    assert.equal(key(), before);
    assert.equal(reads.callCount() - priorReads, 3);
    assert.equal(toolIdentity(guest)[0], guest);
    assert.throws(() => toolIdentity(root), /Invalid tool path/);
    assert.equal(reads.callCount() - priorReads, 3);
    fs.writeFileSync(file('modes.mjs'), 'unused at install');
    assert.equal(key(), before);
    fs.writeFileSync(file('runner.mjs'), 'export const runConsole = 2;');
    assert.notEqual(key(), before);
    const transfer=file('relocate.mjs'), policy=file('TempPolicy.mjs');
    fs.writeFileSync(transfer, "import './output-path.mjs';");
    fs.writeFileSync(file('output-path.mjs'), "export * from './TempPolicy.mjs';");
    fs.writeFileSync(policy, 'export const limit = 1;');
    const migration=()=>fingerprint(moduleClosure([transfer],[]));
    const prior=migration(), setup=key();
    fs.writeFileSync(policy, 'export const limit = 2;');
    assert.notEqual(migration(),prior);
    assert.equal(key(),setup);
    fs.writeFileSync(transfer, "await import('./modes.mjs');");
    assert.deepEqual(moduleClosure([transfer],[file('modes.mjs')]),[transfer]);
    assert.deepEqual(moduleClosure([transfer],[]),[transfer,file('modes.mjs')]);
    fs.writeFileSync(transfer, "await import(variable);");
    assert.throws(migration,/Unresolved dependency/);
    fs.unlinkSync(receipt);
    assert.throws(key, {code:'ENOENT'});

    const product = file('system32');
    fs.mkdirSync(product);
    const exe = path.join(product,'run16.exe');
    fs.writeFileSync(exe,'product');
    const names = fs.readdirSync(product);
    const admitted = treeDigest(product, names);
    const snapshot = new Map();
    fingerprint([exe], [], snapshot);
    const beforeProduct = reads.callCount();
    assert.equal(treeDigest(product, names, snapshot), admitted);
    const canonical = exe.replace('run16.exe', 'RUN16.EXE');
    fs.realpathSync.native.mock.mockImplementationOnce(file => {
        assert.equal(file, exe);
        return canonical;
    });
    assert.equal(treeDigest(product, names, new Map([[canonical, snapshot.get(exe)]])), admitted);
    assert.equal(reads.callCount(), beforeProduct);
    for (const leaf of ['NTVDM.REG','PROGMAN.INI','OLEHOST.DLL']) {
        const peer = path.join(product,leaf);
        fs.writeFileSync(peer,'private');
        assert.equal(treeDigest(product,names), admitted);
        assert.notEqual(treeDigest(product), admitted);
        fs.unlinkSync(peer);
        assert.equal(treeDigest(product,names), admitted);
    }
    fs.writeFileSync(exe,'changed');
    assert.notEqual(treeDigest(product,names), admitted);
    fs.unlinkSync(exe);
    assert.throws(() => treeDigest(product,names), {code:'ENOENT'});
    assert.throws(() => treeDigest(product,names,snapshot), {code:'ENOENT'});
});
