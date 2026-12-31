import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildEnvironment, fixtureOptions, hashFile, prepareBuildEnvironments, repo, runOwned, writeJson }
    from '../support/fixture-process.mjs';
import { checkedPath } from '../support/output-path.mjs';
import { buildMachine, machine, machineBuild, runMachine } from './machine/machine.mjs';

import { verifyAddonTools } from './tools-exe/verify-tools.mjs';

const timerContract = path.join(repo, 'build/.ninja/addon-w9xtimer-x86/w9xtimer-contract.exe');

function unitInput(file) {
    assert(fs.statSync(file, {throwIfNoEntry: false})?.isFile(), 'Missing addon unit input: ' + file);
    return file;
}


async function observe(dir, run) {
    const capture = {};
    try {
        return await run(capture);
    } catch (error) {
        writeJson(path.join(checkedPath(dir, {mkdir: true}), 'failure.json'), capture);
        throw error;
    }
}

async function checkExit(file, args, timeout, label, env, signal) {
    const capture = {};
    const result = await runOwned(file, args, { capture, timeout, env, signal });
    assert.equal(result.exit, 0, label + '\n' + capture.stdout + capture.stderr);
}

async function buildInputs(output, mode) {
    if (mode === 'tools' || mode === 'win9x') {
        const target = mode === 'tools' ? 'basic-tools' : 'win9x-test-inputs';
        const env = await buildEnvironment('x64');
        return checkExit(path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe'),
            ['-DFIXTURE_BUILD=' + path.join(repo, 'build/.ninja/addon'), '-DFIXTURE_TARGET=' + target,
             '-DADDON_GRAPH=ON', '-P', 'tools/build/BuildFixtureGraph.cmake'], 180000, 'Tool fixture build failed', env);
    }
    const machineArchive = process.env.NTVDM_UNIT_UNICORN_ARCHIVE ??
        path.join(repo, 'assets/toolchains/unicorn/unicorn-2.1.4-cp37-abi3-win_amd64.whl');
    assert(fs.existsSync(machineArchive),
        'Provide the pinned Unicorn test SDK at ' + machineArchive + ' or set NTVDM_UNIT_UNICORN_ARCHIVE');
    await prepareBuildEnvironments(['x64', 'x86']);
    for (const target of ['unit-inputs', 'vdmfat-contract', 'w9xlfn-contract', 'w9xtimer-counter-test']) {
        const product = target === 'unit-inputs';
        const env = await buildEnvironment(product ? 'x64' : 'x86');
        const graph = product ? 'addon' : 'addon-' + target.split('-')[0] + '-x86';
        await checkExit(path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe'),
            ['-DFIXTURE_BUILD=' + path.join(repo, 'build/.ninja', graph), '-DFIXTURE_TARGET=' + target,
                ...(product ? ['-DADDON_GRAPH=ON'] : []), '-P', 'tools/build/BuildFixtureGraph.cmake'],
            180000, 'Addon fixture build failed: ' + target, env);
    }
    const archive = fs.realpathSync(machineArchive);
    return observe(output, capture => buildMachine(archive, output, capture));
}

