import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildEnvironment, cmdLine, fixtureOptions, freshEvidence, hashFile, prepareBuildEnvironments, repo, runOwned, writeJson }
    from '../support/fixture-process.mjs';
import { buildMachine, runMachine } from '../integration/addon/machine.mjs';

const start = performance.now();
const { OutputRoot } = fixtureOptions(['OutputRoot']);
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const exe = name => path.join(repo, 'build/.ninja/addon', name, name + '.exe');
const cases = [];
const sdkName = 'unicorn-2.1.4-cp37-abi3-win_amd64.whl';
const machineArchive = process.env.NTVDM_UNIT_UNICORN_ARCHIVE ??
    path.join(repo, 'build/.tools/unicorn', sdkName);
assert(fs.existsSync(machineArchive),
    'Provide the pinned Unicorn test SDK at ' + machineArchive + ' or set NTVDM_UNIT_UNICORN_ARCHIVE');
const preparationMs = Math.round(performance.now() - start);
const buildStart = performance.now();
await prepareBuildEnvironments(['x64', 'x86']);
for (const [arch, script, target] of [
    ['x64', 'tools/build-addon.cmd', 'all'],
    ['x86', 'tools/build/addon/vdmfat/build.cmd', 'vdmfat-contract'],
    ['x86', 'tools/build/addon/w9xlfn/build.cmd', 'w9xlfn-contract'],
    ['x86', 'tools/build/addon/w9xtimer/build.cmd', 'w9xtimer-counter-test']
]) {
    const build = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), [target])],
        { env: await buildEnvironment(arch),
            stdout: path.join(output, target + '.build.log'), stderr: path.join(output, target + '.build.err'),
            windowsVerbatimArguments: true, timeout: 180000 });
    assert.equal(build.exit, 0, 'Addon fixture build failed: ' + target + ' in ' + output);
}
let buildMs = Math.round(performance.now() - buildStart);

const vdmfat = path.join(repo, 'build/.ninja/addon-vdmfat-x86/vdmfat-contract.exe');
const vdd = path.join(repo, 'build/.ninja/addon/vdmfat/VDMFAT.DLL');
const vddStarted = performance.now();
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
    let vddRun;
    try {
        vddRun = await runOwned(vdmfat, [vdd, volume, version, alias], {
            stdout: volume + '.log', stderr: volume + '.err', timeout: 30000
        });
    } finally {
        fs.unlinkSync(alias);
    }
    assert.equal(vddRun.exit, 0, 'VDMFAT layout or writeback failed: ' + volume);
    // Only the explicit host edit and the committed 13-byte tail may survive unload.
    data[0] = 0x48;
    data.fill(0xa5, 71 * 512);
    for (const [file, bytes] of files)
        assert.deepEqual(fs.readFileSync(path.join(volume, file)), bytes, 'Unexpected host contents: ' + file);
}
cases.push({ name: 'vdmfat-mount-and-bpb', component: 'addon', architecture: 'x86', passed: true,
    images: ['VDMFAT.DLL'], elapsedMs: Math.round(performance.now() - vddStarted),
    inputs: [{ id: 'vdmfat-contract', sha256: hashFile(vdmfat) }, { id: 'vdmfat', sha256: hashFile(vdd) }] });

const lfn = path.join(repo, 'build/.ninja/addon-w9xlfn-x86/w9xlfn-contract.exe');
const lfnStart = performance.now();
const lfnRoot = path.join(output, 'w9xlfn-\u6d4b\u8bd5');
fs.mkdirSync(lfnRoot);
const lfnRun = await runOwned(lfn, ['--unit', lfnRoot], {
    stdout: path.join(output, 'w9xlfn-vdd.log'), stderr: path.join(output, 'w9xlfn-vdd.err'), timeout: 30000
});
assert.equal(lfnRun.exit, 0, 'LFNCMP95 request unit failed: ' + output);
cases.push({ name: 'w9xlfn-vdd-request', component: 'addon', architecture: 'x86', passed: true,
    images: ['W9XLFN.DLL'], elapsedMs: Math.round(performance.now() - lfnStart),
    inputs: [{ id: 'w9xlfn-contract', sha256: hashFile(lfn) }] });

const timer = path.join(repo, 'build/.ninja/addon-w9xtimer-x86/w9xtimer-contract.exe');
const timerStarted = performance.now();
const timerRun = await runOwned(timer, [path.join(repo, 'build/.ninja/addon/w9xtimer-vdd/W9XTIMER.DLL')], {
    stdout: path.join(output, 'w9xtimer-vdd.log'), stderr: path.join(output, 'w9xtimer-vdd.err'), timeout: 30000
});
assert.equal(timerRun.exit, 0, 'TMRCMP98 unit failed');
cases.push({ name: 'w9xtimer-vdd-clock', component: 'addon', architecture: 'x86', passed: true,
    images: ['W9XTIMER.DLL'], elapsedMs: Math.round(performance.now() - timerStarted), inputs: [{ id: 'w9xtimer-contract', sha256: hashFile(timer) }] });

async function verify(name, providers, script, args, outputOption) {
    const reportRoot = path.join(output, name);
    const started = performance.now();
    const execution = await runOwned(process.execPath,
        [path.join(repo, script), ...args, outputOption, reportRoot],
        { stdout: reportRoot + '.log', stderr: reportRoot + '.err', timeout: 90000 });
    assert.equal(execution.exit, 0, 'Addon unit failed: ' + reportRoot + '.err');
    cases.push({ name, component: 'addon', architecture: 'x64', passed: true,
        images: providers.map(id => id + '.exe'), elapsedMs: Math.round(performance.now() - started),
        inputs: providers.map(id => ({ id, sha256: hashFile(exe(id)) })) });
}

