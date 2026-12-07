import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, buildOwnedPath, fixtureOptions, freshEvidence, hashFile, repo } from './fixture-process.mjs';
import { CoffObject } from './ccpu-link-image.mjs';

const workerCache = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const buildRoot = fs.realpathSync(path.join(repo, 'build'));
const [mode, ...args] = process.argv.slice(2);
const commands = new Map([
    ['bit-fault', bitFault], ['bit-matrix', bitMatrix], ['far-exception', farException],
    ['port-privilege', ports], ['x87-pages', x87], ['x87-span', x87],
    ['slave-bios-eoi', slaveBios], ['niddb-no-retry', niddb], ['dpmi-buffer-state', dpmiBuffers]
]);
assert(commands.has(mode), 'Expected one fixture case from: ' + [...commands.keys()].join(', '));

function freshRoot(options = []) {
    const parsed = fixtureOptions(['BuildRoot'], options, args);
    return { ...parsed, root: freshEvidence('BuildRoot', ['--build-root', parsed.BuildRoot]) };
}

function ownedFixture(input) {
    const fixture = fs.realpathSync(input);
    const relative = path.relative(buildRoot, fixture);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..',
        'Expected a build-owned fixture');
    return fixture;
}

function report(output, data) {
    fs.writeFileSync(output, JSON.stringify(data, null, 2) + '\n', { flag: 'wx' });
}

function inspect(input, owners) {
    const image = ownedFixture(input);
    const mapFile = image + '.map';
    const text = fs.readFileSync(mapFile, 'utf8');
    for (const owner of owners) assert.match(text, owner);
    return { image, fixture_sha256: hashFile(image), map_sha256: hashFile(mapFile) };
}

function run(image, args, { cwd = repo, env = process.env, timeout = 60000, expected = [], expectedStdout = [], log } = {}) {
    const result = spawnSync(image, args.map(String), { cwd, env, timeout, encoding: 'utf8', windowsHide: true });
    if (result.error) throw result.error;
    const { stdout, stderr, status } = result;
    if (log) {
        fs.writeFileSync(log + '.stdout.txt', stdout);
        fs.writeFileSync(log + '.stderr.txt', stderr);
    }
    assert.equal(status, 0, [image, ...args, stdout, stderr].join(' '));
    for (const [text, markers] of [[stdout, expectedStdout], [stderr, expected]])
        for (const marker of markers) assert(text.includes(marker), 'Missing ' + marker + ' for ' + args.join(' '));
    return { exit: status, output: stderr.replace(/\r\n?/g, '\n').trim() };
}

function bitFault() {
    const { root, Fixture = path.join(workerCache, 'ccpu-bit-fault-test.exe') } = freshRoot(['Fixture']);
    const { image, ...hashes } = inspect(Fixture,
        [/c_cpu_simulate.*original-ccpu386:c_main/i, /host_exint_hook.*ccpu_bit_fault_fixture\.obj/i]);
    const vectors = [
        [-1, 0, 1, '00000000'],
        [14, 7, 1, '7ffe0ffc'], [14, 6, 1, '7ffe0ffc'], [14, 7, 1, '7ffe0ffc'], [14, 7, 1, '7ffe0ffc'],
        [-1, 0, 0, '00000000'],
        [14, 7, 1, '7ffe0ffe'], [14, 7, 1, '7ffe1001'], [14, 6, 1, '7ffe1001'], [14, 7, 1, '7ffe1000'],
        [14, 6, 1, '7ffe1000'], [14, 7, 1, '7ffe1002'], [14, 6, 1, '7ffe1002']
    ];
    const cases = vectors.map(([vector, error, carry, cr2], index) => ({
        case: index,
        ...run(image, [index], { timeout: 30000, log: path.join(root, String(index)),
            expected: ['vector=' + vector + ' error=' + error + ' cf=' + carry + ' cr2=' + cr2 + ' result=1'] })
    }));
    report(path.join(root, 'result.json'), { result: 'pass', ...hashes,
        scope: 'controlled selected-CCPU paging cases; guest exception delivery remains separate', cases });
    console.log('PASS selected CCPU bit-operation page-fault cases');
}