// Qualify the freshly built DLL against the actual filesystem, separately
// from the memory-backed checks of the same implementation.
async function verifyDriverImages(output) {
    const vdmfat = unitInput(path.join(repo, 'build/.ninja/addon-vdmfat-x86/vdmfat-contract.exe'));
    const vdd = unitInput(path.join(repo, 'build/.ninja/addon/vdmfat/VDMFAT.DLL'));
    for (const version of ['622', '330']) {
        const volume = path.join(output, 'vdmfat-' + version);
        fs.mkdirSync(path.join(volume, 'DIR'), { recursive: true });
        // Synthetic layout markers only, never executed as guest programs.
        const io = Buffer.alloc(40774), kernel = Buffer.alloc(11);
        kernel[0] = 0xe9;
        if (version === '330') {
            io[0] = 0xfa;
            io.write('3.30', 8165);
            kernel.write('BUG ', 6);
        } else {
            io[0] = 0xe9;
            io.set([6, 22], 3);
            kernel.set([6, 22], 9);
        }
        const data = Buffer.alloc(71 * 512 + 13);
        for (let i = 0; i < data.length; ++i) data[i] = i >> 9;
        const files = [['IO.SYS', io], ['MSDOS.SYS', kernel],
            ['COMMAND.COM', Buffer.alloc(11)], ['DIR/DATA.BIN', data]];
        for (const [file, bytes] of files)
            fs.writeFileSync(path.join(volume, file), bytes, { flag: 'wx' });
        const alias = volume + '-alias';
        fs.symlinkSync(volume, alias, 'junction');
        try {
            await checkExit(vdmfat, [vdd, volume, version, alias], 30000, 'VDMFAT layout or writeback failed: ' + volume);
        } finally {
            fs.unlinkSync(alias);
        }
        // Only the explicit host edit and the committed 13-byte tail may survive unload.
        data[0] = 0x48;
        data.fill(0xa5, 71 * 512);
        for (const [file, bytes] of files)
            assert.deepEqual(fs.readFileSync(path.join(volume, file)), bytes, 'Unexpected host contents: ' + file);
    }
    const lfn = unitInput(path.join(repo, 'build/.ninja/addon-w9xlfn-x86/w9xlfn-contract.exe'));
    const lfnRoot = path.join(output, 'w9xlfn-\u6d4b\u8bd5');
    fs.mkdirSync(lfnRoot);
    await checkExit(lfn, ['--unit', lfnRoot], 30000, 'LFNCMP95 request unit failed: ' + lfnRoot);
    const timerDll = unitInput(path.join(repo, 'build/.ninja/addon/w9xtimer-vdd/W9XTIMER.DLL'));
    await checkExit(unitInput(timerContract), ['--abi', timerDll], 30000, 'TMRCMP98 live counter ABI failed');
}

async function verifyVdds(signal, pipe) {
    const cases = [];
    const vdmfat = unitInput(path.join(repo, 'build/.ninja/addon-vdmfat-x86/vdmfat-contract.exe'));
    const vdd = unitInput(path.join(repo, 'build/.ninja/addon/vdmfat/VDMFAT.DLL'));
    const vddStarted = performance.now();
    await checkExit(vdmfat, ['--memory'], 30000, 'VDMFAT memory layout and page order', undefined, signal);
    cases.push({ name: 'vdmfat-mount-and-bpb', component: 'addon', architecture: 'x86', passed: true,
        images: ['VDMFAT.DLL'], elapsedMs: Math.round(performance.now() - vddStarted),
        inputs: pipe ? undefined : [{ id: 'vdmfat-contract', sha256: hashFile(vdmfat) }, { id: 'vdmfat', sha256: hashFile(vdd) }] });

    const lfn = unitInput(path.join(repo, 'build/.ninja/addon-w9xlfn-x86/w9xlfn-contract.exe'));
    const lfnStart = performance.now();
    await checkExit(lfn, ['--memory'], 30000, 'LFN request validation and time', undefined, signal);
    cases.push({ name: 'w9xlfn-vdd-request', component: 'addon', architecture: 'x86', passed: true,
        images: ['W9XLFN.DLL'], elapsedMs: Math.round(performance.now() - lfnStart),
        inputs: pipe ? undefined : [{ id: 'w9xlfn-contract', sha256: hashFile(lfn) }] });

    const timer = unitInput(timerContract);
    const timerStarted = performance.now();
    await checkExit(timer, ['--memory'], 30000, 'TMRCMP98 unit failed', undefined, signal);
    cases.push({ name: 'w9xtimer-vdd-clock', component: 'addon', architecture: 'x86', passed: true,
        images: ['W9XTIMER.DLL'], elapsedMs: Math.round(performance.now() - timerStarted), inputs: pipe ? undefined : [{ id: 'w9xtimer-contract', sha256: hashFile(timer) }] });

    return cases;
}