const root = 'test/addon/tools-exe/';
await verify('winlogo', ['winlogo'], root + 'winlogo/verify.mjs', ['--tool', exe('winlogo')], '--output');
await verify('locale', ['locale'], root + 'locale/verify.mjs', ['--tool', exe('locale')], '--output');
await verify('cab', ['cab'], root + 'cab/verify.mjs', ['--cab', exe('cab')], '--output');
for (const name of ['grp', 'lnk', 'pif']) {
    const options = name === 'lnk' ? ['--unit', '1'] : [];
    await verify(name, [name], root + 'verify-formats.mjs', [name, '--tool', exe(name), ...options], '--out');
}
await verify('ini', ['ini'], root + 'ini/verify.mjs', ['--tool', exe('ini')], '--out');
await verify('reg-shared-values', ['reg'], root + 'reg/verify-layout.mjs',
    ['shared', '--reg', exe('reg')], '--out');
await verify('reg-creg', ['reg'], root + 'reg/verify-layout.mjs',
    ['creg', '--reg', exe('reg')], '--out');
for (const suite of ['pif-hash', 'szdd']) {
    const providers = suite === 'szdd' ? ['szdd'] : ['pif', 'hash'];
    await verify(suite, providers, root + 'verify-patch-utilities.mjs',
        ['--suite', suite, '--pif', exe('pif'), '--hash', exe('hash'), '--szdd', exe('szdd')], '--build-root');
}
await verify('winpath', ['winpath'], 'test/addon/tools-exe/winpath/verify-win95-relocation.mjs',
    ['--tool', exe('winpath')], '--output-root');

const compatBuild = path.join(repo, 'build/.ninja/addon/w9xcore-sys');
const archive = fs.realpathSync(machineArchive);
// IOS requests both the shared tester and ios.bin. COMPAT uses the supplied SYS.
const machineStart = performance.now();
const build = await buildMachine(archive, 'ios', output, await buildEnvironment('x64'));
buildMs += Math.round(performance.now() - machineStart);
for (const [name, image] of [['compat', 'w9xcore.sys'], ['ios', 'w9xcore.386']]) {
    const started = performance.now();
    const out = freshEvidence('OutputRoot', ['--output-root', path.join(output, name + '-instructions')]);
    const receipt = await runMachine({ Case: name, archive, out, build,
        Driver: name === 'compat' && path.join(compatBuild, image),
        Listing: name === 'compat' && path.join(compatBuild, 'w9xcore-sys.lst') });
    cases.push({ name: name + '-instructions', component: 'addon', architecture: 'x64', passed: true,
        images: [image], elapsedMs: Math.round(performance.now() - started),
        inputs: [{ id: 'machine-fixture', sha256: receipt.fixtureSha256 },
            { id: 'payload', sha256: receipt.payloadSha256 }] });
}

const machineBuild = path.join(repo, 'build/.ninja/win95-machine-tests');
const machine = path.join(machineBuild, 'win95-machine-tests.exe');
for (const [name, marker] of [
    ['mouse-real', 'MOUSE101-MOCK-36-PASS'],
    ['mouse-reflector', 'M31MOCK:PASS 68 checks'],
    ['mouse-reentry', 'M31REENT:PASS 73 checks'],
    ['mouse-previous-owner', 'M31PM:PASS 71 checks']
]) {
    await verifyMachinePayload(name, 'mouse', 'MOUSE.DRV', path.join(machineBuild, name + '.com'), 'fixture exit=0 ' + marker);
}
for (const [id, target] of [['w9xfat', 'w9xfat-sys'], ['sftcon', 'sftcon']]) {
    const name = id.toUpperCase();
    const payload = path.join(repo, 'build/.ninja/addon', target, name + '.SYS');
    await verifyMachinePayload(id + '-device-request', id, name + '.SYS', payload,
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
    await verifyMachinePayload(id + '-instructions', mode, image, path.join(machineBuild, id + '.bin'), marker);
}

async function verifyMachinePayload(name, mode, image, payload, marker) {
    const report = path.join(output, name + '.log');
    const started = performance.now();
    const execution = await runOwned(machine, [mode, payload],
        { stdout: report, stderr: report + '.err', timeout: 20000 });
    assert.equal(execution.exit, 0, 'Addon payload instruction unit failed: ' + report);
    assert.equal(fs.readFileSync(report, 'utf8').trim(), marker);
    cases.push({ name, component: 'addon', architecture: 'x64', passed: true,
        images: [image], elapsedMs: Math.round(performance.now() - started),
        inputs: [{ id: 'machine-fixture', sha256: hashFile(machine) },
            { id: 'payload', sha256: hashFile(payload) }] });
}

await verifyMachinePayload('vdmboot-admission', 'vdmboot', 'VDMBOOT.COM',
    path.join(repo, 'build/.ninja/addon/vdmboot/VDMBOOT.COM'),
    'PASS VDMBOOT dedicated worker and root COMMAND before UMB');
await verifyMachinePayload('nlsset-instructions', 'nlsset', 'NLSSET.COM',
    path.join(repo, 'build/.ninja/addon/nlsset/NLSSET.COM'),
    'PASS NLSSET two arguments, provider failures and readback');

const elapsedMs = Math.round(performance.now() - start);
writeJson(path.join(output, 'result.json'), {
    cases, preparationMs, buildMs, executionMs: elapsedMs - preparationMs - buildMs, elapsedMs
});
console.log('PASS addon units: ' + cases.length + ' groups');