function bitMatrix() {
    const { root, WorkerBuild = workerCache } = freshRoot(['WorkerBuild']);
    const tree = fs.realpathSync(WorkerBuild);
    const { image, ...hashes } = inspect(path.join(tree, 'ccpu-bit-matrix-test.exe'),
        [/c_cpu_simulate.*original-ccpu386:c_main/i, /host_exint_hook.*ccpu_bit_matrix_fixture\.obj/i]);
    const oracle = ownedFixture(path.join(tree, 'ccpu-bit-native-oracle.exe'));
    run(oracle, [], { cwd: tree, log: path.join(root, 'native'), expectedStdout: [
        'BITMEM NEGATIVE BTS/BTR PASS', 'BITMEM WORD BOUNDARIES PASS count=9', 'BITMEM DWORD BOUNDARIES PASS count=9',
        'BITMEM WORD FAMILY PASS cases=36', 'BITMEM DWORD FAMILY PASS cases=36'
    ] });
    const numbers = [0, 2, 3, 4, 6, 7, 8, 9, 10, 11, ...Array.from({ length: 108 }, (_, index) => index + 12)];
    const cases = numbers.map(number => ({ case: number, ...run(image, [], {
        cwd: tree, log: path.join(root, 'case-' + number), env: { ...process.env, CCPU_BIT_CASE: String(number) }
    }) }));
    report(path.join(root, 'result.json'), { result: 'pass',
        scope: '118 selected-object cases including BT/BTS/BTR/BTC signed boundaries and 16/32-bit addressing; guest coverage remains separate',
        ...hashes, object_sha256: hashFile(path.join(tree, 'obj/ccpu/c_main.obj')), native_oracle_sha256: hashFile(oracle), cases });
    console.log('PASS selected CCPU bit-index control cases');
}

function farException() {
    const { root, WorkerBuild = workerCache } = freshRoot(['WorkerBuild']);
    const tree = fs.realpathSync(WorkerBuild);
    const owners = { validate_far_dest: 'c_xfer.obj', descriptor_super_type: 'c_bsic.obj', xtrn2phy: 'c_tlb.obj',
        phy_w32: 'ccpusas4.obj', sas_init: 'ccpusas4.obj', sas_term: 'ccpusas4.obj', c_cpu_init: 'c_main.obj' };
    const exactOwners = Object.entries(owners).map(([symbol, file]) =>
        new RegExp('^[ \\t]*[0-9a-f]+:[0-9a-f]+\\s+_' + symbol + '\\s+[^\\r\\n]*original-ccpu386:' +
            file.replace('.', '\\.') + '[ \\t]*\\r?$', 'im'));
    const { image, ...hashes } = inspect(path.join(tree, 'ccpu-far-exception-test.exe'),
        [/validate_far_dest.*(?:original-ccpu386|c_xfer)/i, /host_exint_hook.*ccpu_far_exception_fixture\.obj/i, ...exactOwners]);
    const cases = [
        ['invalid', [], 'vector=13 error=8 cr2=12345000 valid=0'],
        ['valid', ['valid'], 'vector=0 error=0 cr2=12345000 valid=1']
    ].map(([name, args, expected]) => ({
        case: name, ...run(image, args, { cwd: tree, log: path.join(root, name), expected: [expected] })
    }));
    report(path.join(root, 'result.json'), { result: 'pass', scope: 'selected-object fixture; guest and full product remain separate',
        ...hashes, object_sha256: hashFile(path.join(tree, 'obj/ccpu/c_xfer.obj')), original_symbol_owners: owners, cases });
    console.log('PASS selected CCPU far-destination fault-order cases');
}