async function verifyInstructions(output, build, pipe, signal, inputs) {
    const compatBuild = path.join(repo, 'build/.ninja/addon/w9xcore-sys');
    const cases = [];
    for (const [name, image] of [['compat', 'w9xcore.sys'], ['ios', 'w9xcore.386']]) {
        const started = performance.now();
        const out = path.join(output, name + '-instructions');
        const receipt = await observe(out, capture => runMachine({ Case: name, out, build, capture, signal,
            ntio: inputs?.get('WINNT/SYSTEM32/NTIO.SYS'),
            Driver: name === 'compat' && unitInput(path.join(compatBuild, image)),
            Listing: name === 'compat' && unitInput(path.join(compatBuild, 'w9xcore-sys.lst')) }));
        cases.push({ name: name + '-instructions', component: 'addon', architecture: 'x64', passed: true,
            images: [image], elapsedMs: Math.round(performance.now() - started),
            inputs: pipe ? undefined : [{ id: 'machine-fixture', sha256: receipt.fixtureSha256 },
                { id: 'payload', sha256: receipt.payloadSha256 }] });
    }

    const { fixtureSha256 } = build;
    const payloads = [];
    function add(name, mode, image, payload, marker) {
        payloads.push({name, mode, image, payload: unitInput(payload), marker});
    }
    for (const [name, file, marker] of [
        ['mouse-real', 'M101TEST.COM', 'MOUSE101-MOCK-36-PASS'],
        ['mouse-reflector', 'M31TEST.COM', 'M31MOCK:PASS 68 checks'],
        ['mouse-reentry', 'M31REENT.COM', 'M31REENT:PASS 73 checks'],
        ['mouse-previous-owner', 'M31PM.COM', 'M31PM:PASS 71 checks']
    ]) {
        const payload = path.join(repo, 'assets/test/dos', file);
        add(name, 'mouse', 'MOUSE.DRV', payload, 'fixture exit=0 ' + marker);
    }
    for (const [id, target] of [['w9xfat', 'w9xfat-sys'], ['sftcon', 'sftcon']]) {
        const name = id.toUpperCase();
        const payload = path.join(repo, 'build/.ninja/addon', target, name + '.SYS');
        add(id + '-device-request', id, name + '.SYS', payload,
            'PASS ' + name + ' DOS request, duplicate refusal and initialization');
    }
    for (const [id, mode, image, marker] of [
        ['pehook', 'pehook', 'pehook16.exe', 'PASS PEHOOK16 image classification, launch parameters and refusal'],
        ['insignia', 'insignia', 'insignia.386', 'PASS INSIGNIA mouse query and VM registration lifetime'],
        ['mltitask', 'mltitask', 'mltitask.386', 'PASS MLTITASK admission, generation validation, waits and notification status'],
        ['tmrcmp', 'tmrcmp', 'w9xtimer.386', 'PASS TMRCMP98 initialization, rollback, epoch and register preservation'],
        ['lfncmp', 'lfncmp', 'w9xlfn.386', 'PASS LFNCMP95 request ABI, INT 21 routing, volume buffer and write source pages'],
        ['jft', 'jft', 'w9xcore.sys', 'PASS COMPAT95 JFT allocation, DOS migration, rollback, lifecycle tokens and dispatch'],
        ['lfnjft', 'lfnjft', 'w9xlfn.386', 'PASS LFNCMP95 JFT exit token, VM identity, predecessor and client restoration'],
        ['rmm', 'rmm-unit', 'w9xcore.386', 'PASS real adapter instructions: view bounds, caller/VM filtering, chaining, one-shot pairing, original code preservation'],
        ['core', 'core-unit', 'w9xcore.386', 'PASS W9XCORE reservation, hook order, partial initialization and diagnostics'],
        ['pdb', 'pdb-unit', 'w9xcore.386', 'PASS PDBCMP95 PSP chain, cache layouts, rejection and flag preservation'],
        ['krnl', 'krnl-unit', 'KRNLEXEC.SYS', 'PASS KRNLEXEC recognizes the bounded kernel NE contract and rejects six mutations']
    ]) {
        add(id + '-instructions', mode, image, path.join(machineBuild, id + '.bin'), marker);
    }

    add('vdmboot-admission', 'vdmboot', 'VDMBOOT.COM',
        path.join(repo, 'build/.ninja/addon/vdmboot/VDMBOOT.COM'),
        'PASS VDMBOOT dedicated worker and root COMMAND before UMB');
    add('nlsset-instructions', 'nlsset', 'NLSSET.COM',
        path.join(repo, 'build/.ninja/addon/nlsset/NLSSET.COM'),
        'PASS NLSSET two arguments, provider failures and readback');
    const capture = {};
    const args = payloads.flatMap(({mode, payload}) => [mode, payload]);
    const execution = await runOwned(machine, ['--batch', ...args], { capture, timeout: 20000, signal });
    assert.equal(execution.exit, 0, capture.stdout + capture.stderr);
    const rows = capture.stdout.split(/\t(\d+)\r?\n/);
    assert.equal(rows.pop(), '');
    assert.equal(rows.length, payloads.length * 2);
    for (const [i, {name, image, payload, marker}] of payloads.entries()) {
        assert.equal(rows[2 * i].trim(), marker, name);
        cases.push({ name, component: 'addon', architecture: 'x64', passed: true,
            images: [image], elapsedMs: Number(rows[2 * i + 1]),
            inputs: pipe ? undefined : [{ id: 'machine-fixture', sha256: fixtureSha256 },
                { id: 'payload', sha256: hashFile(payload) }] });
    }
    return cases;
}

// All rows execute native code against files or a fresh machine. An unchanged
// image hash identifies the input but cannot replace the runtime witness.
const scenarios = {
    'vdmfat-mount-and-bpb': ['DOS 3.30/6.22 BPBs and staged FAT pages', 'incorrect layout, stale bytes or uncommitted writes'],
    'w9xlfn-vdd-request': ['Unicode directory and VDD requests', 'LFN request ABI or JFT handling mismatch'],
    'w9xtimer-vdd-clock': ['mock worker exports and counter samples', 'incorrect worker binding or clock conversion'],
    winlogo: ['DS/CM records and raw bitmaps', 'bad reconstruction or acceptance of corrupt images'],
    locale: ['LCIDs and malformed codes', 'wrong country or output on rejection'],
    cab: ['spanning, local and 69-volume cabinets', 'wrong member bytes or invalid replacement accepted'],
    grp: ['Program Manager groups', 'group record or edit corruption'],
    lnk: ['shell link records', 'invalid link accepted or fields lost'],
    pif: ['PIF records and code pages', 'incorrect field encoding or structural validation'],
    ini: ['line endings, occurrences, DBCS and comma sections', 'lossy mutation or incorrect lookup'],
    'reg-shared-values': ['shared SHCC strings, DBCS hashing, pagination, transactions and 80 malformed inputs',
        'alias corruption, wrong bucket, pagination loss or unsafe rejection'],
    'reg-creg': ['small CREG hive', 'incorrect cell or value updates'],
    'pif-hash': ['creation, legacy flags, memory limits and digest vectors', 'wrong PIF bytes, checksum or file digest'],
    'pif-root': ['relocated PIF and invalid options', 'partial relocation or mutation after rejection'],
    szdd: ['boundary lengths and existing outputs', 'expand round trip mismatch or overwrite'],
    winpath: ['literal paths and Win3.1 PROGMAN.INI variants', 'incorrect replacement, DBCS discovery or conflict acceptance'],
    'compat-instructions': ['real-mode image, listing offsets and NTIO', 'DOS driver initialization, vector or request failure'],
    'ios-instructions': ['IOS instruction image', 'invalid IOS initialization or service dispatch'],
    'mouse-real': ['M101TEST.COM', 'real-mode mouse dispatch failure'],
    'mouse-reflector': ['M31TEST.COM', 'mouse reflection mismatch'],
    'mouse-reentry': ['M31REENT.COM', 'nested mouse callback corruption'],
    'mouse-previous-owner': ['M31PM.COM', 'previous mouse owner not restored'],
    'w9xfat-device-request': ['W9XFAT.SYS requests', 'invalid initialization or duplicate device acceptance'],
    'sftcon-device-request': ['SFTCON.SYS requests', 'invalid initialization or duplicate device acceptance'],
    'pehook-instructions': ['PEHOOK16 classification and launch vectors', 'wrong target, parameters or refusal'],
    'insignia-instructions': ['mouse query and VM registration', 'incorrect response or registration lifetime'],
    'mltitask-instructions': ['generation, admission and notification vectors', 'stale VM admitted or wait status lost'],
    'tmrcmp-instructions': ['timer setup and rollback', 'epoch or register corruption'],
    'lfncmp-instructions': ['INT 21h and volume/source buffers', 'wrong routing or buffer ownership'],
    'jft-instructions': ['DOS migration and PSP handles', 'allocation or lifecycle rollback failure'],
    'lfnjft-instructions': ['exit token and predecessor chain', 'wrong VM identity or client restoration'],
    'rmm-instructions': ['adapter views, caller and VM pairs', 'invalid pairing, chaining or bounds'],
    'core-instructions': ['reservation, hook ordering and partial initialization', 'bad diagnostics or rollback'],
    'pdb-instructions': ['PSP chain and cache layouts', 'invalid acceptance or flag corruption'],
    'krnl-instructions': ['kernel NE image and six mutations', 'invalid NE contract accepted'],
    'vdmboot-admission': ['worker and COMMAND before UMB', 'incorrect boot admission'],
    'nlsset-instructions': ['argument pairs and provider failures', 'wrong argument handling or readback']
};