async function ports() {
    const { root } = freshRoot();
    const log = path.join(root, 'build.log');
    const build = await buildFixture(['x86', 'ccpu-port-privilege'], { stdout: log });
    assert.equal(build.exit, 0, 'Fixture build failed: ' + log);
    const { image } = inspect(path.join(workerCache, 'ccpu-port-privilege.exe'), [
        /_c_cpu_simulate.*original-ccpu386:c_main\.obj/, /_IN8.*original-ccpu386:in\.obj/,
        /_OUT8.*original-ccpu386:out\.obj/, /_io_connect_port.*original-softpc-support:ios\.obj/,
        /_host_exint_hook.*ccpu-port-privilege\.obj/
    ]);
    const cases = [];
    function record(scenario, width, form, repeat, expected) {
        cases.push({ case: scenario, width, form, repeat, ...run(image, [scenario, width, form, repeat], { expected: [expected] }) });
    }
    for (let scenario = 0; scenario < 7; ++scenario) {
        for (const width of [1, 2, 4]) {
            for (const form of [0, 1, 2, 3]) {
                for (const repeat of form === 2 ? [0, 2] : [1]) {
                    const units = width * repeat;
                    const marker = scenario === 0 || scenario === 2 ?
                        'vector=-1 error=0 ip=0000 reads=' + units + ' writes=' + units +
                            ' first=' + (repeat ? '5a' : '00') + ' result=1' :
                        'vector=13 error=0 ip=' + (form === 2 ? '800c' : '8009') + ' reads=0 writes=0 first=00 result=1';
                    record(scenario, width, form, repeat, marker);
                }
            }
        }
    }
    for (let scenario = 7; scenario < 11; ++scenario)
        for (const width of [1, 2, 4]) record(scenario, width, 2, 2, 'result=1 ');
    const inputs = [path.join(repo, 'test/mvdm-host/ccpu_port_privilege_fixture.c'),
        path.join(workerCache, 'obj/tests/ccpu-port-privilege.obj'), image, image + '.map',
        ...['original-ccpu386.lib', 'original-softpc-support.lib'].map(name => path.join(workerCache, name))]
        .map(file => ({ path: file, sha256: hashFile(file).toLowerCase() }));
    report(path.join(root, 'result.json'), { result: 'pass', cases,
        scope: 'selected scalar/string decoder, IOS, controlled byte device/TSS and page faults; not guest dispatch or complete TSS bitmap',
        limitations: ['fixture link uses /force:multiple and duplicate-symbol warnings'], inputs });
    console.log('PASS selected CCPU scalar/string I/O privilege and memory controls');
}

function x87() {
    const { Fixture, Output } = fixtureOptions(['Fixture', 'Output'], [], args);
    const output = buildOwnedPath(Output);
    assert(!fs.existsSync(output), 'Expected fresh output file');
    const pages = mode === 'x87-pages';
    const owners = [/original-ccpu386:zfrsrvd\.obj/i, pages ? /ccpu_x87_page_fixture\.obj/i : /ccpu_x87_span_fixture\.obj/i];
    const { image, fixture_sha256, map_sha256 } = inspect(Fixture, owners);
    const cases = [];
    for (let number = 0; number < (pages ? 128 : 8); ++number) {
        if (pages && ((number & 32 && number & 4) || (number & 64 && number & 36))) continue;
        const expected = pages ? 'case=' + number + ' ' : (number & 4 ? 'vector=13 error=0 ip=8002' : 'vector=-1 error=0');
        const result = run(image, [number], { timeout: 30000, expected: [expected] });
        cases.push({ case: number, exit: result.exit, stderr: result.output });
    }
    report(output, { fixture_sha256: fixture_sha256.toLowerCase(), map_sha256: map_sha256.toLowerCase(), cases });
    console.log(pages ? 'PASS ' + cases.length + ' selected CCPU x87 cross-page cases' : 'PASS selected CCPU x87 segment span cases');
}

async function buildX86(target, log) {
    const result = await buildFixture(['x86', target], { stdout: log });
    assert.equal(result.exit, 0, 'Fixture build failed: ' + log);
}

function runStandalone(exe, cwd = repo) {
    const result = spawnSync(ownedFixture(exe), [], { cwd, encoding: 'utf8', timeout: 15000, windowsHide: true });
    if (result.error) throw result.error;
    return result;
}

function identities(paths) {
    return paths.map(file => ({ path: file, sha256: hashFile(file).toLowerCase() }));
}