export async function verifyAddon(root, {pipe = true, inputs} = {}) {
    const start = performance.now();
    const signal = AbortSignal.timeout(600000);
    const output = checkedPath(root, {buildOnly:true});
    assert(!fs.existsSync(output), 'Addon workspace must be fresh: ' + output);
    const fixture = unitInput(machine);
    const fixtureSha256 = pipe ? undefined : hashFile(fixture);
    const preparationMs = Math.round(performance.now() - start);
    const cases = [...await verifyVdds(signal, pipe), ...await verifyAddonTools(path.join(output, 'vectors'), signal, pipe),
        ...await verifyInstructions(output, {fixtureSha256}, pipe, signal, inputs)];
    signal.throwIfAborted();
    for (const row of cases) [row.input, row.fault] = scenarios[row.name];
    const elapsedMs = Math.round(performance.now() - start);
    return { cases, preparationMs, buildMs: 0, executionMs: elapsedMs - preparationMs, elapsedMs };
}

if (import.meta.main) {
    const { OutputRoot, Mode, ImageRoot } = fixtureOptions([], ['OutputRoot','Mode','ImageRoot']);
    if (Mode === 'qualify') {
        assert(process.env.NTVDM_SUITE_DESKTOP && ImageRoot);
        await verifyDriverImages(checkedPath(ImageRoot, {buildOnly:true}));
    } else if (process.env.NTVDM_BUILD_TEST_INPUTS === '1') {
        assert(OutputRoot);
        await buildInputs(OutputRoot, Mode);
    } else {
        assert(OutputRoot);
        const pipe = process.env.NTVDM_UNIT_REPORT === 'stdout';
        const result = await verifyAddon(ImageRoot ?? OutputRoot, {pipe});
        if (pipe) console.log(JSON.stringify(result));
        else {
            writeJson(path.join(checkedPath(ImageRoot ?? OutputRoot, {buildOnly:true}), 'result.json'), result);
            console.log('PASS addon units: ' + result.cases.length + ' groups');
        }
    }
}