async function slaveBios() {
    const { root } = freshRoot();
    await buildX86('pic-bios-contracts', path.join(root, 'dependencies.txt'));
    const exe = path.join(workerCache, 'slave-bios-eoi-test.exe');
    const { image } = inspect(exe, [
        /_D11_int[ \t]+[^\r\n]*original-softpc-bios:slave_bs\.obj/,
        /_ica_intack[ \t]+[^\r\n]*original-softpc-system:ica\.obj/,
        /_ica_outb[ \t]+[^\r\n]*original-softpc-system:ica\.obj/,
        /_SoftPcEoi[ \t]+[^\r\n]*original-softpc-host-fixture-roots:nt_eoi\.obj/
    ]);
    const { stdout, stderr, status } = runStandalone(image);
    fs.writeFileSync(path.join(root, 'result.txt'), stdout + stderr);
    const inputs = ['test/mvdm-host/slave_bios_eoi_test.c', 'src/mvdm-host/softpc.new/base/bios/slave_bs.c',
        'src/mvdm-host/softpc.new/base/system/ica.c'].map(file => path.join(repo, file));
    inputs.push(image, image + '.map', path.join(workerCache, 'original-softpc-bios.lib'),
        path.join(workerCache, 'original-softpc-system.lib'));
    report(path.join(root, 'result.json'),
        { exit: status, identities: Object.fromEntries(inputs.map(file => [file, hashFile(file)])) });
    process.stdout.write(stdout + stderr);
    process.exitCode = status ?? 1;
}

async function niddb() {
    const { root } = freshRoot();
    await buildX86('niddb-no-retry', path.join(root, 'build.log'));
    const fixtures = path.join(repo, 'build/.ninja/fixtures-x86');
    const intercepted = path.join(fixtures, 'niddb-intercept.obj');
    const executable = path.join(fixtures, 'niddb-no-retry.exe');
    const object = new CoffObject(intercepted);
    const names = new Set([...object.symbols.values()].map(row => row.name));
    for (const name of ['_niddb_test_malloc', '_niddb_test_calloc', '_niddb_test_free'])
        assert(names.has(name), 'Missing intercepted allocation symbol ' + name);
    const { stdout, stderr, status } = runStandalone(executable, root);
    fs.writeFileSync(path.join(root, 'stdout.txt'), stdout);
    fs.writeFileSync(path.join(root, 'stderr.txt'), stderr);
    const markers = [0, 1].flatMap(mode => [0, 1, 2, 3, 4].map(ordinal =>
        'NIDDB_NO_RETRY mode=' + mode + ' ordinal=' + ordinal + ' active_after_failure=1 active_after_exit=0 live=0'));
    const passed = status === 0 && markers.every(marker => stdout.includes(marker));
    const receipt = { result: passed ? 'pass' : 'fail', exit: status,
        scope: 'intercepted object and controlled VxD boundaries, not guest execution',
        inputs: identities([path.join(repo, 'test/mvdm-host/niddb_no_retry_fixture.c'),
            path.join(workerCache, 'obj/bios/virtual.obj'), intercepted, executable]) };
    report(path.join(root, 'result.json'), receipt);
    console.log(JSON.stringify(receipt, null, 2));
    assert(passed, 'NIDDB no-retry rollback contract failed');
}

async function dpmiBuffers() {
    const { root } = freshRoot();
    await buildX86('dpmi-buffer-state', path.join(root, 'build.txt'));
    const image = path.join(repo, 'build/.ninja/fixtures-x86/dpmi-buffer-state.exe');
    const { stdout, stderr, status } = runStandalone(image);
    fs.writeFileSync(path.join(root, 'result.txt'), stdout + stderr);
    assert.equal(status, 0, stdout + stderr);
    assert(stdout.includes('controlled original buffer/state checks; exhaustion sentinel retained'));
    report(path.join(root, 'identity.json'), identities([
        path.join(repo, 'src/mvdm-host/dpmi32/buffer.c'), path.join(repo, 'src/mvdm-host/dpmi32/savestat.c'),
        path.join(repo, 'test/mvdm-host/dpmi_buffer_state_fixture.c'), image
    ]));
    process.stdout.write(stdout);
}

await commands.get(mode)();
